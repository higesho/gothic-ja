/* 日本語グリフ：ページ画像の生成と PrintChars / GetFontX の差し替え */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <intrin.h>
#include "gjp.h"

typedef void (__fastcall *PrintChars_t)(void *view, void *edx, int x, int y, ZStr *s);
typedef int (__fastcall *GetFontX_t)(void *font, void *edx, ZStr *s);
typedef void *(__cdecl *TexLoad_t)(ZStr *name, int flag);
typedef void (__fastcall *StrTidy_t)(void *s, void *edx, int flag);
typedef void *(__fastcall *StrAssign_t)(void *s, void *edx, const char *p, size_t n);

static PrintChars_t o_PrintChars;
static GetFontX_t o_GetFontX;

#define PAGE 1024
#define MAXPAGES 16
#define NJF 24

typedef struct {
    char name[48];          /* フォント画像名（大文字） */
    int h, em, adv, cw, ch, perrow, perpage;
    uint32_t fill;          /* 0xRRGGBB */
    int outline;
    void *tex[MAXPAGES];
} JF;
static JF g_jf[NJF];
static int g_njf;
static struct { void *font; JF *jf; } g_fcache[64];
static int g_nfcache;

typedef struct { const char *name; uint32_t fill; int outline; } Style;
static const Style g_styles[] = {
    { "FONT_OLD_10_WHITE.TGA",    0xB4A48B, 1 },
    { "FONT_DEFAULT.TGA",         0xB4A48B, 1 },
    { "FONT_OLD_10_WHITE_HI.TGA", 0xFAF8F6, 0 },
    { "FONT_OLD_20_WHITE.TGA",    0xBFA171, 1 },
    { "FONT_OLD_20_WHITE_HI.TGA", 0xFDFCFA, 1 },
    { "FONT_15_WHITE.TGA",        0xBEA171, 1 },
    { "FONT_15_WHITE_HI.TGA",     0xBEA171, 1 },
    { "FONT_10_BOOK.TGA",         0x1A120A, 0 },
    { "FONT_10_BOOK_HI.TGA",      0x1A120A, 0 },
    { "FONT_15_BOOK.TGA",         0x1A120A, 0 },
    { "FONT_15_BOOK_HI.TGA",      0x1A120A, 0 },
    { "FONT_20_BOOK.TGA",         0x1A120A, 0 },
    { "FONT_20_BOOK_HI.TGA",      0x1A120A, 0 },
    { 0, 0xFFFFFF, 1 }
};

/* ---- GDI でグリフを描く ---- */
static WCHAR g_face[64] = L"BIZ UDMincho";
static int g_weight = FW_NORMAL;
static HDC g_dc;
static struct { int em; HFONT f; int ascent; } g_hf[16];
static int g_nhf;

static void gdi_init(void)
{
    char p[MAX_PATH]; char *b; int n;
    static int done;
    if (done) return;
    done = 1;
    GetModuleFileNameA(0, p, MAX_PATH);
    { char *s = strrchr(p, '\\'); if (s) strcpy(s + 1, "GothicJP\\font.ttf"); }
    if (AddFontResourceExA(p, FR_PRIVATE, 0) <= 0) {
        char q[MAX_PATH]; strcpy(q, p); strcpy(strrchr(q, '.'), ".ttc");
        if (AddFontResourceExA(q, FR_PRIVATE, 0) <= 0) glog("font file not found");
    }
    /* font.txt: 1 行目に書体名、2 行目に太さ（400/700 など） */
    strcpy(strrchr(p, '\\') + 1, "font.txt");
    b = (char *)read_all(p, &n);
    if (b) {
        char *l2 = strpbrk(b, "\r\n");
        if (l2) { *l2++ = 0; while (*l2 == '\r' || *l2 == '\n') l2++; if (atoi(l2) > 0) g_weight = atoi(l2); }
        MultiByteToWideChar(CP_UTF8, 0, b, -1, g_face, 63);
        free(b);
    }
    g_dc = CreateCompatibleDC(0);
}
static HFONT gdi_font(int em, int *ascent)
{
    int i; TEXTMETRICW tm;
    for (i = 0; i < g_nhf; i++) if (g_hf[i].em == em) { *ascent = g_hf[i].ascent; return g_hf[i].f; }
    gdi_init();
    g_hf[g_nhf].em = em;
    g_hf[g_nhf].f = CreateFontW(-em, 0, 0, 0, g_weight, 0, 0, 0, SHIFTJIS_CHARSET, OUT_TT_ONLY_PRECIS,
                                CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, g_face);
    SelectObject(g_dc, g_hf[g_nhf].f);
    GetTextMetricsW(g_dc, &tm);
    g_hf[g_nhf].ascent = tm.tmAscent;
    *ascent = tm.tmAscent;
    return g_hf[g_nhf++].f;
}
HFONT font_gdi(int px)
{
    gdi_init();
    return CreateFontW(-px, 0, 0, 0, g_weight, 0, 0, 0, SHIFTJIS_CHARSET, OUT_TT_ONLY_PRECIS,
                       CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, g_face);
}
/* 4 倍の大きさで描いて縮める。縦横それぞれ 1/4 画素ずつずらした 16 通りのうち、
   線がいちばんくっきりする（値の二乗和が大きい）位置を選ぶ。
   そのまま小さく描くと、明朝の細い縦線（刻の刂など）が 2 列に割れて薄くなり、ゲームでは消える */
