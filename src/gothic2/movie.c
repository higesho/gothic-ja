/* ムービー字幕：GothicJP\movies.txt（UTF-8）を読み、BinkCopyToBuffer の後に字幕を描く。
 *  - Bink の音声は DirectSound で鳴らす（Miles 経由は環境によって BinkOpen 内で落ちる）
 *  - Bink は変化したブロックしか書き換えないことがあるので、字幕の下の画素を保存して毎回戻す */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gjp.h"


typedef struct { int t0, t1; WCHAR *text; } MSub;
typedef struct { char name[32]; MSub *subs; int n; } MMovie;
static MMovie g_mv[16];
static int g_nmv;

/* 再生中の動画 */
static void *g_bink;
static MMovie *g_cur;
static int g_shown = -1;                  /* 表示中の字幕番号 */
static uint8_t *g_save; static int g_sx, g_sy, g_sw, g_sh, g_sbpp; static void *g_sdest; static int g_spitch;
/* 字幕の画像（8bit の文字・縁取り） */
static uint8_t *g_txt, *g_out; static int g_tw, g_th, g_tidx = -1;

typedef int (__stdcall *SetSoundSys_t)(void *open, unsigned long param);
typedef void *(__stdcall *BinkOpen_t)(const char *name, unsigned flags);
typedef int (__stdcall *CopyToBuf_t)(void *bink, void *dest, int pitch, unsigned h, unsigned x, unsigned y, unsigned flags);
typedef void (__stdcall *BinkClose_t)(void *bink);
static SetSoundSys_t o_SetSoundSys; static BinkOpen_t o_BinkOpen; static CopyToBuf_t o_Copy; static BinkClose_t o_Close;

/* ---- 読み込み ---- */
static int parse_time(const char *s, int *a, int *b)
{
    double x, y;
    if (sscanf(s, "%lf-%lf", &x, &y) != 2) return 0;
    *a = (int)(x * 1000 + .5); *b = (int)(y * 1000 + .5);
    return 1;
}

void movie_load(void)
{
    char path[MAX_PATH]; int n; char *b, *p, *line;
    MMovie *m = 0;
    sprintf(path, "%smovies.txt", gjp_dir());
    b = (char *)read_all(path, &n);
    if (!b) { glog("missing movies.txt"); return; }
    p = b;
    if ((uint8_t)p[0] == 0xEF && (uint8_t)p[1] == 0xBB) p += 3;
    for (line = strtok(p, "\r\n"); line; line = strtok(0, "\r\n")) {
        char *t, *t2; int a, c, wl;
        if (line[0] == '#') continue;
        if (!strncmp(line, "== ", 3)) {
            if (g_nmv >= 16) break;
            m = &g_mv[g_nmv++];
            strncpy(m->name, line + 3, sizeof m->name - 1); _strupr(m->name);
            continue;
        }
        if (!m || !(t = strchr(line, '\t')) || !parse_time(line, &a, &c)) continue;
        t++;
        t2 = strchr(t, '\t'); if (t2) *t2 = 0;
        m->subs = (MSub *)realloc(m->subs, sizeof(MSub) * (m->n + 1));
        wl = MultiByteToWideChar(CP_UTF8, 0, t, -1, 0, 0);
        m->subs[m->n].text = (WCHAR *)malloc(wl * sizeof(WCHAR));
        MultiByteToWideChar(CP_UTF8, 0, t, -1, m->subs[m->n].text, wl);
        { WCHAR *q; for (q = m->subs[m->n].text; *q; q++) if (*q == L'|') *q = L'\n'; }
        m->subs[m->n].t0 = a; m->subs[m->n].t1 = c;
        m->n++;
    }
    free(b);
    glog("movies.txt: %d movies", g_nmv);
}

