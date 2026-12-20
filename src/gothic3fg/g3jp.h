/* Gothic 3（Community Patch）日本語化 DLL 共通ヘッダ */
#pragma once
#include <windows.h>
#include <stdint.h>

extern char g_dir[MAX_PATH];      /* ...\Gothic 3\Gothic3_JP\ */
extern char g_gamedir[MAX_PATH];  /* ...\Gothic 3\ */
extern WCHAR g_face[64];          /* 日本語フォントの名前 */

void g3_wr(void *a, const void *p, int n);
uint8_t *read_all(const char *path, int *n);
int iat_hook(HMODULE mod, const char *dll, const char *fn, void *nf, void **old);

int loc_init(void);               /* 訳の読み込みと eCLocAdmin のフック。失敗なら 0 */
const WCHAR *loc_get(const char *id);
void font_init(void);
void wrap_on_font(void *font);
void movsub_init(void);
void movsub_on_device(void *dev);
void movsub_present(void *dev);
void movsub_skip(void);

#ifdef G3JP_TEST
void glog(const char *fmt, ...);
void test_init(void);
void test_present(void *dev);
#else
#define glog(...) ((void)0)
#endif
