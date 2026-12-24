/* 訳文: ArcaniA_JP\text.tsv（表名 TAB ID TAB 日本語 TAB 英語）を読み、ゲームの文字列表 *.bin を訳入りで作り直す */
#include "arcjp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { uint32_t id; const wchar_t *ja; } Row;
static Row *g_r; static int g_n;
static int cmp(const void *a, const void *b) { uint32_t x = ((const Row *)a)->id, y = ((const Row *)b)->id; return x < y ? -1 : x > y; }
static int hexv(wchar_t c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
/* \n と {xx}（ゲームの制御文字。xx は 16 進）を元に戻す */
static void unesc(wchar_t *s)
{
    wchar_t *d = s;
    while (*s) {
        if (s[0] == '\\' && s[1] == 'n') { *d++ = '\n'; s += 2; }
        else if (s[0] == '{' && hexv(s[1]) >= 0 && hexv(s[2]) >= 0 && s[3] == '}') { *d++ = (wchar_t)(hexv(s[1]) * 16 + hexv(s[2])); s += 4; }
        else *d++ = *s++;
    }
    *d = 0;
}
int text_load(void)
{
    char p[MAX_PATH]; FILE *f; long n; char *b; wchar_t *w, *s, *e; int m, cap = 0;
    sprintf(p, "%stext.tsv", g_dir); if (!(f = fopen(p, "rb"))) return 0;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET); b = malloc(n + 1); n = (long)fread(b, 1, n, f); b[n] = 0; fclose(f);
    m = MultiByteToWideChar(CP_UTF8, 0, b, n, 0, 0); w = malloc((m + 1) * 2); MultiByteToWideChar(CP_UTF8, 0, b, n, w, m); w[m] = 0; free(b);
    s = w; if (*s == 0xfeff) s++;
    for (; *s; s = e) {
        wchar_t *c[3], *q; int k = 0;
        e = wcschr(s, '\n'); if (e) *e++ = 0; else e = s + wcslen(s);
        q = wcschr(s, '\r'); if (q) *q = 0;
        if (*s == '#' || !*s) continue;
        for (q = s; k < 3 && q; k++) { c[k] = q; q = wcschr(q, '\t'); if (q) *q++ = 0; }
        if (k < 3 || !*c[2]) continue;
        if (g_n == cap) { cap = cap ? cap * 2 : 16384; g_r = realloc(g_r, cap * sizeof *g_r); }
        unesc(c[2]); g_r[g_n].id = wcstoul(c[1], 0, 10); g_r[g_n].ja = c[2]; if (g_r[g_n].id) g_n++;
    }
    qsort(g_r, g_n, sizeof *g_r, cmp); return g_n;
}
static const wchar_t *look(uint32_t id) { Row k, *r; k.id = id; r = g_n ? bsearch(&k, g_r, g_n, sizeof k, cmp) : 0; return r ? r->ja : 0; }
#define U(o) (*(uint32_t *)(d + (o)))
/* 見出し 9 語: 名前の長さ, 名前の位置, 件数, 索引, 逆引き件数, 逆引き, 本文, 本文バイト数, 見出し語 */
uint8_t *text_rebuild(const uint8_t *d, uint32_t n, uint32_t *out)
{
    uint32_t c, ix, tx, tn, ks, i, pos = 0, cap, hit = 0; uint8_t *o; wchar_t *t; uint32_t tail;
    if (n < 40) return 0;
    c = U(8); ix = U(12); tx = U(24); tn = U(28); ks = U(32);
    if (ix != 36 || !c || c > 200000 || ix + c * 20 > n || tx + tn > n || ks != tx + tn || (tn & 1)) return 0;
    tail = n - ks; cap = tn / 2 + 16;
    for (i = 0; i < c; i++) { const uint32_t *e = (const uint32_t *)(d + ix + 20 * i); const wchar_t *j; if (e[1]) continue; if (e[2] * 2 >= tn) return 0; if ((j = look(e[0]))) cap += (uint32_t)wcslen(j) + 1; else cap += (uint32_t)wcslen((const wchar_t *)(d + tx) + e[2]) + 1; }
    o = malloc(tx + cap * 2 + tail); memcpy(o, d, tx); t = (wchar_t *)(o + tx);
    for (i = 0; i < c; i++) {
        uint32_t *e = (uint32_t *)(o + ix + 20 * i); const wchar_t *s; uint32_t l;
        if (e[1]) continue;
        s = look(e[0]); if (s) hit++; else s = (const wchar_t *)(d + tx) + e[2];
        l = (uint32_t)wcslen(s) + 1; memcpy(t + pos, s, l * 2); e[2] = pos; pos += l;
    }
    ((uint32_t *)o)[7] = pos * 2; ((uint32_t *)o)[8] = tx + pos * 2; memcpy(o + tx + pos * 2, d + ks, tail);
    *out = tx + pos * 2 + tail; glog("text %u/%u %u -> %u bytes", hit, c, n, *out); return o;
}