/* ---- 字幕画像 ---- */
static void make_text(const WCHAR *s, int fs, int maxw)
{
    HDC dc = CreateCompatibleDC(0);
    HFONT f = font_gdi(fs), of;
    RECT r = { 0, 0, maxw, 0 };
    BITMAPINFO bi; uint32_t *px; HBITMAP bm, ob; int x, y, pad = 3;
    of = (HFONT)SelectObject(dc, f);
    DrawTextW(dc, s, -1, &r, DT_CALCRECT | DT_CENTER | DT_NOPREFIX);
    g_tw = r.right + pad * 2; g_th = r.bottom + pad * 2;
    if (g_tw > maxw + pad * 2) g_tw = maxw + pad * 2;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = g_tw; bi.bmiHeader.biHeight = -g_th;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&px, 0, 0);
    ob = (HBITMAP)SelectObject(dc, bm);
    memset(px, 0, g_tw * g_th * 4);
    SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255));
    r.left = pad; r.top = pad; r.right = g_tw - pad; r.bottom = g_th - pad;
    DrawTextW(dc, s, -1, &r, DT_CENTER | DT_NOPREFIX);
    GdiFlush();
    free(g_txt); free(g_out);
    g_txt = (uint8_t *)malloc(g_tw * g_th); g_out = (uint8_t *)calloc(1, g_tw * g_th);
    for (y = 0; y < g_th; y++) for (x = 0; x < g_tw; x++) g_txt[y * g_tw + x] = (uint8_t)(px[y * g_tw + x] >> 8);
    /* 縁取り：半径 2 で膨らませる */
    for (y = 0; y < g_th; y++) for (x = 0; x < g_tw; x++) {
        int dx, dy, m = 0;
        for (dy = -2; dy <= 2; dy++) for (dx = -2; dx <= 2; dx++) {
            int xx = x + dx, yy = y + dy;
            if (dx * dx + dy * dy > 5 || xx < 0 || yy < 0 || xx >= g_tw || yy >= g_th) continue;
            if (g_txt[yy * g_tw + xx] > m) m = g_txt[yy * g_tw + xx];
        }
        g_out[y * g_tw + x] = (uint8_t)m;
    }
    SelectObject(dc, ob); SelectObject(dc, of);
    DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
}

/* ---- 画素 ---- */
static int bpp_of(unsigned flags)
{
    switch (flags & 15) {
    case 3: case 4: case 5: case 6: return 4;   /* 32bit */
    case 1: case 2: return 3;                   /* 24bit */
    case 7: case 8: case 9: case 10: case 11: case 12: return 2;
    }
    return 0;
}
static void put(uint8_t *p, unsigned type, int bpp, int lum, int a)
{
    if (bpp >= 3) {
        int i;
        for (i = 0; i < 3; i++) p[i] = (uint8_t)((p[i] * (255 - a) + lum * a) / 255);
    } else {
        uint16_t c = *(uint16_t *)p; int r, g, b;
        if ((type & 15) == 10) { r = (c >> 11) << 3; g = ((c >> 5) & 63) << 2; b = (c & 31) << 3; }
        else { r = ((c >> 10) & 31) << 3; g = ((c >> 5) & 31) << 3; b = (c & 31) << 3; }
        r = (r * (255 - a) + lum * a) / 255; g = (g * (255 - a) + lum * a) / 255; b = (b * (255 - a) + lum * a) / 255;
        if ((type & 15) == 10) c = (uint16_t)((r >> 3) << 11 | (g >> 2) << 5 | (b >> 3));
        else c = (uint16_t)((c & 0x8000) | (r >> 3) << 10 | (g >> 3) << 5 | (b >> 3));
        *(uint16_t *)p = c;
    }
}

static void restore_band(void)
{
    int y;
    if (!g_save || !g_sdest) return;
    for (y = 0; y < g_sh; y++)
        memcpy((uint8_t *)g_sdest + (g_sy + y) * g_spitch + g_sx * g_sbpp, g_save + y * g_sw * g_sbpp, g_sw * g_sbpp);
    free(g_save); g_save = 0;
}