#define SS 4
static int glyph_render_ss(WCHAR wc, int em, int cw, int ch, uint8_t *dst, int pitch)
{
    static uint8_t buf[256 * 256];
    static uint16_t hi[(64 * SS + 16) * (64 * SS + 16)];
    GLYPHMETRICS gm; MAT2 m = { {0, 1}, {0, 0}, {0, 0}, {0, 1} };
    int asc, n, x, y, bw, ox, oy, top, W = cw * SS + 16, H = ch * SS + 16, sx, sy, bsx = 0, bsy = 0;
    double best = -1;
    HFONT f = gdi_font(em * SS, &asc);
    SelectObject(g_dc, f);
    n = GetGlyphOutlineW(g_dc, wc, GGO_GRAY8_BITMAP, &gm, sizeof buf, buf, &m);
    if (n == GDI_ERROR || n == 0) return 0;
    bw = (gm.gmBlackBoxX + 3) & ~3;
    memset(hi, 0, W * H * sizeof hi[0]);
    ox = (cw * SS - (int)gm.gmCellIncX) / 2 + gm.gmptGlyphOrigin.x + 8;
    top = (ch - em) * SS / 2 + em * SS * 88 / 100;
    oy = top - gm.gmptGlyphOrigin.y + 8;
    for (y = 0; y < (int)gm.gmBlackBoxY; y++) {
        int dy = oy + y;
        if (dy < 0 || dy >= H) continue;
        for (x = 0; x < (int)gm.gmBlackBoxX; x++) {
            int dx = ox + x;
            if (dx >= 0 && dx < W) hi[dy * W + dx] = buf[y * bw + x];
        }
    }
    for (sy = -2; sy <= 1; sy++) for (sx = -2; sx <= 1; sx++) {
        double e = 0;
        for (y = 0; y < ch; y++) for (x = 0; x < cw; x++) {
            int i, j, t = 0, by = y * SS + 8 + sy, bx = x * SS + 8 + sx;
            for (j = 0; j < SS; j++) for (i = 0; i < SS; i++) t += hi[(by + j) * W + bx + i];
            e += (double)t * t;
        }
        if (e > best) { best = e; bsx = sx; bsy = sy; }
    }
    for (y = 0; y < ch; y++) for (x = 0; x < cw; x++) {
        int i, j, t = 0, v, by = y * SS + 8 + bsy, bx = x * SS + 8 + bsx;
        for (j = 0; j < SS; j++) for (i = 0; i < SS; i++) t += hi[(by + j) * W + bx + i];
        v = t * 255 / (64 * SS * SS);
        if (v > 255) v = 255;
        if (v > dst[y * pitch + x]) dst[y * pitch + x] = (uint8_t)v;
    }
    return 1;
}

/* em の正方形に 1 文字を描き、0..255 のアルファを返す（w×h = em×(em+α)） */
int glyph_render(uint16_t euc, int em, int cw, int ch, uint8_t *dst, int pitch)
{
    static uint8_t buf[256 * 256];
    GLYPHMETRICS gm; MAT2 m = { {0, 1}, {0, 0}, {0, 0}, {0, 1} };
    int asc, n, x, y, bw, ox, oy, top;
    WCHAR wc = euc_to_wc((uint8_t)(euc >> 8), (uint8_t)euc);
    HFONT f = gdi_font(em, &asc);
    SelectObject(g_dc, f);
    if (wc == 0x3000) return 1;   /* 全角空白 */
    if (em <= 48 && cw <= 60 && ch <= 60) return glyph_render_ss(wc, em, cw, ch, dst, pitch);
    SelectObject(g_dc, f);
    n = GetGlyphOutlineW(g_dc, wc, GGO_GRAY8_BITMAP, &gm, sizeof buf, buf, &m);
    if (n == GDI_ERROR || n == 0) return 0;
    bw = (gm.gmBlackBoxX + 3) & ~3;
    /* 横は送り幅の中央、縦はベースラインを em の下寄りに合わせる */
    ox = (cw - (int)gm.gmCellIncX) / 2 + gm.gmptGlyphOrigin.x;
    top = (ch - em) / 2 + (asc * em) / (asc + 0 > 0 ? asc : 1);
    top = (ch - em) / 2 + em * 88 / 100;  /* ベースライン位置 */
    oy = top - gm.gmptGlyphOrigin.y;
    for (y = 0; y < (int)gm.gmBlackBoxY; y++) {
        int dy = oy + y;
        if (dy < 0 || dy >= ch) continue;
        for (x = 0; x < (int)gm.gmBlackBoxX; x++) {
            int dx = ox + x, v;
            if (dx < 0 || dx >= cw) continue;
            v = buf[y * bw + x] * 255 / 64;
            if (v > dst[dy * pitch + dx]) dst[dy * pitch + dx] = (uint8_t)v;
        }
    }
    return 1;
}

