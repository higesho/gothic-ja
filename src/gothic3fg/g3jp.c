/* Gothic 3: Forsaken Gods（Steam）日本語化 DLL（winmm.dll の代理）
 *  - 文字列表（eCLocAdmin）を読み込んだ直後に、英語の表の中身を Gothic3FG_JP\text.tsv の訳に差し替える
 *  - D3DXCreateFontW を差し替え、同梱の日本語フォントで描かせる
 *  ゲームのファイルは書き換えない。DLL を消せば英語に戻る。
 *  位置は固定値を持たない：Engine.dll / SharedBase.dll の公開関数を名前で引き、IAT は名前で探す。
 */
#include <windows.h>
#include <d3d9.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "g3jp.h"
#include "minhook/include/MinHook.h"

void proxy_init(void);

char g_dir[MAX_PATH];
char g_gamedir[MAX_PATH];
WCHAR g_face[64] = L"BIZ UDMincho";

#ifdef G3JP_TEST
static FILE *g_log;
static CRITICAL_SECTION g_logcs;
void glog(const char *fmt, ...)
{
    va_list ap;
    EnterCriticalSection(&g_logcs);
    if (!g_log) {
        char p[MAX_PATH]; sprintf(p, "%sg3jp.log", g_dir);
        g_log = fopen(p, "w");
    }
    if (g_log) {
        va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap);
        fputc('\n', g_log); fflush(g_log);
    }
    LeaveCriticalSection(&g_logcs);
}
#endif

void g3_wr(void *a, const void *p, int n)
{
    DWORD old;
    VirtualProtect(a, n, PAGE_EXECUTE_READWRITE, &old);
    memcpy(a, p, n);
    VirtualProtect(a, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), a, n);
}

uint8_t *read_all(const char *path, int *n)
{
    FILE *f = fopen(path, "rb"); long sz; uint8_t *b;
    if (!f) return 0;
    fseek(f, 0, SEEK_END); sz = ftell(f); fseek(f, 0, SEEK_SET);
    b = (uint8_t *)malloc(sz + 2); fread(b, 1, sz, f); b[sz] = 0; b[sz + 1] = 0; fclose(f);
    if (n) *n = sz;
    return b;
}

