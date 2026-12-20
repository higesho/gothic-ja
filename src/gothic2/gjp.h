#pragma once
#include <windows.h>
#include <stdint.h>

/* アドレスは固定値を持たず、起動時に Gothic2.exe の .text をパターン検索して求める（sigs.h、gjp_resolve()） */
#include "sigs.h"
extern uint32_t g_addr[S_COUNT];
#define A_PRINTCHARS   g_addr[S_PRINTCHARS]   /* zCView::PrintChars(int x,int y,const zSTRING&) thiscall ret 0xc */
#define A_GETFONTX     g_addr[S_GETFONTX]     /* zCFont::GetFontX(const zSTRING&) thiscall ret 4 */
#define A_TEXLOAD      g_addr[S_TEXLOAD]      /* zCTexture* __cdecl zCTexture::Load(zSTRING&, int) */
#define A_STR_TIDY     g_addr[S_STR_TIDY]     /* std::string::_Tidy(bool) thiscall */
#define A_STR_ASSIGN   g_addr[S_STR_ASSIGN]   /* std::string::assign(const char*, size_t) thiscall */
#define A_PRINTLINE    g_addr[S_PRINTLINE]    /* 1 行描画（会話の選択肢など） */
#define A_ZSTRING_VT   g_addr[S_ZSTRING_VT]   /* zSTRING の vtable */
#define A_CONEVAL      g_addr[S_CONEVAL]      /* テスト用: コンソール命令の評価 */
#define A_ZCTOR        g_addr[S_ZCTOR]        /* テスト用: std::string(const char*, allocator) */
#define A_GKEY         g_addr[S_GKEY]         /* テスト用: キー入力 */
#define A_OGAME        g_addr[S_OGAME]        /* oCGame** ogame（無くてもよい） */

/* IAT の位置はインポート表の名前から求める（VDFS は序数で import しているので、vdfs32g.dll の輸出名に引き直す）
   X(名前, DLL, 関数, 必須) */
#define GJP_IATS(X) \
    X(FOPEN, "VDFS32G.dll", "vdf_fopen", 1) X(FCLOSE, "VDFS32G.dll", "vdf_fclose", 1) X(FREAD, "VDFS32G.dll", "vdf_fread", 1) \
    X(FSEEK, "VDFS32G.dll", "vdf_fseek", 1) X(FTELL, "VDFS32G.dll", "vdf_ftell", 1) X(FFILESIZE, "VDFS32G.dll", "vdf_ffilesize", 1) \
    X(FEXISTS, "VDFS32G.dll", "vdf_fexists", 1) X(SEARCHFILE, "VDFS32G.dll", "vdf_searchfile", 1) \
    X(BINKOPEN, "binkw32.dll", "_BinkOpen@8", 1) X(BINKCOPYTOBUF, "binkw32.dll", "_BinkCopyToBuffer@28", 1) \
    X(BINKCLOSE, "binkw32.dll", "_BinkClose@4", 1) X(BINKSETSOUNDSYS, "binkw32.dll", "_BinkSetSoundSystem@8", 1) \
    X(DDCREATEEX, "DDRAW.dll", "DirectDrawCreateEx", 0) X(DICREATEEX, "DINPUT.dll", "DirectInputCreateEx", 0) \
    X(CREATEWINDOWEXA, "USER32.dll", "CreateWindowExA", 0) X(SETWINDOWTEXTA, "USER32.dll", "SetWindowTextA", 0) \
    X(GETACTIVEWINDOW, "USER32.dll", "GetActiveWindow", 0) X(GETFOCUS, "USER32.dll", "GetFocus", 0) \
    X(SETFOREGROUNDWINDOW, "USER32.dll", "SetForegroundWindow", 0)
#define GJP_IAT_ENUM(n, d, f, r) I_##n,
enum { GJP_IATS(GJP_IAT_ENUM) I_COUNT };
extern uint32_t g_iat[I_COUNT];
#define IAT(n) g_iat[I_##n]

/* exe のデータ（.rdata/.data）から、終端の 0 まで含めてちょうど 1 か所だけある文字列を探す。なければ 0 */
uint32_t gjp_find_data(const char *s, int n);

/* zCFont */
#define FONT_NAME(f)   ((ZStr *)(f))
#define FONT_H(f)      (*(int *)((char *)(f) + 0x14))
#define FONT_TEX(f)    (*(void **)((char *)(f) + 0x18))
#define FONT_W(f)      ((uint8_t *)((char *)(f) + 0x1c))
#define FONT_UV0(f)    ((float *)((char *)(f) + 0x11c))
#define FONT_UV1(f)    ((float *)((char *)(f) + 0x91c))

typedef struct ZStr { void *vt; uint32_t al; char *ptr; uint32_t len; uint32_t res; } ZStr;

typedef struct MapEnt { struct MapEnt *next; uint32_t h; int kn; const char *v; char k[1]; } MapEnt;
typedef struct Map { MapEnt **b; int nb; int count; } Map;
void map_init(Map *m);
void map_put(Map *m, const char *k, int kn, const char *v);
const char *map_get(Map *m, const char *k, int kn);

extern Map g_script, g_ou, g_ouen, g_skip, g_exe;
const char *ou_lookup(const char *blk, const char *orig, int on);
extern uint16_t g_gidx[65536];
extern uint16_t g_glyph[8192];
extern int g_nglyph;
void add_chars(const char *s);

#ifdef GJP_TEST
void glog(const char *fmt, ...);
#else
#define glog(...) ((void)0)   /* 本番ビルドではログを引数ごと消す */
#endif
uint8_t *read_all(const char *path, int *n);
char *utf8_to_euc(const char *s, int n);
char *utf8_to_1252(const char *s, int n);
WCHAR euc_to_wc(uint8_t e1, uint8_t e2);
void *gjp_hook(uint32_t a, int n, const char *expect, void *fn);
void gjp_wr32(uint32_t a, uint32_t v);
void gjp_wr(uint32_t a, const void *p, int n);
const char *gjp_dir(void);   /* ...\system\GothicJP\ */

/* vdf.c */
void vdf_install(void);
/* font.c */
void font_basechars(void);
void font_install(void);
HFONT font_gdi(int px);   /* 字幕用：同梱フォントの GDI フォント */
int font_page_file(const char *base, uint8_t **data, int *n);   /* GJPffpp-C.TEX を作る */
/* glyph.c */
typedef struct GlyphBmp { int w, h; uint8_t *a; } GlyphBmp;
/* movie.c */
void movie_load(void);
void movie_install(void);
/* test.c */
void test_install(void);
void test_drawn(const char *s, int x, int y);