/* ---- 文字の割り当て ---- */
void font_basechars(void)
{
    /* 訳に出てこなくても使う可能性のある記号・かな */
    static const char *extra = "　、。，．・：；？！゛゜´｀¨＾￣＿ヽヾゝゞ〃仝々〆〇ー―‐／＼～∥｜…‥‘’“”（）〔〕［］｛｝〈〉《》「」『』【】＋－±×÷＝≠＜＞≦≧∞∴♂♀°′″℃￥＄￠￡％＃＆＊＠§☆★○●◎◇◆□■△▲▽▼※〒→←↑↓〓"
        "０１２３４５６７８９ＡＢＣＤＥＦＧＨＩＪＫＬＭＮＯＰＱＲＳＴＵＶＷＸＹＺａｂｃｄｅｆｇｈｉｊｋｌｍｎｏｐｑｒｓｔｕｖｗｘｙｚ"
        "ぁあぃいぅうぇえぉおかがきぎくぐけげこごさざしじすずせぜそぞただちぢっつづてでとどなにぬねのはばぱひびぴふぶぷへべぺほぼぽまみむめもゃやゅゆょよらりるれろゎわゐゑをん"
        "ァアィイゥウェエォオカガキギクグケゲコゴサザシジスズセゼソゾタダチヂッツヅテデトドナニヌネノハバパヒビピフブプヘベペホボポマミムメモャヤュユョヨラリルレロヮワヰヱヲンヴヵヶ";
    char *e = utf8_to_euc(extra, (int)strlen(extra));
    add_chars(e); free(e);
}

static JF *jf_for(void *font)
{
    int i; JF *j; const Style *st; char nm[64]; ZStr *zn;
    for (i = 0; i < g_nfcache; i++) if (g_fcache[i].font == font) return g_fcache[i].jf;
    zn = FONT_NAME(font);
    if (!zn->ptr || zn->len >= sizeof nm) return 0;
    memcpy(nm, zn->ptr, zn->len); nm[zn->len] = 0; _strupr(nm);
    j = 0;
    for (i = 0; i < g_njf; i++) if (!strcmp(g_jf[i].name, nm) && g_jf[i].h == FONT_H(font)) { j = &g_jf[i]; break; }
    if (!j && g_njf < NJF) {
        j = &g_jf[g_njf++];
        memset(j, 0, sizeof *j);
        strncpy(j->name, nm, sizeof j->name - 1);
        j->h = FONT_H(font);
        if (j->h < 8) j->h = 8;
        if (j->h > 120) j->h = 120;
        for (st = g_styles; st->name; st++) if (!strcmp(st->name, nm)) break;
        j->fill = st->fill; j->outline = st->outline;
        j->em = (j->h * 88 + 50) / 100;
        j->adv = j->em + (j->outline ? 1 : 0);
        /* 1 文字の枠：上下左右に 1 画素の空きを付ける（縁の線を描いても隣の文字の画素を拾わない） */
        j->cw = j->adv + 2; j->ch = j->h + 2;
        j->perrow = PAGE / j->cw;
        j->perpage = j->perrow * (PAGE / j->ch - 1);   /* 最後の 1 行は空け、位置合わせ用の透明文字に使う */
        glog("jf %d %s h=%d em=%d adv=%d perpage=%d", (int)(j - g_jf), nm, j->h, j->em, j->adv, j->perpage);
    }
    if (g_nfcache < 64) { g_fcache[g_nfcache].font = font; g_fcache[g_nfcache].jf = j; g_nfcache++; }
    return j;
}

