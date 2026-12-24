/* pak（SBPAK V 1.0）の読み込みを横取りし、目次の書き換えと差し替えデータをメモリ上だけで渡す。ゲームのファイルには書かない */
#include "arcjp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { uint32_t off, len; uint8_t *p; } Blob;
typedef struct { HANDLE h; uint32_t pos, hlen; uint8_t *head; Blob b[64]; int nb; } Pak;
static Pak *g_p[64]; static int g_np; static CRITICAL_SECTION g_cs; static uint32_t g_crc[256]; static int g_rows = -1;
static HANDLE(WINAPI *o_cf)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static BOOL(WINAPI *o_rf)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
static DWORD(WINAPI *o_sp)(HANDLE, LONG, PLONG, DWORD);
static BOOL(WINAPI *o_ch)(HANDLE);
static void x6(uint8_t *p, uint32_t n) { while (n--) *p++ ^= 0xb6; }
static uint32_t crc(uint32_t c, const uint8_t *p, uint32_t n) { while (n--) c = g_crc[(c ^ *p++) & 255] ^ (c >> 8); return c; }
static int rd(HANDLE h, uint32_t off, void *p, uint32_t n) { DWORD g = 0; return SetFilePointer(h, off, 0, FILE_BEGIN) != INVALID_SET_FILE_POINTER && ReadFile(h, p, n, &g, 0) && g == n; }
static uint8_t *file(const char *n, uint32_t *l)
{
    char q[MAX_PATH]; HANDLE h; DWORD g = 0; uint8_t *p = 0; sprintf(q, "%s%s", g_dir, n);
    h = CreateFileA(q, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return 0;
    *l = GetFileSize(h, 0); p = malloc(*l + 1); if (!ReadFile(h, p, *l, &g, 0) || g != *l) { free(p); p = 0; } CloseHandle(h); return p;
}
/* 名前は後ろから書かれている（2 バイトの照合値、名前の逆順、0）。フォルダも逆順 */
static void name(const uint8_t *nm, uint32_t nn, uint32_t a, uint32_t b, char *o)
{
    char f[260], d[260]; int i = 0, j = 0, k = 0; a = (a & 0xffffff) + 2; b &= 0xffffff;
    while (a < nn && nm[a] && i < 200) f[i++] = nm[a++];
    if (b) while (b < nn && nm[b] && j < 50) d[j++] = nm[b++];
    while (j) o[k++] = d[--j]; if (k) o[k++] = '\\'; while (i) o[k++] = f[--i]; o[k] = 0;
}
/* 差し替える中身を返す（なければ 0） */
static uint8_t *repl(const char *n, uint8_t *s, uint32_t l, uint32_t *ol)
{
    size_t z = strlen(n);
    if (!strncmp(n, "texts\\g4_", 9) && z > 7 && !strcmp(n + z - 4, ".bin")) return text_rebuild(s, l, ol);
    if (!strcmp(n, "fonts\\chinese.dds")) return file("font.dds", ol);     /* 使われていない中国語フォントの名前を借りる */
    if (!strcmp(n, "fonts\\chinese.txt")) return file("font.txt", ol);
    if (!strcmp(n, "fonts\\clearfacegothic.xml")) {                        /* 欧文フォントに日本語のページを足す */
        static const char pg[] = "<page texture=\"chinese.dds\" data=\"chinese.txt\" />\r\n  "; char *q, *o = malloc(l + sizeof pg);
        s[l] = 0; q = strstr((char *)s, "</pages>"); if (!q) { free(o); return 0; }
        memcpy(o, s, q - (char *)s); strcpy(o + (q - (char *)s), pg); strcat(o, q); *ol = (uint32_t)strlen(o); return (uint8_t *)o;
    }
    if (!strcmp(n, "video\\dummy\\fmv1_en.xml")) {                       /* 二度目に名を呼ぶところまで字幕を残す */
        char *o = malloc(l + 1), *q; memcpy(o, s, l); o[l] = 0; q = strstr(o, "end_at=\"24\""); if (q) q[9] = '9'; *ol = l; return (uint8_t *)o;
    }
#ifdef ARCJP_TEST
    if (!strcmp(n, "scripts\\userfunctions.lua")) {                       /* 試験用: 出力先の user.lua を後ろに足す（同名の関数は後の定義が勝つ） */
        char q[MAX_PATH], *o; FILE *f; int k; if (!GetEnvironmentVariableA("ARCJP_OUT", q, 200)) return 0; strcat(q, "\\user.lua"); if (!(f = fopen(q, "rb"))) return 0;
        o = malloc(l + 70000); memcpy(o, s, l); o[l] = '\n'; k = (int)fread(o + l + 1, 1, 60000, f); fclose(f); *ol = l + 1 + k; return (uint8_t *)o;
    }
#endif
    return 0;
}
#ifdef ARCJP_TEST
#define TW || !strcmp(n, "scripts\\userfunctions.lua")
#else
#define TW
#endif
static int want(const char *n) { size_t z = strlen(n); return (!strncmp(n, "texts\\g4_", 9) && z > 4 && !strcmp(n + z - 4, ".bin")) || !strcmp(n, "fonts\\chinese.dds") || !strcmp(n, "fonts\\chinese.txt") || !strcmp(n, "fonts\\clearfacegothic.xml") || !strcmp(n, "video\\dummy\\fmv1_en.xml") TW; }
static Pak *attach(HANDLE h, const char *nm0)
{
    uint8_t hd[0x34], *H, *N; uint32_t n, base, nn, i, end, c, *e; Pak *p; char q[600]; DWORD sz = GetFileSize(h, 0);
    if (!rd(h, 0, hd, 0x34) || memcmp(hd, "SBPAK V 1.0", 11)) return 0;
    x6(hd, 0x34); n = *(uint32_t *)(hd + 0x24); base = *(uint32_t *)(hd + 0x2c);
    if (*(uint32_t *)(hd + 0x14) != 0x01020304 || *(uint32_t *)(hd + 0x1c) != 0x10000 || n > 100000 || base < 0x34 + 16 * n || base > 0x1000000 || sz > 0x70000000) return 0;
    H = malloc(base); if (!rd(h, 0, H, base)) { free(H); return 0; }
    x6(H, base); nn = base - 0x34 - 16 * n; N = malloc(nn); 
    for (i = 0; i < nn; i++) N[i] = (uint8_t)((H[0x34 + 16 * n + i] ^ 0xc4) + ((nn - i) & 255));
    memset(H + 0x20, 0xff, 4); c = crc(crc(0xffffffff, H, 0x34 + 16 * n), N, nn);
    if (c != *(uint32_t *)(hd + 0x20)) { glog("crc mismatch %s", nm0); free(H); free(N); return 0; }
    p = calloc(1, sizeof *p); p->h = h; p->head = H; p->hlen = base; end = (sz + 0xffff) & ~0xffffu;
    for (i = 0; i < n && p->nb < 64; i++) {
        uint8_t *s, *r; uint32_t rl = 0; e = (uint32_t *)(H + 0x34 + 16 * i); name(N, nn, e[2], e[3], q); if (!want(q)) continue;
        if (e[0] > 0x4000000 || !(s = malloc(e[0] + 1))) continue;
        if (rd(h, base + e[1], s, e[0])) { x6(s, e[0]); r = repl(q, s, e[0], &rl); if (r) { x6(r, rl); p->b[p->nb].off = end; p->b[p->nb].len = rl; p->b[p->nb++].p = r; glog("  %s %u -> %u", q, e[0], rl); e[0] = rl; e[1] = end - base; end = (end + rl + 0xffff) & ~0xffffu; } }
        free(s);
    }
    SetFilePointer(h, 0, 0, FILE_BEGIN);
    if (!p->nb) { free(H); free(N); free(p); return 0; }
    c = crc(crc(0xffffffff, H, 0x34 + 16 * n), N, nn); *(uint32_t *)(H + 0x20) = c; x6(H, base); free(N); return p;
}
static Pak *find(HANDLE h) { int i; for (i = 0; i < g_np; i++) if (g_p[i] && g_p[i]->h == h) return g_p[i]; return 0; }
static HANDLE WINAPI h_cf(LPCSTR n, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD c, DWORD f, HANDLE t)
{
    HANDLE h = o_cf(n, a, s, sa, c, f, t); DWORD er = GetLastError(); size_t z = n ? strlen(n) : 0;
    if (h != INVALID_HANDLE_VALUE && z > 4 && !_stricmp(n + z - 4, ".pak") && !(a & GENERIC_WRITE)) {
        Pak *p; int i; EnterCriticalSection(&g_cs); if (g_rows < 0) { g_rows = text_load(); glog("rows %d", g_rows); }
        if (g_rows > 0 && (p = attach(h, n))) { for (i = 0; i < g_np && g_p[i]; i++); if (i < 64) { g_p[i] = p; if (i == g_np) g_np++; } }
        LeaveCriticalSection(&g_cs);
    }
    glog("open %s %p", n ? n : "", h); SetLastError(er); return h;
}
static BOOL WINAPI h_rf(HANDLE h, LPVOID b, DWORD n, LPDWORD g, LPOVERLAPPED ov)
{
    Pak *p; DWORD done = 0; uint8_t *d = b; if (ov) return o_rf(h, b, n, g, ov);
    EnterCriticalSection(&g_cs); p = find(h); if (!p) { LeaveCriticalSection(&g_cs); return o_rf(h, b, n, g, ov); }
    while (done < n) {
        uint32_t o = p->pos, l = n - done; int i; DWORD k = 0;
        if (o < p->hlen) { if (l > p->hlen - o) l = p->hlen - o; memcpy(d + done, p->head + o, l); k = l; }
        else {
            for (i = 0; i < p->nb; i++) if (o >= p->b[i].off && o < p->b[i].off + p->b[i].len) break;
            if (i < p->nb) { if (l > p->b[i].off + p->b[i].len - o) l = p->b[i].off + p->b[i].len - o; memcpy(d + done, p->b[i].p + o - p->b[i].off, l); k = l; }
            else { o_sp(h, o, 0, FILE_BEGIN); if (!o_rf(h, d + done, l, &k, 0) || !k) break; }
        }
        done += k; p->pos += k;
    }
    if (g) *g = done; LeaveCriticalSection(&g_cs); return TRUE;
}
static DWORD WINAPI h_sp(HANDLE h, LONG o, PLONG hi, DWORD m)
{
    Pak *p; DWORD r; EnterCriticalSection(&g_cs); p = find(h);
    if (!p) { LeaveCriticalSection(&g_cs); return o_sp(h, o, hi, m); }
    if (m == FILE_BEGIN) p->pos = o; else if (m == FILE_CURRENT) p->pos += o; else p->pos = GetFileSize(h, 0) + o;
    r = p->pos; if (hi) *hi = 0; LeaveCriticalSection(&g_cs); SetLastError(0); return r;
}
static BOOL WINAPI h_ch(HANDLE h)
{
    int i, j; EnterCriticalSection(&g_cs);
    for (i = 0; i < g_np; i++) if (g_p[i] && g_p[i]->h == h) { Pak *p = g_p[i]; for (j = 0; j < p->nb; j++) free(p->b[j].p); free(p->head); free(p); g_p[i] = 0; }
    LeaveCriticalSection(&g_cs); return o_ch(h);
}
void pak_init(void)
{
    uint32_t i, j, c; for (i = 0; i < 256; i++) { for (c = i, j = 0; j < 8; j++) c = c & 1 ? (c >> 1) ^ 0xEDB88320 : c >> 1; g_crc[i] = c; }
    InitializeCriticalSection(&g_cs);
    iat_hook("kernel32", "SetFilePointer", h_sp, (void **)&o_sp); iat_hook("kernel32", "ReadFile", h_rf, (void **)&o_rf);
    iat_hook("kernel32", "CloseHandle", h_ch, (void **)&o_ch); iat_hook("kernel32", "CreateFileA", h_cf, (void **)&o_cf);
}
