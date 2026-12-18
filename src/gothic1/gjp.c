/* Gothic (1.08k_mod, Steam) 日本語化 DLL（winmm.dll の代理）
 *  - VDFS の IAT をフックし、GOTHIC.DAT / MENU.DAT / OU.BIN を訳入りに作り直して渡す
 *  - 日本語グリフのページ画像（ZTEX）を仮想ファイルとして渡す
 *  - zCView::PrintChars と zCFont::GetFontX を差し替え、EUC-JP の 2 バイト文字を描く
 *  訳文は system\GothicJP\*.tsv（UTF-8）。DLL を消せば英語に戻る。
 */
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "gjp.h"

void proxy_init(void);

/* ---- ログ ---- */
static char g_dir[MAX_PATH];   /* ...\system\GothicJP\ */
#ifdef GJP_TEST
static FILE *g_log;
void glog(const char *fmt, ...)
{
    va_list ap;
    if (!g_log) {
        char p[MAX_PATH]; sprintf(p, "%sgjp.log", g_dir);
        g_log = fopen(p, "w");
        if (!g_log) return;
    }
    va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap);
    fputc('\n', g_log); fflush(g_log);
}
#endif

/* ---- メモリ書き換え ---- */
static void wr(uint32_t a, const void *p, int n)
{
    DWORD old;
    VirtualProtect((void *)a, n, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void *)a, p, n);
    VirtualProtect((void *)a, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)a, n);
}
static void wr32(uint32_t a, uint32_t v) { wr(a, &v, 4); }
static void *hook(uint32_t a, int n, const char *expect, void *fn)
{
    uint8_t *t;
    uint8_t j[5];
    if (memcmp((void *)a, expect, n)) { glog("hook %08x: bytes differ", a); return 0; }
    t = (uint8_t *)VirtualAlloc(0, 32, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    memcpy(t, (void *)a, n);
    t[n] = 0xE9; *(int32_t *)(t + n + 1) = (int32_t)(a + n - ((uint32_t)t + n + 5));
    j[0] = 0xE9; *(int32_t *)(j + 1) = (int32_t)((uint32_t)fn - (a + 5));
    wr(a, j, 5);
    return t;
}

/* ---- ファイル読み込み補助 ---- */
uint8_t *read_all(const char *path, int *n)
{
    FILE *f = fopen(path, "rb"); long sz; uint8_t *b;
    if (!f) return 0;
    fseek(f, 0, SEEK_END); sz = ftell(f); fseek(f, 0, SEEK_SET);
    b = (uint8_t *)malloc(sz + 1); fread(b, 1, sz, f); b[sz] = 0; fclose(f);
    if (n) *n = sz;
    return b;
}

/* ---- 文字コード ---- */
/* UTF-8 → EUC-JP（CP932 を経由し、2 バイト文字だけ EUC に変換） */
char *utf8_to_euc(const char *s, int n)
{
    int wn = MultiByteToWideChar(CP_UTF8, 0, s, n, 0, 0);
    WCHAR *w = (WCHAR *)malloc((wn + 1) * 2);
    int i, sn; char *sj; char *out; int o = 0;
    MultiByteToWideChar(CP_UTF8, 0, s, n, w, wn);
    for (i = 0; i < wn; i++) if (w[i] == 0x301C) w[i] = 0xFF5E;   /* 波ダッシュ */
    sn = WideCharToMultiByte(932, 0, w, wn, 0, 0, 0, 0);
    sj = (char *)malloc(sn + 1);
    WideCharToMultiByte(932, 0, w, wn, sj, sn, 0, 0);
    out = (char *)malloc(sn * 2 + 1);
    for (i = 0; i < sn; i++) {
        uint8_t c1 = (uint8_t)sj[i];
        if (((c1 >= 0x81 && c1 <= 0x9F) || (c1 >= 0xE0 && c1 <= 0xFC)) && i + 1 < sn) {
            uint8_t c2 = (uint8_t)sj[++i];
            int a = c1 >= 0xE0 ? c1 - 0xC1 : c1 - 0x81;
            int j1 = a * 2 + 0x21, j2;
            if (c2 >= 0x9F) { j1++; j2 = c2 - 0x7E; }
            else j2 = c2 - 0x1F - (c2 >= 0x80 ? 1 : 0);
            out[o++] = (char)(j1 | 0x80); out[o++] = (char)(j2 | 0x80);
        } else if (c1 >= 0xA1 && c1 <= 0xDF) {
            out[o++] = '?';     /* 半角カナは使わない */
        } else out[o++] = (char)c1;
    }
    out[o] = 0;
    free(w); free(sj);
    return out;
}
/* EUC-JP の 1 文字 → UTF-16 */
WCHAR euc_to_wc(uint8_t e1, uint8_t e2)
{
    int j1 = e1 & 0x7F, j2 = e2 & 0x7F;
    uint8_t s[2]; WCHAR w = 0;
    int a = (j1 - 0x21) >> 1;
    s[0] = (uint8_t)(a < 0x1F ? a + 0x81 : a + 0xC1);
    if (j1 & 1) s[1] = (uint8_t)(j2 + 0x1F + (j2 >= 0x60 ? 1 : 0));
    else s[1] = (uint8_t)(j2 + 0x7E);
    MultiByteToWideChar(932, 0, (char *)s, 2, &w, 1);
    return w;
}
char *utf8_to_1252(const char *s, int n)
{
    int wn = MultiByteToWideChar(CP_UTF8, 0, s, n, 0, 0);
    WCHAR *w = (WCHAR *)malloc((wn + 1) * 2);
    int bn; char *b;
    MultiByteToWideChar(CP_UTF8, 0, s, n, w, wn);
    bn = WideCharToMultiByte(1252, 0, w, wn, 0, 0, 0, 0);
    b = (char *)malloc(bn + 1);
    WideCharToMultiByte(1252, 0, w, wn, b, bn, 0, 0);
    b[bn] = 0; free(w);
    return b;
}

/* ---- 文字列 → 訳の表 ---- */
static uint32_t fnv(const uint8_t *p, int n)
{
    uint32_t h = 2166136261u; int i;
    for (i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; }
    return h;
}
void map_init(Map *m) { m->nb = 1 << 16; m->b = (MapEnt **)calloc(m->nb, sizeof(MapEnt *)); }
void map_put(Map *m, const char *k, int kn, const char *v)
{
    uint32_t h = fnv((const uint8_t *)k, kn);
    MapEnt *e = (MapEnt *)malloc(sizeof(MapEnt) + kn);
    e->h = h; e->kn = kn; e->v = v; memcpy(e->k, k, kn);
    e->next = m->b[h & (m->nb - 1)]; m->b[h & (m->nb - 1)] = e;
    m->count++;
}
const char *map_get(Map *m, const char *k, int kn)
{
    uint32_t h; MapEnt *e;
    if (!m->b) return 0;
    h = fnv((const uint8_t *)k, kn);
    for (e = m->b[h & (m->nb - 1)]; e; e = e->next)
        if (e->h == h && e->kn == kn && !memcmp(e->k, k, kn)) return e->v;
    return 0;
}

Map g_script, g_exe;   /* 英文(cp1252) → 訳(EUC) */
Map g_ou;       /* block 名(大文字) → 訳(EUC) */
Map g_skip;     /* 置き換えない記号名 */

/* 使う文字の一覧 */
uint16_t g_gidx[65536];   /* EUC コード → グリフ番号+1 */
uint16_t g_glyph[8192];   /* グリフ番号 → EUC コード */
int g_nglyph;
void add_chars(const char *s)
{
    const uint8_t *p = (const uint8_t *)s;
    while (*p) {
        if (p[0] >= 0xA1 && p[1] >= 0xA1) {
            uint16_t c = (uint16_t)(p[0] << 8 | p[1]);
            if (!g_gidx[c] && g_nglyph < 8192) { g_glyph[g_nglyph++] = c; g_gidx[c] = (uint16_t)g_nglyph; }
            p += 2;
        } else p++;
    }
}

/* ---- 折り返し位置の印 ----
 * Gothic は半角空白でしか行を折らない。日本語の文節の切れ目に半角空白を入れ、
 * 描画と幅計算では日本語どうしの間の半角空白を幅 0 にする（font.c）。 */
static uint8_t g_bcls[65536];   /* 1:行頭禁則 2:行末禁則 4:区切り（句読点・閉じ括弧） */
static void breaks_init(void)
{
    static const char *nb = "、。，．！？…‥ー」』）】〕〉》ぁぃぅぇぉっゃゅょゎァィゥェォッャュョヮヵヶ々・：；～";
    static const char *na = "「『（【〔〈《";
    static const char *pe = "、。！？…」』）】";
    const char *ls[3] = { nb, na, pe }; int f;
    for (f = 0; f < 3; f++) {
        char *e = utf8_to_euc(ls[f], (int)strlen(ls[f])); uint8_t *p;
        for (p = (uint8_t *)e; p[0] && p[1]; p += 2) g_bcls[p[0] << 8 | p[1]] |= (uint8_t)(1 << f);
        free(e);
    }
}
static int ekind(uint16_t c)
{
    uint8_t h = (uint8_t)(c >> 8);
    if (h == 0xA4) return 'h';
    if (h == 0xA5) return 'k';
    if (h >= 0xB0 || c == 0xA1B9 || c == 0xA1BA) return 'K';
    return 'o';
}
static char *jp_breaks(const char *s)
{
    const uint8_t *p = (const uint8_t *)s; int n = (int)strlen(s), i, run = 0, k = 0;
    uint16_t prev = 0;
    char *o = (char *)malloc(n * 2 + 1);
    for (i = 0; i < n; ) {
        if (p[i] >= 0xA1 && i + 1 < n && p[i + 1] >= 0xA1) {
            uint16_t c = (uint16_t)(p[i] << 8 | p[i + 1]);
            if (prev) {
                int ok = !(g_bcls[c] & 1) && !(g_bcls[prev] & 2) && c != 0xA1A1 && prev != 0xA1A1, brk = 0;
                if (ok) {
                    int ka = ekind(prev), kc = ekind(c);
                    if (g_bcls[prev] & 4) brk = 1;
                    else if (ka == 'h' && (kc == 'K' || kc == 'k')) brk = 1;
                    else if (g_bcls[c] & 2) brk = 1;
                    else if (run >= 7 && !(ka == 'k' && kc == 'k')) {
                        if (ka == 'h' && kc == 'h') brk = run >= 14;
                        else if (ka == 'K' && kc == 'K') brk = run >= 11;
                        else brk = 1;
                    }
                }
                if (brk) { o[k++] = ' '; run = 0; }
            }
            o[k++] = (char)p[i]; o[k++] = (char)p[i + 1];
            prev = c; run++; i += 2;
        } else if (p[i] == ' ' && prev && i + 2 < n + 1 && i + 1 < n && p[i + 1] >= 0xA1) {
            /* 日本語の間に元からある半角空白は全角に */
            o[k++] = (char)0xA1; o[k++] = (char)0xA1; prev = 0xA1A1; run = 0; i++;
        } else {
            o[k++] = (char)p[i]; prev = 0; run = 0; i++;
        }
    }
    o[k] = 0;
    return o;
}

/* TSV（key \t value）を読む。value は EUC に変換。key は mode により変換 */
static int load_tsv(const char *name, Map *m, int keymode)
{
    char path[MAX_PATH]; int n, cnt = 0; char *b, *p;
    sprintf(path, "%s%s", g_dir, name);
    b = (char *)read_all(path, &n);
    if (!b) { glog("missing %s", name); return 0; }
    p = b;
    if ((uint8_t)p[0] == 0xEF && (uint8_t)p[1] == 0xBB) p += 3;
    while (*p) {
        char *e = strchr(p, '\n'), *t; char *k, *v;
        if (!e) e = p + strlen(p);
        if (e > p && e[-1] == '\r') e[-1] = 0;
        *e = 0;
        t = strchr(p, '\t');
        if (t && p[0] != '#') {
            char *t2;
            *t = 0;
            t2 = strchr(t + 1, '\t'); if (t2) *t2 = 0;   /* 3 列目以降は注記 */
            /* "\t" や "\n" の書き方を本物に戻す */
            {
                char *q = t + 1, *w = t + 1;
                while (*q) {
                    if (q[0] == '\\' && q[1] == 'n') { *w++ = '\\'; *w++ = 'n'; q += 2; }  /* そのまま */
                    else *w++ = *q++;
                }
                *w = 0;
            }
            if (t[1]) {
                v = utf8_to_euc(t + 1, (int)strlen(t + 1));
                { char *v2 = jp_breaks(v); free(v); v = v2; }
                if (keymode == 1) {         /* 英文キー → cp1252 */
                    k = utf8_to_1252(p, (int)strlen(p));
                    map_put(m, k, (int)strlen(k), v); free(k);
                } else {                    /* 名前キー → 大文字 */
                    k = _strdup(p); _strupr(k);
                    map_put(m, k, (int)strlen(k), v); free(k);
                }
                add_chars(v);
                cnt++;
            }
        }
        p = e + 1;
        if (p > b + n) break;
    }
    free(b);
    glog("%s: %d", name, cnt);
    return cnt;
}

static void load_skip(void)
{
    char path[MAX_PATH]; int n; char *b, *p;
    sprintf(path, "%sskip.txt", g_dir);
    b = (char *)read_all(path, &n);
    if (!b) return;
    for (p = strtok(b, "\r\n"); p; p = strtok(0, "\r\n")) {
        char *k = utf8_to_1252(p, (int)strlen(p)); _strupr(k);
        map_put(&g_skip, k, (int)strlen(k), "");
        free(k);
    }
    free(b);
}

/* ---- 初期化 ---- */
static int game_ok(void)
{
    /* PrintChars・GetFontX・vdf IAT の位置が想定どおりか */
    return !memcmp((void *)A_PRINTCHARS, "\x64\xa1\x00\x00\x00\x00\x6a\xff", 8)
        && !memcmp((void *)A_GETFONTX, "\x8b\x54\x24\x04\x56\x8b\x72\x08", 8);
}

static void init(HMODULE mod)
{
    char exe[MAX_PATH], *s;
    GetModuleFileNameA(0, exe, MAX_PATH);
    s = strrchr(exe, '\\'); if (s) s[1] = 0;
    sprintf(g_dir, "%sGothicJP\\", exe);
    GetModuleFileNameA(0, exe, MAX_PATH);
    if (!game_ok()) { glog("not Gothic 1.08k_mod: %s", exe); return; }
    map_init(&g_script); map_init(&g_ou); map_init(&g_skip); map_init(&g_exe);
    breaks_init();
    load_tsv("script.tsv", &g_script, 1);
    load_tsv("ou.tsv", &g_ou, 2);
    load_tsv("exe.tsv", &g_exe, 1);   /* exe 内の固定文字列（描画時に置き換え） */
    load_skip();
    movie_load();
    font_basechars();
    glog("glyphs %d", g_nglyph);
    vdf_install();
    font_install();
    movie_install();
#ifdef GJP_TEST
    test_install();
#endif
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        proxy_init();
        init(h);
    }
    return TRUE;
}

/* hook を他の .c からも使う */
void *gjp_hook(uint32_t a, int n, const char *expect, void *fn) { return hook(a, n, expect, fn); }
void gjp_wr32(uint32_t a, uint32_t v) { wr32(a, v); }
void gjp_wr(uint32_t a, const void *p, int n) { wr(a, p, n); }
const char *gjp_dir(void) { return g_dir; }