static int cur_ms(void *bink)
{
    uint32_t fn = ((uint32_t *)bink)[3], fr = ((uint32_t *)bink)[5], fd = ((uint32_t *)bink)[6];
    if (!fr) return 0;
    return (int)((uint64_t)(fn ? fn - 1 : 0) * fd * 1000 / fr);
}

/* ---- フック ---- */
static int __stdcall hk_SetSoundSys(void *open, unsigned long param)
{
    HMODULE b = GetModuleHandleA("binkw32.dll");
    void *ds = b ? (void *)GetProcAddress(b, "_BinkOpenDirectSound@4") : 0;
    glog("BinkSetSoundSystem -> %s", ds ? "DirectSound" : "as is");
    if (ds) return o_SetSoundSys(ds, 0);
    return o_SetSoundSys(open, param);
}

static uint8_t *g_ysave, *g_csave; static void *g_ydest; static int g_yx, g_yy, g_yw, g_yh, g_ypitch, g_yhh;
static void *__stdcall hk_BinkOpen(const char *name, unsigned flags)
{
    void *r;
#ifdef GJP_TEST
    /* GJP_MOVIE=名前：オープニングの代わりにその動画を流す */
    char sw[MAX_PATH], env[64];
    if (GetEnvironmentVariableA("GJP_SKIPVIDEO", env, sizeof env)) { glog("skip video %s", name ? name : ""); return 0; }
    if (name && strstr(name, "INTRO") && GetEnvironmentVariableA("GJP_MOVIE", env, sizeof env)) {
        strcpy(sw, name); strcpy(strstr(sw, "INTRO"), env); strcat(sw, ".BIK"); name = sw;
    }
#endif
    r = o_BinkOpen(name, flags);
    if (r && name) {
        char nm[MAX_PATH]; const char *b = strrchr(name, '\\'); char *e; int i;
        strncpy(nm, b ? b + 1 : name, sizeof nm - 1); nm[sizeof nm - 1] = 0;
        e = strrchr(nm, '.'); if (e) *e = 0;
        _strupr(nm);
        g_bink = r; g_cur = 0; g_shown = -1; g_save = 0; g_tidx = -1; free(g_ysave); free(g_csave); g_ysave = g_csave = 0;
        for (i = 0; i < g_nmv; i++) if (!strcmp(g_mv[i].name, nm)) g_cur = &g_mv[i];
        glog("BinkOpen %s -> %p %ux%u subs %d", nm, r, ((uint32_t *)r)[0], ((uint32_t *)r)[1], g_cur ? g_cur->n : 0);
    }
    return r;
}

#ifdef GJP_TEST
/* GJP_MOVIEDUMP=ms,ms,...：その時刻のフレームを GothicJP\mv_<名>_<ms>.bmp に保存 */
static void test_dump(void *bink, void *dest, int pitch, unsigned x, unsigned y, int bpp)
{
    static int want[64], nw = -1, done[64];
    char e[512]; int i, ms = cur_ms(bink);
    if (nw < 0) {
        char *p; nw = 0;
        if (GetEnvironmentVariableA("GJP_MOVIEDUMP", e, sizeof e))
            for (p = strtok(e, ","); p && nw < 64; p = strtok(0, ",")) want[nw++] = atoi(p);
    }
    for (i = 0; i < nw; i++) if (!done[i] && ms >= want[i] && bpp >= 3) {
        char path[MAX_PATH]; FILE *f; int W = ((uint32_t *)bink)[0], H = ((uint32_t *)bink)[1], yy, xx;
        BITMAPFILEHEADER fh; BITMAPINFOHEADER ih; uint8_t *row = (uint8_t *)malloc(W * 3 + 4);
        done[i] = 1;
        sprintf(path, "%smv_%s_%d.bmp", gjp_dir(), g_cur ? g_cur->name : "x", want[i]);
        f = fopen(path, "wb"); if (!f) { free(row); continue; }
        memset(&fh, 0, sizeof fh); memset(&ih, 0, sizeof ih);
        fh.bfType = 0x4d42; fh.bfOffBits = sizeof fh + sizeof ih; fh.bfSize = fh.bfOffBits + ((W * 3 + 3) & ~3) * H;
        ih.biSize = sizeof ih; ih.biWidth = W; ih.biHeight = -H; ih.biPlanes = 1; ih.biBitCount = 24;
        fwrite(&fh, sizeof fh, 1, f); fwrite(&ih, sizeof ih, 1, f);
        for (yy = 0; yy < H; yy++) {
            uint8_t *s = (uint8_t *)dest + (y + yy) * pitch + x * bpp;
            for (xx = 0; xx < W; xx++) memcpy(row + xx * 3, s + xx * bpp, 3);
            fwrite(row, 1, (W * 3 + 3) & ~3, f);
        }
        free(row); fclose(f);
        glog("dump %s", path);
    }
}
#endif