/* GJPffpp-C.TEX の中身（ZTEX, BGRA_8888, mip 1） */
int font_page_file(const char *base, uint8_t **data, int *n)
{
    int fi, pg, g, k;
    JF *j; uint8_t *out, *alpha; uint32_t *px;
    if (sscanf(base + 3, "%2d%2d", &fi, &pg) != 2 || fi >= g_njf) return 0;
    j = &g_jf[fi];
    *n = 36 + PAGE * PAGE * 4;
    out = (uint8_t *)calloc(1, *n);
    memcpy(out, "ZTEX", 4);
    {
        uint32_t *h = (uint32_t *)(out + 4);
        h[0] = 0; h[1] = 3 /* BGRA_8888: メモリ順 B,G,R,A */; h[2] = PAGE; h[3] = PAGE; h[4] = 1; h[5] = PAGE; h[6] = PAGE; h[7] = 0;
    }
    alpha = (uint8_t *)calloc(1, PAGE * PAGE);
    for (k = 0; k < j->perpage; k++) {
        int cx, cy;
        g = pg * j->perpage + k;
        if (g >= g_nglyph) break;
        cx = (k % j->perrow) * j->cw; cy = (k / j->perrow) * j->ch;
        glyph_render(g_glyph[g], j->em, j->adv, j->h, alpha + (cy + 1) * PAGE + cx + 1, PAGE);
    }
    px = (uint32_t *)(out + 36);
    {
        int x, y;
        uint32_t fr = (j->fill >> 16) & 255, fg = (j->fill >> 8) & 255, fb = j->fill & 255;
        const uint32_t dr = 18, dg = 14, db = 10;
        for (y = 0; y < PAGE; y++) for (x = 0; x < PAGE; x++) {
            uint32_t a = alpha[y * PAGE + x], o = 0, A, r, gg, b;
            if (j->outline) {
                int dx, dy;
                for (dy = -1; dy <= 1; dy++) for (dx = -1; dx <= 1; dx++) {
                    int xx = x + dx, yy = y + dy;
                    if (xx >= 0 && yy >= 0 && xx < PAGE && yy < PAGE && alpha[yy * PAGE + xx] > o) o = alpha[yy * PAGE + xx];
                }
                o = o * 9 / 10;
            }
            A = a > o ? a : o;
            if (!A) continue;
            r = (fr * a + dr * (A - a)) / A; gg = (fg * a + dg * (A - a)) / A; b = (fb * a + db * (A - a)) / A;
            px[y * PAGE + x] = (A << 24) | (r << 16) | (gg << 8) | b;
        }
    }
#ifdef GJP_TEST
    {   /* ページ画像を GothicJP\page_<名>.raw（PAGE×PAGE の BGRA）に書き出す */
        char path[MAX_PATH]; FILE *f; sprintf(path, "%spage_%.7s.raw", gjp_dir(), base);
        if ((f = fopen(path, "wb")) != 0) { fwrite(out + 36, 1, PAGE * PAGE * 4, f); fclose(f); }
        { int gi = g_gidx[0xB9EF] - 1; glog("koku gi=%d page=%d cell=%d perrow=%d cw=%d ch=%d", gi, gi / j->perpage, gi % j->perpage, j->perrow, j->cw, j->ch); }
    }
#endif
    free(alpha);
    *data = out;
    glog("page %s: font %d page %d", base, fi, pg);
    return 1;
}

static void zs_make(ZStr *z, const char *s)
{
    memset(z, 0, sizeof *z);
    ((StrTidy_t)A_STR_TIDY)((char *)z + 4, 0, 0);
    ((StrAssign_t)A_STR_ASSIGN)((char *)z + 4, 0, s, strlen(s));
    z->vt = (void *)A_ZSTRING_VT;
}
static void zs_free(ZStr *z) { ((StrTidy_t)A_STR_TIDY)((char *)z + 4, 0, 1); }

static void *page_tex(JF *j, int pg)
{
    if (pg >= MAXPAGES) return 0;
    if (!j->tex[pg]) {
        char nm[32]; ZStr z;
        sprintf(nm, "GJP%02d%02d.TGA", (int)(j - g_jf), pg);
        zs_make(&z, nm);
        j->tex[pg] = ((TexLoad_t)A_TEXLOAD)(&z, 1);
        zs_free(&z);
        glog("load %s -> %p", nm, j->tex[pg]);
    }
    return j->tex[pg];
}

#define ISJP(p, i, n) ((i) + 1 < (n) && (p)[i] >= 0xA1 && (p)[(i) + 1] >= 0xA1)

static int has_jp(const uint8_t *p, int n)
{
    int i;
    for (i = 0; i + 1 < n; i++) if (p[i] >= 0xA1 && p[i + 1] >= 0xA1) return 1;
    return 0;
}

