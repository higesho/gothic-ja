#pragma once
#include <windows.h>
#include <stdint.h>

/* GothicMod.exe 1.08k_mod（Steam）のアドレス */
#define A_PRINTCHARS   0x006fff80   /* zCView::PrintChars(int x,int y,const zSTRING&) thiscall ret 0xc */
#define A_GETFONTX     0x006e0210   /* zCFont::GetFontX(const zSTRING&) thiscall ret 4 */
#define A_TEXLOAD      0x005c8af0   /* zCTexture* __cdecl zCTexture::Load(zSTRING&, int) */
#define A_STR_TIDY     0x004032d0   /* std::string::_Tidy(bool) thiscall */
#define A_STR_ASSIGN   0x00403010   /* std::string::assign(const char*, size_t) thiscall */
#define A_ZSTRING_VT   0x007d06e8   /* zSTRING の vtable */
#define A_ZRENDERER    0x008c5ed0   /* zCRenderer* zrenderer */

/* VDFS の IAT（GothicMod.exe が序数で import） */
#define IAT_FREAD      0x007d0498
#define IAT_FINDNEXT   0x007d049c
#define IAT_FINDOPEN   0x007d04a0
#define IAT_FCLOSE     0x007d04a4
#define IAT_FINDCLOSE  0x007d04a8
#define IAT_SEARCHFILE 0x007d04ac
#define IAT_GETDIR     0x007d04b0
#define IAT_FTELL      0x007d04b4
#define IAT_FSEEK      0x007d04b8
#define IAT_FFILESIZE  0x007d04bc
#define IAT_FOPEN      0x007d04cc
#define IAT_FEXISTS    0x007d04d0

/* binkw32 の IAT */
#define IAT_BINKOPEN        0x007d0568
#define IAT_BINKCOPYTOBUF   0x007d055c
#define IAT_BINKCLOSE       0x007d0564
#define IAT_BINKDOFRAME     0x007d0550
#define IAT_BINKGOTO        0x007d0570
/* テスト用 */
#define IAT_DDCREATEEX      0x007d0044
#define IAT_DICREATEEX      0x007d004c
#define IAT_CREATEWINDOWEXA 0x007d03b8
#define IAT_SETWINDOWTEXTA  0x007d0444
#define IAT_GETACTIVEWINDOW 0x007d0398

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

extern Map g_script, g_ou, g_skip, g_exe;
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