/* YV12（種類 15）：D3D11 Renderer が使う。Y 面の後に V 面・U 面（各 pitch/2 × h/2）が続く。
   Y に文字を描き、文字の下の色差を 128（無彩色）に寄せる。前のフレームの字幕は書き戻す */
static void yv12_restore(void)
{
    int r, cw, ch, cx, cy; uint8_t *cb;
    if (!g_ysave) return;
    for (r = 0; r < g_yh; r++) memcpy((uint8_t *)g_ydest + (g_yy + r) * g_ypitch + g_yx, g_ysave + r * g_yw, g_yw);
    cx = g_yx / 2; cy = g_yy / 2; cw = (g_yw + 1) / 2 + 1; ch = (g_yh + 1) / 2 + 1;
    cb = (uint8_t *)g_ydest + g_ypitch * g_yhh;
    for (r = 0; r < ch; r++) {
        memcpy(cb + (cy + r) * (g_ypitch / 2) + cx, g_csave + r * cw, cw);
        memcpy(cb + (g_ypitch / 2) * (g_yhh / 2) + (cy + r) * (g_ypitch / 2) + cx, g_csave + (ch + r) * cw, cw);
    }
    free(g_ysave); free(g_csave); g_ysave = g_csave = 0;
}
static void yv12_draw(void *dest, int pitch, unsigned hh, int ox, int oy, int W, int H)
{
    int r, c, cw, ch, cx, cy, w = g_tw, h = g_th; uint8_t *yb = (uint8_t *)dest, *ub, *vb;
    if (ox + w > W) w = W - ox;
    if (oy + h > H) h = H - oy;
    if (w <= 0 || h <= 0) return;
    g_ydest = dest; g_yx = ox & ~1; g_yy = oy & ~1; g_yw = w + (ox & 1); g_yh = h + (oy & 1); g_ypitch = pitch; g_yhh = hh;
    if (g_yx + g_yw > W) g_yw = W - g_yx;
    if (g_yy + g_yh > H) g_yh = H - g_yy;
    cx = g_yx / 2; cy = g_yy / 2; cw = (g_yw + 1) / 2 + 1; ch = (g_yh + 1) / 2 + 1;
    if (cx + cw > pitch / 2) cw = pitch / 2 - cx;
    if (cy + ch > (int)hh / 2) ch = hh / 2 - cy;
    g_ysave = (uint8_t *)malloc(g_yw * g_yh); g_csave = (uint8_t *)malloc(cw * ch * 2);
    for (r = 0; r < g_yh; r++) memcpy(g_ysave + r * g_yw, yb + (g_yy + r) * pitch + g_yx, g_yw);
    vb = yb + pitch * hh; ub = vb + (pitch / 2) * (hh / 2);
    for (r = 0; r < ch; r++) {
        memcpy(g_csave + r * cw, vb + (cy + r) * (pitch / 2) + cx, cw);
        memcpy(g_csave + (ch + r) * cw, ub + (cy + r) * (pitch / 2) + cx, cw);
    }
    for (r = 0; r < h; r++) {
        uint8_t *row = yb + (oy + r) * pitch + ox;
        for (c = 0; c < w; c++) {
            int a = g_txt[r * g_tw + c], o = g_out[r * g_tw + c], v = row[c];
            if (o) { int k = o * 3 / 4; v = (v * (255 - k) + 16 * k) / 255; }
            if (a) v = (v * (255 - a) + 235 * a) / 255;
            row[c] = (uint8_t)v;
            if (a || o) {
                int m = a > o ? a : o;
                uint8_t *pu = ub + ((oy + r) / 2) * (pitch / 2) + (ox + c) / 2, *pv = vb + ((oy + r) / 2) * (pitch / 2) + (ox + c) / 2;
                *pu = (uint8_t)((*pu * (255 - m) + 128 * m) / 255);
                *pv = (uint8_t)((*pv * (255 - m) + 128 * m) / 255);
            }
        }
    }
    /* 保存した色差の大きさを restore と揃える */
    if (cw != (g_yw + 1) / 2 + 1 || ch != (g_yh + 1) / 2 + 1) { free(g_ysave); free(g_csave); g_ysave = g_csave = 0; }
}