/* 日本語どうしの間の半角空白は「折り返し位置」の印（訳文に埋めてある）。幅 0 で描かない */
static int is_break_space(const uint8_t *p, int i, int n)
{
    return p[i] == 0x20 && i >= 2 && p[i - 1] >= 0xA1 && p[i - 2] >= 0xA1 && i + 1 < n && p[i + 1] >= 0xA1;
}

/* D3D11 Renderer など、PrintChars を置き換えて文字を拡大して描く描画系につないだときは 1。
   区間ごとに x をずらすと拡大分だけ重なるので、各区間を行頭から描き、前に透明な文字を並べて位置を合わせる */
static int g_chained;
/* 位置合わせ文字は 0xEA〜0xFF（PrintLine は 0x20 以下を空白扱いで飛ばすため、高い番号を使う）。
   日本語の区間の差し替え番号は 0x21〜0xE9 に収める */
#define PADC0 0xEA
static const uint8_t g_padc[] = { 0xFF, 0xFE, 0xFD, 0xFC, 0xFB, 0xFA, 0xF9, 0xF8, 0xF7, 0xF6, 0xF5, 0xF4, 0xF3, 0xF2, 0xF1, 0xF0, 0xEF, 0xEE, 0xED, 0xEC, 0xEB, 0xEA };
/* 前に並ぶ文字列 pre（n 個。0〜255 は文字の幅、0x100|c は空白などの文字 c そのもの）と同じ送りになる透明な文字列を dst に書き、文字数を返す。
   拡大のとき文字ごとに幅を整数へ丸める描画（D3D11 Renderer での PrintLine）でも位置が合うよう、必ず 1 文字を 1 文字で置き換える。u/v は透明な点 */
static int pad_make(void *font, const uint16_t *pre, int n, float u, float v, uint8_t *dst)
{
    uint8_t *fw = FONT_W(font); float *u0 = FONT_UV0(font), *u1 = FONT_UV1(font);
    int i, q, used = 0, wd[sizeof g_padc];
    for (i = 0; i < n; i++) {
        if (pre[i] & 0x100) { dst[i] = (uint8_t)pre[i]; continue; }
        for (q = 0; q < used; q++) if (wd[q] == pre[i]) break;
        if (q == used) {
            if (used < (int)sizeof g_padc) {
                int c = g_padc[q];
                wd[used++] = pre[i]; fw[c] = (uint8_t)pre[i];
                u0[c * 2] = u1[c * 2] = u; u0[c * 2 + 1] = u1[c * 2 + 1] = v;
            } else {   /* 幅の種類が多すぎるときは、いちばん近い幅で代える */
                int k, d = 999;
                for (k = 0; k < used; k++) if (abs(wd[k] - pre[i]) < d) { d = abs(wd[k] - pre[i]); q = k; }
            }
        }
        dst[i] = g_padc[q];
    }
    return n;
}

