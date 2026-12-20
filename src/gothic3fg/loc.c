/* 文字列表の差し替え
 *  eCLocAdmin::Read / ReadBinary（Engine.dll の公開関数）が終わったら、
 *  いまの言語の eCLocTable（ハッシュ表：bucket 配列 +0、bucket 数 +4、
 *  ノード = { bCString id +0, bCUnicodeString text +4, stage +8, next +0xC }）をたどり、
 *  text.tsv に訳がある ID の text を SetText で置き換える。
 */
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "g3jp.h"
#include "minhook/include/MinHook.h"

/* ---- ID → 訳 ---- */
typedef struct Ent { struct Ent *next; uint32_t h, eh; const WCHAR *v; char k[1]; } Ent;
static Ent **g_tab; static int g_nb = 1 << 16, g_count;
static uint32_t fnv(const char *s)
{
    uint32_t h = 2166136261u;
    for (; *s; s++) { h ^= (uint8_t)*s; h *= 16777619u; }
    return h;
}
/* 英文の照合用ハッシュ：ASCII の英数字だけを小文字で数える（空白・記号・引用符の違いは無視）。
 * 同じ ID で英文が版ごとに違う行（1.6 と 1.75）を、読み込まれた英文で選び分けるため */
static uint32_t enhash_w(const WCHAR *s)
{
    uint32_t h = 2166136261u;
    for (; s && *s; s++) {
        WCHAR c = *s;
        if (c >= 'A' && c <= 'Z') c += 32;
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) continue;
        h ^= (uint8_t)c; h *= 16777619u;
    }
    return h;
}
static uint32_t enhash_a(const char *s)
{
    uint32_t h = 2166136261u;
    for (; s && *s; s++) {
        char c = *s;
        if (c >= 'A' && c <= 'Z') c += 32;
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) continue;
        h ^= (uint8_t)c; h *= 16777619u;
    }
    return h;
}
/* en が 0 なら最初の行。複数あれば英文の合う行、なければ最初の行 */
static const WCHAR *loc_pick(const char *id, const WCHAR *en)
{
    uint32_t h = fnv(id), eh = 0; Ent *e, *first = 0; int n = 0;
    for (e = g_tab[h & (g_nb - 1)]; e; e = e->next) {
        if (e->h != h || strcmp(e->k, id)) continue;
        if (!first) first = e;
        if (!en) break;
        if (!n++) eh = enhash_w(en);
        if (e->eh == eh) return e->v;
    }
    return first ? first->v : 0;
}
const WCHAR *loc_get(const char *id) { return loc_pick(id, 0); }
static void put(const char *k, const WCHAR *v, uint32_t eh)
{
    uint32_t h = fnv(k); int n = (int)strlen(k);
    Ent *e = (Ent *)malloc(sizeof(Ent) + n);
    Ent **pp;
    e->h = h; e->eh = eh; e->v = v; memcpy(e->k, k, n + 1); e->next = 0;
    /* ファイルの順に並べる（先の行が「最初の行」） */
    for (pp = &g_tab[h & (g_nb - 1)]; *pp; pp = &(*pp)->next) ;
    *pp = e; g_count++;
    return;
}

/* text.tsv: ID<TAB>訳<TAB>英文（UTF-8）。# で始まる行は注釈。
 * 同じ ID の行が複数あるときは、3 列目の英文が読み込まれた英文と合う行を使う */
static void load_tsv(void)
{
    char p[MAX_PATH]; int n; char *b, *s;
    sprintf(p, "%stext.tsv", g_dir);
    b = (char *)read_all(p, &n);
    if (!b) { glog("no %s", p); return; }
    s = b; if ((uint8_t)s[0] == 0xEF) s += 3;
    while (*s) {
        char *e = s + strcspn(s, "\n"), *t, *v;
        char *nx = *e ? e + 1 : e;
        if (e > s && e[-1] == '\r') e[-1] = 0;
        *e = 0;
        t = strchr(s, '\t');
        if (s[0] != '#' && t) {
            *t = 0; v = t + 1;
            char *en = 0;
            { char *t2 = strchr(v, '\t'); if (t2) { *t2 = 0; en = t2 + 1; { char *t3 = strchr(en, '\t'); if (t3) *t3 = 0; } } }
            if (*v) {
                int wn = MultiByteToWideChar(CP_UTF8, 0, v, -1, 0, 0);
                WCHAR *w = (WCHAR *)malloc(wn * 2);
                MultiByteToWideChar(CP_UTF8, 0, v, -1, w, wn);
                put(s, w, en ? enhash_a(en) : 0);
            }
        }
        s = nx;
    }
    free(b);
    glog("text.tsv: %d entries", g_count);
}

/* ---- Engine / SharedBase の公開関数 ---- */
typedef char(__fastcall *Read_t)(void *self, void *edx, void *file, int b);
typedef char(__fastcall *ReadBin_t)(void *self, void *edx, void *file);
typedef void *(__fastcall *GetCurLang_t)(void *self, void *edx);
typedef void *(__fastcall *GetLocTable_t)(void *self, void *edx, void *lang);
typedef const char *(__fastcall *StrGetText_t)(void *self, void *edx);
typedef const WCHAR *(__fastcall *UStrGetText_t)(void *self, void *edx);
typedef void(__fastcall *UStrSetText_t)(void *self, void *edx, const WCHAR *s);

static Read_t o_Read; static ReadBin_t o_ReadBin;
static GetCurLang_t p_GetCurLang; static GetLocTable_t p_GetLocTable;
static StrGetText_t p_StrGetText; static UStrGetText_t p_UStrGetText; static UStrSetText_t p_UStrSetText;