static int __stdcall hk_Copy(void *bink, void *dest, int pitch, unsigned h, unsigned x, unsigned y, unsigned flags)
{
    int r, i, ms, bpp, W, H, fs, ox, oy, yy, xx, base;
    MSub *s = 0;
    static unsigned logged;
    if (bink != g_bink || !g_cur || !dest) return o_Copy(bink, dest, pitch, h, x, y, flags);
    bpp = bpp_of(flags);
    if (logged != flags) { logged = flags; glog("BinkCopyToBuffer pitch %d h %u at %u,%u flags %x", pitch, h, x, y, flags); }
    if ((flags & 15) == 15 && x == 0 && y == 0) {
        if (g_ysave && g_ydest == dest && g_ypitch == pitch) yv12_restore(); else { free(g_ysave); free(g_csave); g_ysave = g_csave = 0; }
        r = o_Copy(bink, dest, pitch, h, x, y, flags);
        ms = cur_ms(bink);
        for (i = 0; i < g_cur->n; i++) if (ms >= g_cur->subs[i].t0 && ms < g_cur->subs[i].t1) { s = &g_cur->subs[i]; break; }
        if (s) {
            W = ((uint32_t *)bink)[0]; H = ((uint32_t *)bink)[1];
            fs = H * 20 / 360; if (fs < 14) fs = 14;
            if (g_tidx != i) { make_text(s->text, fs, W - fs); g_tidx = i; }
            ox = (W - g_tw) / 2; if (ox < 0) ox = 0;
            oy = H - g_th - fs / 2; if (oy < 0) oy = 0;
            yv12_draw(dest, pitch, h, ox, oy, W, H);
        }
        return r;
    }
    if (!bpp) return o_Copy(bink, dest, pitch, h, x, y, flags);
    if (g_save && g_sdest == dest && g_spitch == pitch) restore_band(); else { free(g_save); g_save = 0; }
    r = o_Copy(bink, dest, pitch, h, x, y, flags);
    ms = cur_ms(bink);
    for (i = 0; i < g_cur->n; i++) if (ms >= g_cur->subs[i].t0 && ms < g_cur->subs[i].t1) { s = &g_cur->subs[i]; break; }
    if (!s) goto out;
    W =((uint32_t *)bink)[0]; H = ((uint32_t *)bink)[1];
    fs = H * 20 / 360; if (fs < 14) fs = 14;
    if (g_tidx != i) { make_text(s->text, fs, W - fs); g_tidx = i; }
    ox = (int)x + (W - g_tw) / 2; if (ox < (int)x) ox = x;
    oy = (int)y + H - g_th - fs / 2; if (oy < (int)y) oy = y;
    /* 下の画素を保存 */
    g_sx = ox; g_sy = oy; g_sw = g_tw; g_sh = g_th; g_sbpp = bpp; g_sdest = dest; g_spitch = pitch;
    if (ox + g_tw > (int)x + W) g_sw = x + W - ox;
    g_save = (uint8_t *)malloc(g_sw * g_sh * bpp);
    for (yy = 0; yy < g_sh; yy++)
        memcpy(g_save + yy * g_sw * bpp, (uint8_t *)dest + (oy + yy) * pitch + ox * bpp, g_sw * bpp);
    for (yy = 0; yy < g_sh; yy++) {
        uint8_t *row = (uint8_t *)dest + (oy + yy) * pitch + ox * bpp;
        base = yy * g_tw;
        for (xx = 0; xx < g_sw; xx++) {
            int a = g_txt[base + xx], o = g_out[base + xx];
            if (o) put(row + xx * bpp, flags, bpp, 0, o * 3 / 4);
            if (a) put(row + xx * bpp, flags, bpp, 255, a);
        }
    }
out:
#ifdef GJP_TEST
    test_dump(bink, dest, pitch, x, y, bpp);
#endif
    return r;
}