/* 文字列を ASCII の区間と日本語の区間に分けて描く。fn(ctx, x, 部分文字列) が元の描画を呼ぶ */
typedef void (*DrawFn)(void *ctx, int x, ZStr *z);
static void jp_draw(void *font, JF *j, ZStr *s0, int x, DrawFn fn, void *ctx)
{
    const uint8_t *p; int n, i, cx;
    static uint8_t bw[256]; static float bu0[512], bu1[512];
    uint8_t buf[512];
    static uint8_t ab[4096 + 4096];
    static uint16_t pre[4096]; int npre = 0;   /* ここまでに描いた文字の幅（位置合わせ用） */
    static uint8_t fb[4096]; ZStr sf, *s = &sf;
    /* 折り返し印の空白を除く */
    {
        const uint8_t *q = (const uint8_t *)s0->ptr; int m = (int)s0->len, k = 0;
        if (m > (int)sizeof fb - 1) m = sizeof fb - 1;
        for (i = 0; i < m; i++) {
            if (q[i] >= 0xA1 && i + 1 < m && q[i + 1] >= 0xA1) { fb[k++] = q[i]; fb[k++] = q[i + 1]; i++; continue; }
            if (is_break_space(q, i, m)) continue;
            fb[k++] = q[i];
        }
        fb[k] = 0;
        sf = *s0; sf.ptr = (char *)fb; sf.len = k;
    }
    p = (const uint8_t *)s->ptr; n = (int)s->len;
    i = 0; cx = x;
    while (i < n) {
        ZStr z;
        z.vt = s->vt; z.al = s->al; z.res = 0;
        if (ISJP(p, i, n)) {
            int k = 0, nslot = 0, pg = -1, q;
            uint16_t slotc[223];
            void *tex, *otex;
            while (ISJP(p, i, n) && k < (int)sizeof buf) {
                uint16_t c = (uint16_t)(p[i] << 8 | p[i + 1]);
                int gi = g_gidx[c] ? g_gidx[c] - 1 : -1, gp, sl = -1;
                if (gi < 0) { gi = g_gidx[0xA1A9] ? g_gidx[0xA1A9] - 1 : 0; c = 0xA1A9; }  /* 未知の文字は？に */
                gp = gi / j->perpage;
                if (pg < 0) pg = gp;
                if (gp != pg) break;
                for (q = 0; q < nslot; q++) if (slotc[q] == c) { sl = q; break; }
                if (sl < 0) { if (nslot >= PADC0 - 0x21) break; sl = nslot; slotc[nslot++] = c; }
                buf[k++] = (uint8_t)(0x21 + sl);
                i += 2;
            }
            tex = page_tex(j, pg);
            if (tex && k) {
                uint8_t *fw = FONT_W(font); float *u0 = FONT_UV0(font), *u1 = FONT_UV1(font);
                memcpy(bw, fw, 256); memcpy(bu0, u0, sizeof bu0); memcpy(bu1, u1, sizeof bu1);
                otex = FONT_TEX(font);
                for (q = 0; q < nslot; q++) {
                    int gi = g_gidx[slotc[q]] - 1, kk = gi % j->perpage, slot = 0x21 + q;
                    float gx = (float)((kk % j->perrow) * j->cw + 1), gy = (float)((kk / j->perrow) * j->ch + 1);
                    fw[slot] = (uint8_t)j->adv;
                    u0[slot * 2] = gx / PAGE; u0[slot * 2 + 1] = gy / PAGE;
                    u1[slot * 2] = (gx + j->adv) / PAGE; u1[slot * 2 + 1] = (gy + j->h) / PAGE;   /* 画素と 1 対 1 */
                }
                FONT_TEX(font) = tex;
                if (g_chained) {
                    int row = PAGE / j->ch - 1, np;
                    np = pad_make(font, pre, npre, 0.5f / PAGE, (row * j->ch + j->ch / 2) / (float)PAGE, ab);
                    memcpy(ab + np, buf, k);
                    z.ptr = (char *)ab; z.len = k + np;
                    fn(ctx, x, &z);
                } else {
                    z.ptr = (char *)buf; z.len = k;
                    fn(ctx, cx, &z);
                }
                FONT_TEX(font) = otex;
                memcpy(fw, bw, 256); memcpy(u0, bu0, sizeof bu0); memcpy(u1, bu1, sizeof bu1);
            }
            cx += k * (j->adv + 1);
            for (q = 0; q < k && npre < 4096; q++) pre[npre++] = (uint16_t)j->adv;
        } else {
            int st = i, w = 0, q;
            uint8_t *fw = FONT_W(font);
            while (i < n && !ISJP(p, i, n)) {
                uint8_t c = p[i];
                if (c > 0x20) w += fw[c] + 1; else if (c == 0x20) w += fw[0x20];
                i++;
            }
            if (g_chained && cx != x) {
                /* 透明な点として空白（0x20）の画像の位置を使う */
                float *u0 = FONT_UV0(font), *u1 = FONT_UV1(font);
                int np;
                memcpy(bw, fw, 256); memcpy(bu0, u0, sizeof bu0); memcpy(bu1, u1, sizeof bu1);
                np = pad_make(font, pre, npre, (u0[0x40] + u1[0x40]) / 2, (u0[0x41] + u1[0x41]) / 2, ab);
                memcpy(ab + np, p + st, i - st);
                z.ptr = (char *)ab; z.len = np + i - st;
                fn(ctx, x, &z);
                memcpy(fw, bw, 256); memcpy(u0, bu0, sizeof bu0); memcpy(u1, bu1, sizeof bu1);
            } else {
                z.ptr = (char *)(p + st); z.len = i - st;
                fn(ctx, cx, &z);
            }
            cx += w;
            for (q = st; q < i && npre < 4096; q++) pre[npre++] = p[q] > 0x20 ? fw[p[q]] : (uint16_t)(0x100 | p[q]);
        }
    }
}

/* zCView::PrintChars(x, y, str) */
typedef struct { void *view; int y; } PCctx;
static void pc_fn(void *c, int x, ZStr *z) { PCctx *k = (PCctx *)c; o_PrintChars(k->view, 0, x, k->y, z); }
/* 描画時の置き換え：exe の固定文字列（exe.tsv）と日誌の日付「1.」→「1」。
   元の描画関数は ptr[-1]（参照カウント）を書き換えるので、buf[0]=0 の後ろに写して渡す */