#ifdef G3JP_TEST
static void dump_utf8(FILE *f, const WCHAR *w)
{
    char buf[8192]; WCHAR t[4096]; int i, o = 0;
    for (i = 0; w[i] && o < 4090; i++) {
        if (w[i] == L'\n') { t[o++] = L'<'; t[o++] = L'N'; t[o++] = L'L'; t[o++] = L'>'; }
        else if (w[i] == L'\r') { t[o++] = L'<'; t[o++] = L'C'; t[o++] = L'R'; t[o++] = L'>'; }
        else if (w[i] == L'\t') { t[o++] = L'<'; t[o++] = L'T'; t[o++] = L'B'; t[o++] = L'>'; }
        else t[o++] = w[i];
    }
    t[o] = 0;
    WideCharToMultiByte(CP_UTF8, 0, t, -1, buf, sizeof buf, 0, 0);
    fputs(buf, f);
}
#endif

static void apply(void *admin, const char *why)
{
    void *lang, *tbl; void **bk; uint32_t nb, i; int rep = 0, all = 0;
    const char *ln;
#ifdef G3JP_TEST
    FILE *df = 0; char dp[MAX_PATH];
    sprintf(dp, "%sen_dump.tsv", g_dir);
    if (GetEnvironmentVariableA("G3JP_DUMP", 0, 0)) df = fopen(dp, "wb");
#endif
    lang = p_GetCurLang(admin, 0);
    ln = lang ? p_StrGetText(lang, 0) : "";
    tbl = p_GetLocTable(admin, 0, lang);
    if (!tbl) { glog("apply(%s): no table for %s", why, ln); return; }
    bk = *(void ***)tbl; nb = *(uint32_t *)((char *)tbl + 4);
    for (i = 0; i < nb; i++) {
        char *nd;
        for (nd = (char *)bk[i]; nd; nd = *(char **)(nd + 0xC)) {
            const char *id = p_StrGetText(nd, 0);
            const WCHAR *v;
            all++;
#ifdef G3JP_TEST
            if (df) {
                const WCHAR *t = p_UStrGetText(nd + 4, 0), *sd = p_UStrGetText(nd + 8, 0);
                fputs(id, df); fputc('\t', df); dump_utf8(df, t ? t : L""); fputc('\t', df); dump_utf8(df, sd ? sd : L""); fputc('\n', df);
            }
#endif
            if (!id || !(v = loc_pick(id, p_UStrGetText(nd + 4, 0)))) continue;
#ifdef G3JP_TEST
            if (!strcmp(id, "FO_Hanson_Deer") || !strcmp(id, "HUD_SessionKey_ToggleHUD")) {
                char b8[256]; WideCharToMultiByte(CP_UTF8, 0, v, -1, b8, sizeof b8, 0, 0); glog("pick %s -> %s", id, b8);
            }
#endif
            p_UStrSetText(nd + 4, 0, v);
            rep++;
        }
    }
#ifdef G3JP_TEST
    if (df) fclose(df);
#endif
    glog("apply(%s): lang=%s buckets=%u strings=%d replaced=%d", why, ln, nb, all, rep);
}

static char __fastcall h_Read(void *self, void *edx, void *file, int b)
{
    char r = o_Read(self, edx, file, b);
    glog("eCLocAdmin::Read(%s, %d) -> %d", file ? p_StrGetText(file, 0) : "", b & 0xff, r);
    if (r) apply(self, "Read");
    return r;
}
static char __fastcall h_ReadBin(void *self, void *edx, void *file)
{
    char r = o_ReadBin(self, edx, file);
    glog("eCLocAdmin::ReadBinary(%s) -> %d", file ? p_StrGetText(file, 0) : "", r);
    if (r) apply(self, "ReadBinary");
    return r;
}

int loc_init(void)
{
    HMODULE en = GetModuleHandleA("Engine.dll"), sb = GetModuleHandleA("SharedBase.dll");
    void *rd = GetProcAddress(en, "?Read@eCLocAdmin@@QAE_NABVbCString@@_N@Z");
    void *rb = GetProcAddress(en, "?ReadBinary@eCLocAdmin@@QAE_NABVbCString@@@Z");
    p_GetCurLang = (GetCurLang_t)GetProcAddress(en, "?GetCurrentLanguage@eCLocAdmin@@QBEABVbCString@@XZ");
    p_GetLocTable = (GetLocTable_t)GetProcAddress(en, "?GetLocTable@eCLocAdmin@@QAEABVeCLocTable@@ABVbCString@@@Z");
    p_StrGetText = (StrGetText_t)GetProcAddress(sb, "?GetText@bCString@@QBEPBDXZ");
    p_UStrGetText = (UStrGetText_t)GetProcAddress(sb, "?GetText@bCUnicodeString@@QBEPB_WXZ");
    p_UStrSetText = (UStrSetText_t)GetProcAddress(sb, "?SetText@bCUnicodeString@@QAEXPB_W@Z");
    glog("loc exports: Read %p ReadBinary %p CurLang %p LocTable %p GetText %p UGetText %p USetText %p",
         rd, rb, p_GetCurLang, p_GetLocTable, p_StrGetText, p_UStrGetText, p_UStrSetText);
    if (!rd || !rb || !p_GetCurLang || !p_GetLocTable || !p_StrGetText || !p_UStrGetText || !p_UStrSetText) return 0;
    g_tab = (Ent **)calloc(g_nb, sizeof(Ent *));
    load_tsv();
    if (MH_CreateHook(rd, h_Read, (void **)&o_Read) != MH_OK || MH_EnableHook(rd) != MH_OK) return 0;
    if (MH_CreateHook(rb, h_ReadBin, (void **)&o_ReadBin) == MH_OK) MH_EnableHook(rb);
    return 1;
}