/* モジュールの IAT を名前で探して書き換える */
int iat_hook(HMODULE mod, const char *dll, const char *fn, void *nf, void **old)
{
    uint8_t *b = (uint8_t *)mod;
    IMAGE_NT_HEADERS *nt;
    IMAGE_DATA_DIRECTORY dd;
    IMAGE_IMPORT_DESCRIPTOR *d;
    if (!mod) return 0;
    nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    d = (IMAGE_IMPORT_DESCRIPTOR *)(b + dd.VirtualAddress);
    for (; d->Name; d++) {
        IMAGE_THUNK_DATA *ot, *t;
        {   /* 末尾が * なら前方一致（d3dx9_* は 1.6 が _29、1.75 が _40） */
            size_t n = strlen(dll);
            if (n && dll[n - 1] == '*' ? _strnicmp((char *)(b + d->Name), dll, n - 1)
                                       : _stricmp((char *)(b + d->Name), dll)) continue;
        }
        ot = (IMAGE_THUNK_DATA *)(b + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        t = (IMAGE_THUNK_DATA *)(b + d->FirstThunk);
        for (; ot->u1.AddressOfData; ot++, t++) {
            IMAGE_IMPORT_BY_NAME *ibn;
            if (IMAGE_SNAP_BY_ORDINAL(ot->u1.Ordinal)) continue;
            ibn = (IMAGE_IMPORT_BY_NAME *)(b + ot->u1.AddressOfData);
            if (strcmp((char *)ibn->Name, fn)) continue;
            if (old) *old = (void *)t->u1.Function;
            { uint32_t v = (uint32_t)nf; g3_wr(&t->u1.Function, &v, 4); }
            return 1;
        }
    }
    glog("iat_hook: %s!%s not found", dll, fn);
    return 0;
}

/* ---- フォント ---- */
typedef HRESULT(WINAPI *D3DXCreateFontW_t)(void *dev, INT h, UINT w, UINT wt, UINT mip, BOOL it, DWORD cs,
                                           DWORD op, DWORD q, DWORD pf, LPCWSTR face, void **out);
static D3DXCreateFontW_t o_CreateFontW;
D3DXCreateFontW_t g_realCreateFontW;   /* 字幕用（movsub.c） */
static HRESULT WINAPI h_CreateFontW(void *dev, INT h, UINT w, UINT wt, UINT mip, BOOL it, DWORD cs,
                                    DWORD op, DWORD q, DWORD pf, LPCWSTR face, void **out)
{
    HRESULT r;
    glog("D3DXCreateFontW h=%d w=%u wt=%u it=%d cs=%u q=%u face=%S -> %p", h, w, wt, it, cs, q, face ? face : L"", out);
#ifdef G3JP_TEST
    if (GetEnvironmentVariableA("G3JP_NOFONT", 0, 0)) return o_CreateFontW(dev, h, w, wt, mip, it, cs, op, q, pf, face, out);
#endif
    r = o_CreateFontW(dev, h, w, wt, mip, FALSE, SHIFTJIS_CHARSET, op, q, pf, g_face, out);   /* 斜体なし：明朝の擬似斜体は末尾に描き残しが出る */
    if (FAILED(r)) r = o_CreateFontW(dev, h, w, wt, mip, it, cs, op, q, pf, face, out);
    if (SUCCEEDED(r) && out) wrap_on_font(*out);
    return r;
}

void font_init(void)
{
    char p[MAX_PATH]; WCHAR wp[MAX_PATH]; int n;
    uint8_t *t;
    sprintf(p, "%sfont.txt", g_dir);
    t = read_all(p, &n);
    if (t) {
        char *s = (char *)t, *e;
        if ((uint8_t)s[0] == 0xEF) s += 3;
        e = s + strcspn(s, "\r\n"); *e = 0;
        if (*s) MultiByteToWideChar(CP_UTF8, 0, s, -1, g_face, 64);
        free(t);
    }
    sprintf(p, "%sfont.ttf", g_dir);
    MultiByteToWideChar(CP_ACP, 0, p, -1, wp, MAX_PATH);
    n = AddFontResourceExW(wp, FR_PRIVATE, 0);
    glog("font %s -> %d, face %S", p, n, g_face);
    iat_hook(GetModuleHandleA("Engine.dll"), "d3dx9_*", "D3DXCreateFontW", h_CreateFontW, (void **)&o_CreateFontW);
    g_realCreateFontW = o_CreateFontW;
}

/* ---- D3D9（字幕と撮影のため Present を見る） ---- */
typedef void *(WINAPI *Direct3DCreate9_t)(UINT);
static Direct3DCreate9_t o_Direct3DCreate9;
typedef HRESULT(WINAPI *CreateDevice_t)(void *self, UINT, int, HWND, DWORD, void *pp, void **dev);
static CreateDevice_t o_CreateDevice;
typedef HRESULT(WINAPI *Present_t)(IDirect3DDevice9 *, const RECT *, const RECT *, HWND, const RGNDATA *);
static Present_t o_Present;

static HRESULT WINAPI h_Present(IDirect3DDevice9 *d, const RECT *a, const RECT *b, HWND w, const RGNDATA *r)
{
    movsub_present(d);
#ifdef G3JP_TEST
    test_present(d);
#endif
    return o_Present(d, a, b, w, r);
}

static HRESULT WINAPI h_CreateDevice(void *self, UINT ad, int type, HWND w, DWORD fl, void *pp, void **dev)
{
    HRESULT r = o_CreateDevice(self, ad, type, w, fl, pp, dev);
    glog("CreateDevice r=%08x dev=%p", r, dev ? *dev : 0);
    if (r >= 0 && dev && *dev) {
        static int done;
        if (!done) {
            void **vt = *(void ***)*dev;
            done = 1;
            if (MH_CreateHook(vt[17], h_Present, (void **)&o_Present) == MH_OK) MH_EnableHook(vt[17]);
        }
        movsub_on_device(*dev);
    }
    return r;
}

static void *WINAPI h_Direct3DCreate9(UINT v)
{
    void *d = o_Direct3DCreate9(v);
    static int done;
    if (d && !done) {
        void **vt = *(void ***)d;
        done = 1;
        if (MH_CreateHook(vt[16], h_CreateDevice, (void **)&o_CreateDevice) == MH_OK) MH_EnableHook(vt[16]);
    }
    return d;
}

static void init(void)
{
    char *p;
    HMODULE exe = GetModuleHandleA(0);
    GetModuleFileNameA(exe, g_gamedir, MAX_PATH);
    p = strrchr(g_gamedir, '\\'); if (p) p[1] = 0;
    sprintf(g_dir, "%sGothic3FG_JP\\", g_gamedir);
#ifdef G3JP_TEST
    InitializeCriticalSection(&g_logcs);
    glog("g3jp test start");
#endif
    if (!GetModuleHandleA("Engine.dll") || !GetModuleHandleA("SharedBase.dll")) { glog("not Gothic 3"); return; }
    MH_Initialize();
    if (!loc_init()) { glog("loc_init failed, patch disabled"); return; }
    font_init();
    movsub_init();
    iat_hook(GetModuleHandleA("Engine.dll"), "d3d9.dll", "Direct3DCreate9", h_Direct3DCreate9, (void **)&o_Direct3DCreate9);
#ifdef G3JP_TEST
    test_init();
#endif
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID x)
{
    if (r == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        proxy_init();
        init();
    }
    return TRUE;
}