static ZStr *fix_set(ZStr *s, ZStr *tmp, char *buf, int bufn, const char *v, int vn)
{
    if (vn + 2 > bufn) return s;
    buf[0] = 0; memcpy(buf + 1, v, vn); buf[1 + vn] = 0;
    *tmp = *s; tmp->ptr = buf + 1; tmp->len = vn; tmp->res = vn;
    return tmp;
}
static ZStr *fix_text(ZStr *s, ZStr *tmp, char *buf, int bufn)
{
    const char *v; const uint8_t *p = (const uint8_t *)s->ptr; int n = (int)s->len, i = 0;
    if (n <= 0 || has_jp(p, n)) return s;
    if ((v = map_get(&g_exe, s->ptr, n)) != 0) return fix_set(s, tmp, buf, bufn, v, (int)strlen(v));
    while (i < n && p[i] >= '0' && p[i] <= '9') i++;
    if (i > 0 && i + 1 == n && p[i] == '.') return fix_set(s, tmp, buf, bufn, s->ptr, i);
    return s;
}
static void __fastcall hk_PrintChars(void *view, void *edx, int x, int y, ZStr *s)
{
    void *font = *(void **)((char *)view + 0x64)   /* G2: zCView::font */;
    JF *j; PCctx c; ZStr tz; char tb[256];
    if (!font || !s || !s->ptr) { o_PrintChars(view, 0, x, y, s); return; }
#ifdef GJP_TEST
    test_drawn(s->ptr, x, y);
#endif
    s = fix_text(s, &tz, tb, sizeof tb);
    if (!has_jp((const uint8_t *)s->ptr, (int)s->len) || !(j = jf_for(font))) { o_PrintChars(view, 0, x, y, s); return; }
    c.view = view; c.y = y;
    jp_draw(font, j, s, x, pc_fn, &c);
}

/* 1 行描画（会話の選択肢など）A_PRINTLINE: ecx=view, edx=行（+8 x, +0xc y, +0x14 zSTRING）, [font], [?] */
static void *o_PrintLine;
static __declspec(naked) void __stdcall call_PrintLine(void *v, void *t, void *f, int a)
{
    __asm {
        mov ecx, [esp + 4]
        mov edx, [esp + 8]
        push dword ptr [esp + 16]
        push dword ptr [esp + 16]
        call o_PrintLine
        ret 16
    }
}
typedef struct { void *view; uint8_t *line; void *font; int a; } PLctx;
static void pl_fn(void *c, int x, ZStr *z)
{
    PLctx *k = (PLctx *)c;
    uint8_t tmp[0x40];
    /* 元関数は文字列に _Freeze を掛け、ptr[-1]（参照カウント）を書き換える。
       断片の途中を指したまま渡すと前の文字や他の変数を壊すので、
       参照カウント 0 の独立したバッファに写して渡す */
    char sb[1 + 1024 + 1]; ZStr zs = *z; uint32_t n = z->len < 1024 ? z->len : 1024;
    sb[0] = 0; memcpy(sb + 1, z->ptr, n); sb[1 + n] = 0;
    zs.ptr = sb + 1; zs.len = n; zs.res = n;
    memcpy(tmp, k->line, sizeof tmp);
    *(int *)(tmp + 8) = x;
    memcpy(tmp + 0x14, &zs, sizeof(ZStr));
    call_PrintLine(k->view, tmp, k->font, k->a);
}
static void __stdcall my_PrintLine(void *view, uint8_t *line, void *font, int a)
{
    ZStr *s = (ZStr *)(line + 0x14); JF *j; PLctx c;
    if (!font || !s->ptr) { call_PrintLine(view, line, font, a); return; }
#ifdef GJP_TEST
    test_drawn(s->ptr, *(int *)(line + 8), *(int *)(line + 0xc));
#endif
    if (!has_jp((const uint8_t *)s->ptr, (int)s->len) || !(j = jf_for(font))) { call_PrintLine(view, line, font, a); return; }
    c.view = view; c.line = line; c.font = font; c.a = a;
    jp_draw(font, j, s, *(int *)(line + 8), pl_fn, &c);
}
static __declspec(naked) void hk_PrintLine(void)
{
    __asm {
        push dword ptr [esp + 8]
        push dword ptr [esp + 8]
        push edx
        push ecx
        call my_PrintLine
        ret 8
    }
}

static int __fastcall hk_GetFontX(void *font, void *edx, ZStr *s);
/* D3D11 Renderer（GD3D11）などは起動後に PrintChars の入口を自分の jmp で上書きする。
   見つけたら、その飛び先を「元の関数」として呼ぶようにし、こちらの jmp を書き戻す */
