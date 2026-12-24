#pragma once
#include <windows.h>
#include <stdint.h>
int iat_hook(const char *dll, const char *fn, void *nf, void **old);
extern char g_dir[MAX_PATH];      /* ArcaniA_JP\ のフルパス（末尾に \ ） */
void pak_init(void);
void patch_init(void);
int text_load(void);              /* text.tsv を読む。戻り値は行数 */
uint8_t *text_rebuild(const uint8_t *d, uint32_t n, uint32_t *out);
#ifdef ARCJP_TEST
void test_init(void);
void glog(const char *f, ...);
#else
#define glog(...) ((void)0)
#endif
