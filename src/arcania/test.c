/* 試験版だけの機能（ARCJP_TEST）: 固有の窓名、書類フォルダの付け替え、撮影、入力、無音 */
#ifdef ARCJP_TEST
#define DIRECTINPUT_VERSION 0x0800
#include "arcjp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <intrin.h>
#include <d3d9.h>
#include <dinput.h>
#include <mmsystem.h>
#include "minhook/include/MinHook.h"
static HWND g_w; static char g_base[MAX_PATH], g_name[MAX_PATH], g_docs[MAX_PATH]; static volatile LONG g_shot, g_frames; static volatile int g_x = 5, g_y = 5, g_b[256], g_k[256], g_mb[3]; static CRITICAL_SECTION g_cs, g_qs;
typedef struct { DWORD o, d; } Ev; 
static void path(char *o, const char *n) { sprintf(o, "%s%s", g_base, n); }
void glog(const char *f, ...) { char p[MAX_PATH], b[4000]; FILE *h; va_list v; va_start(v, f); _vsnprintf(b, sizeof b, f, v); va_end(v); b[3999] = 0; path(p, "jp.log"); EnterCriticalSection(&g_cs); if ((h = fopen(p, "ab"))) { fprintf(h, "%s\n", b); fclose(h); } LeaveCriticalSection(&g_cs); }
static void hk(const char *m, const char *f, void *n, void **o) { HMODULE h = GetModuleHandleA(m); void *p; if (!h) h = LoadLibraryA(m); p = h ? (void *)GetProcAddress(h, f) : 0; if (!p || MH_CreateHook(p, n, o) || MH_EnableHook(p)) glog("hook ng %s %s", m, f); }
static HWND(WINAPI *o_cw)(DWORD, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
static HWND WINAPI h_cw(DWORD e, LPCWSTR c, LPCWSTR n, DWORD s, int x, int y, int w, int h, HWND p, HMENU m, HINSTANCE i, LPVOID l)
{ wchar_t t[64]; HWND r; if (p || w < 400) return o_cw(e, c, n, s, x, y, w, h, p, m, i, l); swprintf(t, 64, L"ARCJP-TEST %lu", GetCurrentProcessId()); r = o_cw((e & ~(WS_EX_TOPMOST | WS_EX_APPWINDOW)) | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, c, t, s & ~WS_VISIBLE, -9000, 0, w, h, p, m, i, l); g_w = r; glog("windowW %p %dx%d", r, w, h); return r; }
static HWND(WINAPI *o_ca)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
static HWND WINAPI h_ca(DWORD e, LPCSTR c, LPCSTR n, DWORD s, int x, int y, int w, int h, HWND p, HMENU m, HINSTANCE i, LPVOID l)
{ char t[64]; HWND r; if (p || w < 400) return o_ca(e, c, n, s, x, y, w, h, p, m, i, l); sprintf(t, "ARCJP-TEST %lu", GetCurrentProcessId()); r = o_ca((e & ~(WS_EX_TOPMOST | WS_EX_APPWINDOW)) | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, c, t, s & ~WS_VISIBLE, -9000, 0, w, h, p, m, i, l); g_w = r; glog("windowA %p %dx%d", r, w, h); return r; }
static BOOL WINAPI h_gcp(LPPOINT p) { p->x = g_x; p->y = g_y; if (g_w) ClientToScreen(g_w, p); return TRUE; }
static BOOL WINAPI h_scp(int x, int y) { return TRUE; } static BOOL WINAPI h_clip(const RECT *r) { return TRUE; }
static SHORT WINAPI h_gak(int v) { return g_b[v & 255] ? (SHORT)0x8001 : 0; }
static HWND WINAPI h_gfw(void) { return g_w; } static BOOL WINAPI h_sfw(HWND w) { return TRUE; } static HWND WINAPI h_sf(HWND w) { return w; }
static int WINAPI h_mba(HWND w, LPCSTR t, LPCSTR c, UINT f) { glog("MessageBox %s | %s", c, t); return IDOK; }
static HRESULT(WINAPI *o_sh)(HWND, int, HANDLE, DWORD, LPSTR);
static HRESULT WINAPI h_sh(HWND w, int c, HANDLE t, DWORD f, LPSTR o) { HRESULT r = o_sh(w, c, t, f, o); glog("folder %d %s", c, o); if (*g_docs && (c & 0xff) != 0x24) strcpy(o, g_docs); return r; }
static BOOL(WINAPI *o_swp)(HWND, HWND, int, int, int, int, UINT); static BOOL WINAPI h_swp(HWND w, HWND a, int x, int y, int cx, int cy, UINT f) { return o_swp(w, HWND_BOTTOM, w == g_w ? -9000 : x, w == g_w ? 0 : y, cx, cy, (f | SWP_NOACTIVATE) & ~SWP_NOZORDER); }
static BOOL(WINAPI *o_sw)(HWND, int); static BOOL WINAPI h_sw(HWND w, int c) { return o_sw(w, c ? SW_SHOWNOACTIVATE : 0); }
static LONG WINAPI h_cdx(LPCSTR n, void *a, HWND w, DWORD f, void *l) { glog("ChangeDisplaySettingsEx blocked"); return 0; }
static LONG(WINAPI *o_cds)(void *, DWORD); static LONG WINAPI h_cds(void *a, DWORD f) { glog("ChangeDisplaySettings blocked"); return 0; }
static LSTATUS(APIENTRY *o_rs2)(HKEY, LPCSTR, DWORD, DWORD, const BYTE *, DWORD); static LSTATUS APIENTRY h_rsv(HKEY k, LPCSTR n, DWORD r, DWORD t, const BYTE *d, DWORD l) { glog("RegSet %s blocked", n ? n : ""); return 0; }
static void do_shot(IDirect3DDevice9 *d)
{
    IDirect3DSurface9 *b, *s; D3DSURFACE_DESC q; D3DLOCKED_RECT l; if (FAILED(IDirect3DDevice9_GetBackBuffer(d, 0, 0, 0, &b))) return; IDirect3DSurface9_GetDesc(b, &q);
    if (SUCCEEDED(IDirect3DDevice9_CreateOffscreenPlainSurface(d, q.Width, q.Height, q.Format, D3DPOOL_SYSTEMMEM, &s, 0))) {
        HRESULT r = IDirect3DDevice9_GetRenderTargetData(d, b, s);
        if (FAILED(r)) { IDirect3DSurface9 *t; if (SUCCEEDED(IDirect3DDevice9_CreateRenderTarget(d, q.Width, q.Height, q.Format, 0, 0, 0, &t, 0))) { IDirect3DDevice9_StretchRect(d, b, 0, t, 0, 0); r = IDirect3DDevice9_GetRenderTargetData(d, t, s); IDirect3DSurface9_Release(t); } }
        if (SUCCEEDED(r) && SUCCEEDED(IDirect3DSurface9_LockRect(s, &l, 0, D3DLOCK_READONLY))) {
            FILE *f = fopen(g_name, "wb"); BITMAPFILEHEADER h = { 0 }; BITMAPINFOHEADER i = { 0 }; UINT y; h.bfType = 0x4d42; h.bfOffBits = 54; h.bfSize = 54 + q.Width * q.Height * 4; i.biSize = 40; i.biWidth = q.Width; i.biHeight = -(int)q.Height; i.biPlanes = 1; i.biBitCount = 32;
            if (f) { fwrite(&h, 14, 1, f); fwrite(&i, 40, 1, f); for (y = 0; y < q.Height; y++) fwrite((char *)l.pBits + y * l.Pitch, 4, q.Width, f); fclose(f); } IDirect3DSurface9_UnlockRect(s);
        } else glog("shot failed %08x", r);
        IDirect3DSurface9_Release(s);
    }
    IDirect3DSurface9_Release(b);
}
static HRESULT(WINAPI *o_pr)(IDirect3DDevice9 *, const RECT *, const RECT *, HWND, const RGNDATA *);
static HRESULT WINAPI h_pr(IDirect3DDevice9 *d, const RECT *a, const RECT *b, HWND w, const RGNDATA *r) { InterlockedIncrement(&g_frames); if (g_shot) { do_shot(d); g_shot = 0; } return o_pr(d, a, b, w, r); }
static HRESULT(WINAPI *o_rs)(IDirect3DDevice9 *, D3DPRESENT_PARAMETERS *);
static void pp(D3DPRESENT_PARAMETERS *p) { p->Windowed = TRUE; p->FullScreen_RefreshRateInHz = 0; }
static HRESULT WINAPI h_rs(IDirect3DDevice9 *d, D3DPRESENT_PARAMETERS *p) { HRESULT r; pp(p); r = o_rs(d, p); glog("Reset %ux%u %08x", p->BackBufferWidth, p->BackBufferHeight, r); return r; }
static HRESULT(WINAPI *o_cd)(IDirect3D9 *, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS *, IDirect3DDevice9 **);
static HRESULT WINAPI h_cd(IDirect3D9 *t, UINT a, D3DDEVTYPE y, HWND w, DWORD f, D3DPRESENT_PARAMETERS *p, IDirect3DDevice9 **o)
{
    HRESULT r; pp(p); glog("pp fmt %d cnt %d ms %d/%d swap %d dev %p win %d ds %d/%d fl %x iv %x bf %x", p->BackBufferFormat, p->BackBufferCount, p->MultiSampleType, p->MultiSampleQuality, p->SwapEffect, p->hDeviceWindow, p->Windowed, p->EnableAutoDepthStencil, p->AutoDepthStencilFormat, p->Flags, p->PresentationInterval, f); r = o_cd(t, a, y, w, f, p, o); glog("CreateDevice %ux%u %08x", p->BackBufferWidth, p->BackBufferHeight, r);
    if (SUCCEEDED(r) && !o_pr) { void **v = *(void ***)*o; MH_CreateHook(v[17], h_pr, (void **)&o_pr); MH_EnableHook(v[17]); MH_CreateHook(v[16], h_rs, (void **)&o_rs); MH_EnableHook(v[16]); }
    return r;
}
static IDirect3D9 *(WINAPI *o_d9)(UINT);
static IDirect3D9 *WINAPI h_d9(UINT v) { IDirect3D9 *d = o_d9(v); if (d && !o_cd) { void **t = *(void ***)d; MH_CreateHook(t[16], h_cd, (void **)&o_cd); MH_EnableHook(t[16]); } return d; }
/* 無音: XAudio2 の主音量を 0 に固定、waveOut は 0 で埋める */
static HRESULT(__stdcall *o_sv)(void *, float, UINT32); static HRESULT __stdcall h_sv(void *t, float v, UINT32 o) { return o_sv(t, 0.0f, o); }
static HRESULT(__stdcall *o_mv)(void *, void **, UINT32, UINT32, UINT32, UINT32, const void *);
static HRESULT __stdcall h_mv(void *t, void **o, UINT32 a, UINT32 b, UINT32 c, UINT32 d, const void *e) { HRESULT r = o_mv(t, o, a, b, c, d, e); glog("mastering %08x", r); if (SUCCEEDED(r) && !o_sv) { void **v = *(void ***)*o; MH_CreateHook(v[12], h_sv, (void **)&o_sv); MH_EnableHook(v[12]); h_sv(*o, 0, 0); } return r; }
static HRESULT(WINAPI *o_cc)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID *);
static const IID I_XA = { 0x8bcf1f58, 0x9fe7, 0x4583, { 0x8a, 0xc6, 0xe2, 0xad, 0xc4, 0x65, 0xc8, 0xbb } };
static HRESULT WINAPI h_cc(REFCLSID c, LPUNKNOWN u, DWORD x, REFIID i, LPVOID *o) { HRESULT r = o_cc(c, u, x, i, o); if (SUCCEEDED(r) && !memcmp(i, &I_XA, 16) && !o_mv) { void **v = **(void ****)o; MH_CreateHook(v[10], h_mv, (void **)&o_mv); MH_EnableHook(v[10]); } return r; }
static MMRESULT(WINAPI *o_wo)(HWAVEOUT, LPWAVEHDR, UINT); static MMRESULT WINAPI h_wo(HWAVEOUT h, LPWAVEHDR w, UINT n) { memset(w->lpData, 0, w->dwBufferLength); return o_wo(h, w, n); }
/* DirectInput */
typedef struct { IDirectInputDevice8A *d; int ms; LONG x, y, z; Ev q[128]; int n; int log; } Dv; static Dv g_dv[16]; static int g_nd;
static Dv *dv(IDirectInputDevice8A *d) { int i; for (i = 0; i < g_nd; i++) if (g_dv[i].d == d) return &g_dv[i]; return 0; }
static void push(int ms, DWORD o, DWORD d) { int i; EnterCriticalSection(&g_qs); for (i = 0; i < g_nd; i++) if (g_dv[i].ms == ms && g_dv[i].n < 128) { Dv *v = &g_dv[i]; v->q[v->n].o = o; v->q[v->n++].d = d; } LeaveCriticalSection(&g_qs); }
static void rel(LONG x, LONG y, LONG z, int set) { int i; EnterCriticalSection(&g_qs); for (i = 0; i < g_nd; i++) if (g_dv[i].ms) { Dv *v = &g_dv[i]; if (set) { v->x = x; v->y = y; v->z = z; } else { v->x += x; v->y += y; v->z += z; } } LeaveCriticalSection(&g_qs); }
static HRESULT(WINAPI *o_gs)(IDirectInputDevice8A *, DWORD, LPVOID); static HRESULT(WINAPI *o_gd)(IDirectInputDevice8A *, DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD); static HRESULT(WINAPI *o_aq)(IDirectInputDevice8A *);
static HRESULT WINAPI h_aq(IDirectInputDevice8A *d) { o_aq(d); return DI_OK; }
static HRESULT WINAPI h_gs(IDirectInputDevice8A *d, DWORD n, LPVOID p)
{
    int i; Dv *v = dv(d); if (v && v->log < 2) { v->log++; glog("GetDeviceState dev %d ms %d size %u from %p", (int)(v - g_dv), v->ms, n, _ReturnAddress()); }
    if (!v) return o_gs(d, n, p);
    memset(p, 0, n); if (!v->ms) { for (i = 0; i < 256 && i < (int)n; i++) if (g_k[i]) ((uint8_t *)p)[i] = 0x80; return DI_OK; }
    { DIMOUSESTATE *m = p; EnterCriticalSection(&g_qs); m->lX = v->x; m->lY = v->y; m->lZ = v->z; v->x = v->y = v->z = 0; LeaveCriticalSection(&g_qs); for (i = 0; i < 3; i++) if (g_mb[i]) m->rgbButtons[i] = 0x80; } return DI_OK;
}
static HRESULT WINAPI h_gd(IDirectInputDevice8A *d, DWORD z, LPDIDEVICEOBJECTDATA o, LPDWORD in, DWORD f)
{
    Dv *v = dv(d); DWORD cap = *in, i = 0; int k = 0; if (!v) return o_gd(d, z, o, in, f); if (v->log < 2) { v->log++; glog("GetDeviceData dev %d ms %d cap %u from %p", (int)(v - g_dv), v->ms, cap, _ReturnAddress()); }
    { DWORD t = cap; DIDEVICEOBJECTDATA b[64]; if (t > 64) t = 64; o_gd(d, sizeof b[0], b, &t, 0); }
    if (!o) { *in = 0; return DI_OK; }
    #define PUT(a, w) { DIDEVICEOBJECTDATA *e = (DIDEVICEOBJECTDATA *)((char *)o + i * z); memset(e, 0, z); e->dwOfs = a; e->dwData = w; e->dwTimeStamp = GetTickCount(); i++; }
    EnterCriticalSection(&g_qs); if (v->ms && cap >= 3) { if (v->x) PUT(DIMOFS_X, v->x) if (v->y) PUT(DIMOFS_Y, v->y) if (v->z) PUT(DIMOFS_Z, v->z) v->x = v->y = v->z = 0; }
    for (; k < v->n && i < cap; k++) PUT(v->q[k].o, v->q[k].d) memmove(v->q, v->q + k, (v->n - k) * sizeof(Ev)); v->n -= k; LeaveCriticalSection(&g_qs); *in = i; return DI_OK;
}
static HRESULT(WINAPI *o_dc)(IDirectInput8A *, REFGUID, LPDIRECTINPUTDEVICE8A *, LPUNKNOWN); static const GUID G_KB = { 0x6F1D2B61, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0, 0 } }, G_MS = { 0x6F1D2B60, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0, 0 } };
static HRESULT WINAPI h_dc(IDirectInput8A *t, REFGUID g, LPDIRECTINPUTDEVICE8A *o, LPUNKNOWN u)
{
    HRESULT r = o_dc(t, g, o, u); if (SUCCEEDED(r)) { void **v = *(void ***)*o; { int ms = !memcmp(g, &G_MS, 16); if ((ms || !memcmp(g, &G_KB, 16)) && g_nd < 16) { Dv *w = dv(*o); if (!w) w = &g_dv[g_nd++]; memset(w, 0, sizeof *w); w->d = *o; w->ms = ms; } glog("DI device %p ms %d", *o, ms); }
        if (!o_gs) { MH_CreateHook(v[7], h_aq, (void **)&o_aq); MH_EnableHook(v[7]); MH_CreateHook(v[9], h_gs, (void **)&o_gs); MH_EnableHook(v[9]); MH_CreateHook(v[10], h_gd, (void **)&o_gd); MH_EnableHook(v[10]); } } return r;
}
static HRESULT(WINAPI *o_di)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN);
static HRESULT WINAPI h_di(HINSTANCE h, DWORD v, REFIID i, LPVOID *o, LPUNKNOWN u) { HRESULT r = o_di(h, v, i, o, u); if (SUCCEEDED(r) && !o_dc) { void **t = **(void ****)o; MH_CreateHook(t[3], h_dc, (void **)&o_dc); MH_EnableHook(t[3]); } return r; }
static void post(UINT m, WPARAM w) { PostMessageW(g_w, m, w, MAKELPARAM(g_x, g_y)); }
static void mv(int x, int y) { rel(-6000, -6000, 0, 1); Sleep(130); rel(x, y, 0, 1); g_x = x; g_y = y; post(WM_MOUSEMOVE, 0); Sleep(150); }
static void btn(int b, int ms) { g_mb[b] = 1; g_b[b ? 2 : 1] = 1; push(1, DIMOFS_BUTTON0 + b, 0x80); post(b ? WM_RBUTTONDOWN : WM_LBUTTONDOWN, b ? 2 : 1); Sleep(ms); g_mb[b] = 0; g_b[b ? 2 : 1] = 0; push(1, DIMOFS_BUTTON0 + b, 0); post(b ? WM_RBUTTONUP : WM_LBUTTONUP, 0); Sleep(120); }
static void key(int k, int ms) { int v = MapVirtualKeyA(k & 127, MAPVK_VSC_TO_VK); if (k == 0xC8) v = VK_UP; if (k == 0xD0) v = VK_DOWN; if (k == 0xCB) v = VK_LEFT; if (k == 0xCD) v = VK_RIGHT; g_k[k] = 1; g_b[v] = 1; push(0, k, 0x80); PostMessageW(g_w, WM_KEYDOWN, v, 1 | ((k & 127) << 16) | (k > 127 ? 1 << 24 : 0)); Sleep(ms); g_k[k] = 0; g_b[v] = 0; push(0, k, 0); PostMessageW(g_w, WM_KEYUP, v, 0xC0000001 | ((k & 127) << 16)); Sleep(60); }
static void run(char *s)
{
    int x, y; char a[200];
    if (sscanf(s, "shot %199s", a) == 1) { char t[300]; sprintf(t, "%s.bmp", a); path(g_name, t); g_shot = 1; for (x = 0; g_shot && x < 500; x++) Sleep(10); if (g_shot) glog("shot timeout"); }
    else if (sscanf(s, "click %d %d", &x, &y) == 2) { mv(x, y); btn(0, 120); } else if (sscanf(s, "rclick %d %d", &x, &y) == 2) { mv(x, y); btn(1, 120); }
    else if (sscanf(s, "move %d %d", &x, &y) == 2) mv(x, y);
    else if (sscanf(s, "rel %d %d", &x, &y) == 2) { rel(x, y, 0, 0); Sleep(60); }
    else if (sscanf(s, "btn %d %d", &x, &y) == 2) btn(x, y);
    else if (sscanf(s, "wheel %d", &x) == 1) { rel(0, 0, x, 0); Sleep(100); }
    else if (sscanf(s, "key %i %d", &x, &y) == 2) key(x, y); else if (sscanf(s, "key %i", &x) == 1) key(x, 110);
    else if (sscanf(s, "char %d", &x) == 1) { PostMessageW(g_w, WM_CHAR, x, 1); Sleep(30); }
    else if (sscanf(s, "wait %d", &x) == 1) Sleep(x);
    else if (!strncmp(s, "stat", 4)) glog("frames %ld hwnd %p", g_frames, g_w);
    else if (!strncmp(s, "quit", 4)) TerminateProcess(GetCurrentProcess(), 0);
}
static LONG CALLBACK veh(EXCEPTION_POINTERS *e)
{
    DWORD c = e->ExceptionRecord->ExceptionCode; static int n; if (c == 0xC0000005 && n < 5) { DWORD *s = (DWORD *)e->ContextRecord->Esp; char b[1500]; int i, k = 0; n++; for (i = 0; i < 160 && k < 1400; i++) if (s[i] > 0x401000 && s[i] < 0xcd3000) k += sprintf(b + k, "%x ", s[i]); b[k] = 0; glog("AV eip %x addr %x | %s", e->ContextRecord->Eip, e->ExceptionRecord->ExceptionInformation[1], b); } return 0;
}
static DWORD WINAPI pump(LPVOID q)
{
    char c[MAX_PATH], d[MAX_PATH], b[8000]; path(c, "cmd.txt"); path(d, "cmd.done");
    for (;;) { FILE *f = fopen(c, "rb"); if (f) { size_t n = fread(b, 1, sizeof b - 1, f); char *p; b[n] = 0; fclose(f); DeleteFileA(c); for (p = strtok(b, "\r\n"); p; p = strtok(0, "\r\n")) run(p); if ((f = fopen(d, "wb"))) fclose(f); } Sleep(15); }
}
/* 二重起動の判定を外す: 名前にプロセス番号を足す（字幕の確認と画面の確認を同時に進めるため） */
static HANDLE(WINAPI *o_cm)(LPSECURITY_ATTRIBUTES, BOOL, LPCSTR);
static HANDLE WINAPI h_cm(LPSECURITY_ATTRIBUTES a, BOOL i, LPCSTR n) { char b[300]; if (n && *n) { sprintf(b, "%.200s_%lu", n, GetCurrentProcessId()); n = b; } return o_cm(a, i, n); }
void test_init(void)
{
    InitializeCriticalSection(&g_cs); InitializeCriticalSection(&g_qs); if (!GetEnvironmentVariableA("ARCJP_OUT", g_base, MAX_PATH - 1)) return; strcat(g_base, "\\"); GetEnvironmentVariableA("ARCJP_DOCS", g_docs, MAX_PATH); MH_Initialize(); AddVectoredExceptionHandler(1, veh);
    iat_hook("kernel32", "CreateMutexA", h_cm, (void **)&o_cm);
    hk("user32", "CreateWindowExW", h_cw, (void **)&o_cw); hk("user32", "CreateWindowExA", h_ca, (void **)&o_ca); hk("user32", "GetCursorPos", h_gcp, 0); hk("user32", "SetCursorPos", h_scp, 0); hk("user32", "ClipCursor", h_clip, 0); hk("user32", "GetAsyncKeyState", h_gak, 0); hk("user32", "MessageBoxA", h_mba, 0);
    hk("user32", "SetWindowPos", h_swp, (void **)&o_swp); hk("user32", "ShowWindow", h_sw, (void **)&o_sw); hk("user32", "SetFocus", h_sf, 0); hk("user32", "SetForegroundWindow", h_sfw, 0); hk("user32", "GetForegroundWindow", h_gfw, 0); hk("user32", "GetActiveWindow", h_gfw, 0); hk("user32", "GetFocus", h_gfw, 0); hk("user32", "ChangeDisplaySettingsA", h_cds, 0); hk("user32", "ChangeDisplaySettingsExA", h_cdx, 0);
    iat_hook("shell32", "SHGetFolderPathA", h_sh, (void **)&o_sh); iat_hook("advapi32", "RegSetValueExA", h_rsv, (void **)&o_rs2); hk("d3d9", "Direct3DCreate9", h_d9, (void **)&o_d9); iat_hook("dinput8", "DirectInput8Create", h_di, (void **)&o_di); iat_hook("ole32", "CoCreateInstance", h_cc, (void **)&o_cc); iat_hook("winmm", "waveOutWrite", h_wo, (void **)&o_wo);
    { char v[32]; uint8_t *m = (uint8_t *)GetModuleHandleA(0), *p, *e = m + 0x900000; DWORD o; static const char k[] = "video\\dummy\\intro.bik";    /* 開始ムービーの読み替え（字幕の確認用） */
      if (GetEnvironmentVariableA("ARCJP_MOVIE", v, 32)) { PIMAGE_NT_HEADERS h = (void *)(m + ((PIMAGE_DOS_HEADER)m)->e_lfanew); PIMAGE_SECTION_HEADER c = IMAGE_FIRST_SECTION(h); int i;
        for (i = 0; i < h->FileHeader.NumberOfSections; i++) for (p = m + c[i].VirtualAddress, e = p + c[i].Misc.VirtualSize - sizeof k; p < e; p++) if (*p == 'v' && !memcmp(p, k, sizeof k)) { VirtualProtect(p, 32, PAGE_READWRITE, &o); sprintf((char *)p, "video\\dummy\\%s.bik", v); VirtualProtect(p, 32, o, &o); glog("movie %s", p); } } }
    CreateThread(0, 0, pump, 0, 0, 0);
}
#endif
