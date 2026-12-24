/* ArcaniA 日本語化: 初期化。ゲームのファイルは書き換えない。固定アドレスは使わず、輸入表を名前で探して差し込む */
#include "arcjp.h"
#include <string.h>
void proxy_init(void);
char g_dir[MAX_PATH];
int iat_hook(const char *dll, const char *fn, void *nf, void **old)
{
    uint8_t *b = (uint8_t *)GetModuleHandleA(0); IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT]; IMAGE_IMPORT_DESCRIPTOR *d; if (!dd.VirtualAddress) return 0;
    for (d = (IMAGE_IMPORT_DESCRIPTOR *)(b + dd.VirtualAddress); d->Name; d++) {
        IMAGE_THUNK_DATA *ot, *t; if (_strnicmp((char *)(b + d->Name), dll, strlen(dll)) || !d->OriginalFirstThunk) continue;
        ot = (IMAGE_THUNK_DATA *)(b + d->OriginalFirstThunk); t = (IMAGE_THUNK_DATA *)(b + d->FirstThunk);
        for (; ot->u1.AddressOfData; ot++, t++) {
            DWORD o; if (IMAGE_SNAP_BY_ORDINAL(ot->u1.Ordinal) || strcmp((char *)((IMAGE_IMPORT_BY_NAME *)(b + ot->u1.AddressOfData))->Name, fn)) continue;
            if (old) *old = (void *)t->u1.Function; VirtualProtect(&t->u1.Function, 4, PAGE_READWRITE, &o); t->u1.Function = (uint32_t)nf; VirtualProtect(&t->u1.Function, 4, o, &o); return 1;
        }
    }
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r)
{
    if (why == DLL_PROCESS_ATTACH) {
        char *p; DisableThreadLibraryCalls(h); proxy_init(); GetModuleFileNameA(h, g_dir, MAX_PATH - 32); p = strrchr(g_dir, '\\'); if (p) strcpy(p + 1, "ArcaniA_JP\\");
#ifdef ARCJP_TEST
        test_init(); if (GetEnvironmentVariableA("ARCJP_EN", 0, 0)) return TRUE;
#endif
        if (GetFileAttributesA(g_dir) != INVALID_FILE_ATTRIBUTES) { pak_init(); patch_init(); }
    }
    return TRUE;
}
