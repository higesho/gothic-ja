/* 日本語の折り返し（禁則処理）
 *  ゲームは ID3DXFont::DrawTextW に DT_WORDBREAK を付けて渡し、D3DX が 1 文字単位で折り返す。
 *  それだと行頭に「、」「。」が来るので、日本語を含む文字列は先に自分で改行を入れてから渡す。
 *  - 行頭禁則（、。」）ー 小書きかな など）は前の文字ごと次の行へ送る
 *  - 行末禁則（「『（）は次の行へ送る
 *  - 英数字の並びは途中で切らない
 *  結果は (フォント, 幅, 文字列) で覚えておく。
 */
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "g3jp.h"
#include "minhook/include/MinHook.h"

typedef struct ID3DXFontW ID3DXFontW;
typedef INT(WINAPI *DrawTextW_t)(void *self, void *spr, LPCWSTR s, INT n, LPRECT r, DWORD fmt, DWORD col);
typedef HDC(WINAPI *GetDC_t)(void *self);
static DrawTextW_t o_DrawTextW;

static int is_cjk(WCHAR c) { return (c >= 0x3000 && c <= 0x9FFF) || (c >= 0xF900 && c <= 0xFAFF) || (c >= 0xFF00 && c <= 0xFFEF); }
static int no_start(WCHAR c) { return c && wcschr(L"、。，．・：；？！ー）」』】〕〉》…‥ぁぃぅぇぉっゃゅょゎァィゥェォッャュョヮヵヶ々～,.!?:;)]}", c) != 0; }
static int no_end(WCHAR c) { return c && wcschr(L"「『（【〔〈《([{", c) != 0; }
static int is_word(WCHAR c) { return (c >= L'0' && c <= L'9') || (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z') || c == L'\'' || c == L'$' || c == L'(' || c == L')' || (c >= 0xC0 && c < 0x250); }

/* ---- 覚えておく表 ---- */
typedef struct WEnt { struct WEnt *next; uint32_t h; void *font; int w; WCHAR *src; WCHAR *dst; } WEnt;
#define WNB 4096
static WEnt *g_wtab[WNB];
static CRITICAL_SECTION g_wcs;
static uint32_t whash(const WCHAR *s, int n)
{
    uint32_t h = 2166136261u; int i;
    for (i = 0; i < n; i++) { h ^= s[i]; h *= 16777619u; }
    return h;
}

/* 文字幅（ピクセル）。DC のフォントで測る */
static int cw(HDC dc, WCHAR c)
{
    SIZE sz;
    if (c == L'\n') return 0;
    GetTextExtentPoint32W(dc, &c, 1, &sz);
    return sz.cx;
}

static WCHAR *do_wrap(void *font, const WCHAR *s, int n, int W)
{
    HDC dc = ((GetDC_t)(*(void ***)font)[8])(font);
    WCHAR *o = (WCHAR *)malloc((n * 2 + 2) * sizeof(WCHAR));
    int *wd = (int *)malloc((n + 1) * sizeof(int));
    int i, on = 0, x = 0, ls = 0;   /* ls: 出力中の行頭位置 */
    for (i = 0; i < n; i++) wd[i] = cw(dc, s[i]);
    for (i = 0; i < n; i++) {
        WCHAR c = s[i];
        if (c == L'\n') { o[on++] = c; x = 0; ls = on; continue; }
        /* 英数字の語は語ごと：語の先頭で語全体の幅を見る */
        if (is_word(c) && (i == 0 || !is_word(s[i - 1]))) {
            int j = i, ww = 0;
            while (j < n && is_word(s[j])) ww += wd[j++];
            if (x > 0 && x + ww > W && ww <= W) { while (on > ls && o[on - 1] == L' ') on--; o[on++] = L'\n'; x = 0; ls = on; }
        }
        if (x > 0 && x + wd[i] > W && !(is_word(c) && i > 0 && is_word(s[i - 1]))) {
            if (c == L' ') { o[on++] = L'\n'; x = 0; ls = on; continue; }
            /* 行頭禁則：c が行頭に来てはいけないなら、前の 1 文字（語なら語ごと）も送る */
            {
                int cut = on, k;
                if (no_start(c)) {
                    k = on - 1;
                    while (k > ls && no_start(o[k])) k--;
                    if (k > ls) cut = k;
                }
                /* 行末禁則：切れ目の直前が開き括弧ならそれも送る */
                while (cut - 1 > ls && no_end(o[cut - 1])) cut--;
                /* 語の途中で切らない */
                while (cut > ls && cut < on && is_word(o[cut]) && is_word(o[cut - 1])) cut--;
                if (cut <= ls) cut = on;
                {
                    int m = on - cut;
                    memmove(o + cut + 1, o + cut, m * sizeof(WCHAR));
                    o[cut] = L'\n'; on++;
                    ls = cut + 1; x = 0;
                    for (k = ls; k < on; k++) x += cw(dc, o[k]);
                }
            }
        }
        if (c == L' ' && x == 0 && on == ls) continue;   /* 行頭の空白は捨てる */
        o[on++] = c; x += wd[i];
    }
    o[on] = 0;
    free(wd);
    return o;
}

static const WCHAR *wrap_get(void *font, const WCHAR *s, int n, int W)
{
    uint32_t h = whash(s, n) ^ (uint32_t)W * 2654435761u ^ (uint32_t)(uintptr_t)font;
    WEnt *e; const WCHAR *r = 0;
    EnterCriticalSection(&g_wcs);
    for (e = g_wtab[h % WNB]; e; e = e->next)
        if (e->h == h && e->font == font && e->w == W && !wcsncmp(e->src, s, n) && !e->src[n]) { r = e->dst; break; }
    if (!r) {
        e = (WEnt *)malloc(sizeof(WEnt));
        e->h = h; e->font = font; e->w = W;
        e->src = (WCHAR *)malloc((n + 1) * sizeof(WCHAR)); memcpy(e->src, s, n * sizeof(WCHAR)); e->src[n] = 0;
        e->dst = do_wrap(font, s, n, W);
        e->next = g_wtab[h % WNB]; g_wtab[h % WNB] = e;
        r = e->dst;
    }
    LeaveCriticalSection(&g_wcs);
    return r;
}

static INT WINAPI h_DrawTextW(void *self, void *spr, LPCWSTR s, INT n, LPRECT r, DWORD fmt, DWORD col)
{
#ifdef G3JP_TEST
    if (s && !wcsncmp(s, L"\x7d4c\x9a13", 2)) {   /* 経験 */
        static int cnt; char b8[256];
        if (cnt++ < 12) {
            { int k = WideCharToMultiByte(CP_UTF8, 0, s, n, b8, sizeof b8 - 1, 0, 0); b8[k > 0 ? (n < 0 ? k - 1 : k) : 0] = 0; }
            glog("DT font=%p n=%d fmt=%x col=%08x r=%d,%d,%d,%d [%s] last=%04x", self, n, fmt, col,
                 r ? r->left : 0, r ? r->top : 0, r ? r->right : 0, r ? r->bottom : 0, b8, n > 0 ? s[n - 1] : 0);
        }
    }
#endif
    if (s && r && (fmt & DT_WORDBREAK) && !(fmt & DT_SINGLELINE)) {
        int len = n < 0 ? (int)wcslen(s) : n, i, cj = 0;
        int W = r->right - r->left;
        for (i = 0; i < len; i++) if (is_cjk(s[i])) { cj = 1; break; }
        if (cj && W > 8) return o_DrawTextW(self, spr, wrap_get(self, s, len, W), -1, r, fmt, col);
    }
    return o_DrawTextW(self, spr, s, n, r, fmt, col);
}

/* 最初に作られたフォントの vtable で DrawTextW をフックする（ID3DXFont は全部同じ vtable） */
void wrap_on_font(void *font)
{
    static int done;
    void **vt;
    if (done || !font) return;
    done = 1;
    InitializeCriticalSection(&g_wcs);
    vt = *(void ***)font;
    if (MH_CreateHook(vt[15], h_DrawTextW, (void **)&o_DrawTextW) == MH_OK) MH_EnableHook(vt[15]);
    glog("wrap: DrawTextW hooked %p", vt[15]);
}