static void rehook(uint32_t a, void *fn, void **orig, const char *name)
{
    uint8_t *p = (uint8_t *)a, j[5]; uint32_t mine, t;
    if (!a || !*orig) return;
    mine = (uint32_t)fn - (a + 5);
    if (p[0] == 0xE9 && *(uint32_t *)(p + 1) == mine) return;
    if (p[0] != 0xE9) { static int warned; if (!warned++) glog("rehook %s: %02x %02x %02x (not jmp)", name, p[0], p[1], p[2]); return; }
    t = a + 5 + *(int32_t *)(p + 1);
    *orig = (void *)t;
    if (fn == (void *)hk_PrintChars) g_chained = 1;
    j[0] = 0xE9; *(uint32_t *)(j + 1) = mine;
    gjp_wr(a, j, 5);
    glog("rehook %s: chained to %08x", name, t);
}
void font_recheck(void)
{
    rehook(A_PRINTCHARS, hk_PrintChars, (void **)&o_PrintChars, "PrintChars");
    rehook(A_GETFONTX, hk_GetFontX, (void **)&o_GetFontX, "GetFontX");
    rehook(A_PRINTLINE, hk_PrintLine, &o_PrintLine, "PrintLine");
}

/* D3D11 Renderer は文字を「swimBar の幅 / 180」倍に拡大して描く（最初に読めた値を使い続ける）。
   幅も同じ倍率で返さないと、折り返しと中央寄せが拡大前の幅で決まり、行の右が枠で切れる */
static float text_scale(void)
{
    static int saved = -1;
    if (!g_chained) return 1.0f;
    if (saved < 0 && A_OGAME) {
        __try {
            uint8_t *g = *(uint8_t **)A_OGAME, *bar;
            if (g && (bar = *(uint8_t **)(g + 0x90)) != 0) {
                int px = *(int *)(bar + 0x5c);   /* zCView::psizex */
                if (px > 0 && px < 10000) { saved = px; glog("text scale %d/180", px); }
            }
        } __except (1) { saved = 180; }
    }
    return saved > 0 ? saved / 180.0f : 1.0f;
}

static int __fastcall hk_GetFontX(void *font, void *edx, ZStr *s)
{
    const uint8_t *p; int w = 0, i, n; JF *j = 0; uint8_t *fw;
    font_recheck();
    if (!s || !s->ptr) return 0;
    p = (const uint8_t *)s->ptr; n = (int)strlen(s->ptr);
    fw = FONT_W(font);
    for (i = 0; i < n; ) {
        if (p[i] >= 0xA1 && i + 1 < n && p[i + 1] >= 0xA1) {
            if (!j) j = jf_for(font);
            w += (j ? j->adv : FONT_H(font)) + 1;
            i += 2;
        } else {
            if (!is_break_space(p, i, n)) w += fw[p[i]] + 1;
            i++;
        }
    }
    if (g_chained) { float k = text_scale(); if (k != 1.0f) w = (int)(w * k + 0.5f); }
    return w;
}

void font_install(void)
{
    o_PrintChars = (PrintChars_t)gjp_hook(A_PRINTCHARS, 6, "\x64\xa1\x00\x00\x00\x00", hk_PrintChars);
    o_GetFontX = (GetFontX_t)gjp_hook(A_GETFONTX, 5, "\x8b\x54\x24\x04\x56", hk_GetFontX);
#ifdef GJP_TEST
    if (!getenv("GJP_NOPL"))
#endif
    o_PrintLine = gjp_hook(A_PRINTLINE, 6, "\x55\x8b\xec\x83\xe4\xf8", hk_PrintLine);
    /* 折り返しの区切り文字 " #+*~`´=/&\\\n\t" の ´(0xB4) は EUC の第 1 バイト（器 など）と
       重なり、漢字の途中で行が切れる。空白に置き換える */
    {
        static const char d1[] = " #+*~`\xb4=/&\\\n\t";
        uint32_t a = gjp_find_data(d1, sizeof d1);
        if (a) gjp_wr(a + 6, " ", 1); else glog("delimiter string not found");
    }
    /* 文書（DOC_PRINTLINES）などの折り返しが使う 2 本目の区切り文字列。´(0xB4) と §(0xA7) が EUC の文字の中で切れる */
    {
        static const char d2[] = " -_#+*~`\xb4=/&%$\xa7\"{[]})\\\n";
        uint32_t a = gjp_find_data(d2, sizeof d2);
        if (a) { gjp_wr(a + 8, " ", 1); gjp_wr(a + 14, " ", 1); } else glog("delimiter string 2 not found");
    }
    glog("font hooks %p %p", o_PrintChars, o_GetFontX);
}