static void __stdcall hk_Close(void *bink)
{
    if (bink == g_bink) { g_bink = 0; g_cur = 0; free(g_save); g_save = 0; free(g_ysave); free(g_csave); g_ysave = g_csave = 0; }
    o_Close(bink);
}

/* D3D11 Renderer（GD3D11）は動画を自前で流し、binkw32 の関数を GetProcAddress で取る。
   binkw32.dll のエクスポート表もこちらの関数に向け、そちらの再生にも字幕を付ける */
static void eat_patch(HMODULE m, const char *fn, void *hk)
{
    uint8_t *b = (uint8_t *)m; IMAGE_NT_HEADERS *nt; IMAGE_EXPORT_DIRECTORY *ed; DWORD *names, *funcs; WORD *ords; DWORD i, old;
    if (!m) return;
    nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    if (!nt->OptionalHeader.DataDirectory[0].VirtualAddress) return;
    ed = (IMAGE_EXPORT_DIRECTORY *)(b + nt->OptionalHeader.DataDirectory[0].VirtualAddress);
    names = (DWORD *)(b + ed->AddressOfNames); funcs = (DWORD *)(b + ed->AddressOfFunctions); ords = (WORD *)(b + ed->AddressOfNameOrdinals);
    for (i = 0; i < ed->NumberOfNames; i++) if (!strcmp((char *)(b + names[i]), fn)) {
        DWORD *f = &funcs[ords[i]];
        if (VirtualProtect(f, 4, PAGE_READWRITE, &old)) { *f = (DWORD)((uint8_t *)hk - b); VirtualProtect(f, 4, old, &old); }
        return;
    }
}

void movie_install(void)
{
    o_SetSoundSys = *(SetSoundSys_t *)IAT(BINKSETSOUNDSYS); gjp_wr32(IAT(BINKSETSOUNDSYS), (uint32_t)hk_SetSoundSys);
    o_BinkOpen = *(BinkOpen_t *)IAT(BINKOPEN); gjp_wr32(IAT(BINKOPEN), (uint32_t)hk_BinkOpen);
    o_Copy = *(CopyToBuf_t *)IAT(BINKCOPYTOBUF); gjp_wr32(IAT(BINKCOPYTOBUF), (uint32_t)hk_Copy);
    o_Close = *(BinkClose_t *)IAT(BINKCLOSE); gjp_wr32(IAT(BINKCLOSE), (uint32_t)hk_Close);
    {
        HMODULE bk = GetModuleHandleA("binkw32.dll");
        eat_patch(bk, "_BinkOpen@8", hk_BinkOpen);
        eat_patch(bk, "_BinkCopyToBuffer@28", hk_Copy);
        eat_patch(bk, "_BinkClose@4", hk_Close);
    }
}
