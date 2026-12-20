/* テスト版だけの機能（G3JP_TEST）
 *  - ウィンドウ名を「TWJP-TEST <pid>」にする
 *  - Gothic3_JP\cmd.txt のコマンドを実行する（shot 名前 / key VK / click x y / ...）
 *  - Present でバックバッファを BMP に保存する
 */
#ifdef G3JP_TEST
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <d3d9.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include "g3jp.h"
#include "minhook/include/MinHook.h"

HWND g_hwnd;
static char g_title[64];
static volatile LONG g_shot_req;
static char g_shot_name[MAX_PATH];

typedef HWND(WINAPI *CWEW_t)(DWORD, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
typedef HWND(WINAPI *CWEA_t)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
static CWEW_t o_CWEW; static CWEA_t o_CWEA;
typedef BOOL(WINAPI *SWTA_t)(HWND, LPCSTR);
static SWTA_t o_SWTA;

static HWND WINAPI h_CWEW(DWORD ex, LPCWSTR cls, LPCWSTR name, DWORD st, int x, int y, int w, int h, HWND par, HMENU m, HINSTANCE hi, LPVOID p)
{
    WCHAR t[64];
    HWND r;
    MultiByteToWideChar(CP_ACP, 0, g_title, -1, t, 64);
    r = o_CWEW(ex, cls, (!par) ? t : name, st, x, y, w, h, par, m, hi, p);
    glog("CreateWindowExW %p par=%p", r, par);
    if (!par && !g_hwnd) g_hwnd = r;
    return r;
}
static HWND WINAPI h_CWEA(DWORD ex, LPCSTR cls, LPCSTR name, DWORD st, int x, int y, int w, int h, HWND par, HMENU m, HINSTANCE hi, LPVOID p)
{
    int main_wnd = !par && HIWORD(cls) && !strcmp(cls, "Gothic3 Engine");
    HWND r = o_CWEA(ex, cls, main_wnd ? g_title : name, st, x, y, w, h, par, m, hi, p);
    glog("CreateWindowExA %p par=%p cls=%s", r, par, HIWORD(cls) ? cls : "#");
    if (main_wnd) g_hwnd = r;
    return r;
}
static BOOL WINAPI h_SWTA(HWND w, LPCSTR s) { return o_SWTA(w, g_title); }

/* ユーザーの作業を邪魔しない: 前面化・カーソル操作を止める */
static BOOL WINAPI h_SetForegroundWindow(HWND w) { return TRUE; }
static HWND WINAPI h_GetForegroundWindow(void) { return g_hwnd; }
static HWND WINAPI h_GetActiveWindow(void) { return g_hwnd; }
static BOOL WINAPI h_ClipCursor(const RECT *r) { return TRUE; }
static BOOL WINAPI h_SetCursorPos(int x, int y) { return TRUE; }
typedef BOOL(WINAPI *SWP_t)(HWND, HWND, int, int, int, int, UINT);
static SWP_t o_SWP;
static BOOL WINAPI h_SWP(HWND w, HWND after, int x, int y, int cx, int cy, UINT fl)
{
    if (after == HWND_TOPMOST || after == HWND_TOP) after = HWND_NOTOPMOST;
    return o_SWP(w, after, x, y, cx, cy, fl | SWP_NOACTIVATE);
}
typedef BOOL(WINAPI *SW_t)(HWND, int);
static SW_t o_SW;
static BOOL WINAPI h_SW(HWND w, int c)
{
    if (c == SW_SHOW || c == SW_SHOWNORMAL || c == SW_SHOWDEFAULT || c == SW_RESTORE) c = SW_SHOWNOACTIVATE;
    return o_SW(w, c);
}

/* ---- 撮影 ---- */
static void save_bmp(const char *path, int w, int h, const uint8_t *bits, int pitch)
{
    FILE *f = fopen(path, "wb");
    BITMAPFILEHEADER fh = {0}; BITMAPINFOHEADER ih = {0}; int y;
    if (!f) return;
    fh.bfType = 0x4d42; fh.bfOffBits = sizeof fh + sizeof ih; fh.bfSize = fh.bfOffBits + w * h * 4;
    ih.biSize = sizeof ih; ih.biWidth = w; ih.biHeight = -h; ih.biPlanes = 1; ih.biBitCount = 32;
    fwrite(&fh, sizeof fh, 1, f); fwrite(&ih, sizeof ih, 1, f);
    for (y = 0; y < h; y++) fwrite(bits + y * pitch, 4, w, f);
    fclose(f);
}

static void do_shot(IDirect3DDevice9 *dev)
{
    IDirect3DSurface9 *bb = 0, *sys = 0; D3DSURFACE_DESC d; D3DLOCKED_RECT lr;
    if (FAILED(dev->lpVtbl->GetBackBuffer(dev, 0, 0, D3DBACKBUFFER_TYPE_MONO, &bb))) return;
    bb->lpVtbl->GetDesc(bb, &d);
    if (SUCCEEDED(dev->lpVtbl->CreateOffscreenPlainSurface(dev, d.Width, d.Height, d.Format, D3DPOOL_SYSTEMMEM, &sys, 0))) {
        if (SUCCEEDED(dev->lpVtbl->GetRenderTargetData(dev, bb, sys)) &&
            SUCCEEDED(sys->lpVtbl->LockRect(sys, &lr, 0, D3DLOCK_READONLY))) {
            save_bmp(g_shot_name, d.Width, d.Height, (uint8_t *)lr.pBits, lr.Pitch);
            sys->lpVtbl->UnlockRect(sys);
            glog("shot %s %dx%d fmt=%d", g_shot_name, d.Width, d.Height, d.Format);
        } else glog("shot: GetRenderTargetData failed (ms=%d)", d.MultiSampleType);
        sys->lpVtbl->Release(sys);
    }
    bb->lpVtbl->Release(bb);
}

volatile LONG g_frames;
/* Present は movsub.c がフックし、字幕を描いたあとここを呼ぶ */
void test_present(void *dv)
{
    IDirect3DDevice9 *d = (IDirect3DDevice9 *)dv;
    InterlockedIncrement(&g_frames);
    if (g_shot_req) { do_shot(d); g_shot_req = 0; }
}

void test_on_device(void *dev) { (void)dev; }

/* ---- 入力 ---- */
static void post_key(int vk)
{
    UINT sc = MapVirtualKeyA(vk, 0);
    PostMessageA(g_hwnd, WM_KEYDOWN, vk, 1 | (sc << 16));
    Sleep(60);
    PostMessageA(g_hwnd, WM_KEYUP, vk, 1 | (sc << 16) | 0xC0000000);
}

/* ---- DirectInput 注入 ---- */
static volatile int g_kdown[256];        /* DIK -> 押下の残りフレーム */
static volatile int g_mx = 640, g_my = 360, g_mbtn[3];
static volatile LONG g_dx, g_dy;   /* まだ渡していないマウスの移動量 */
typedef struct { DWORD ofs, data; } Ev;
static Ev g_kq[256]; static volatile LONG g_kqn;
static Ev g_mq[256]; static volatile LONG g_mqn;
static CRITICAL_SECTION g_qcs;
static void qpush(Ev *q, volatile LONG *n, DWORD ofs, DWORD data)
{
    EnterCriticalSection(&g_qcs);
    if (*n < 256) { q[*n].ofs = ofs; q[*n].data = data; (*n)++; }
    LeaveCriticalSection(&g_qcs);
}
typedef HRESULT(WINAPI *GDS_t)(IDirectInputDevice8A *, DWORD, LPVOID);
typedef HRESULT(WINAPI *GDD_t)(IDirectInputDevice8A *, DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD);
static GDS_t o_GDS; static GDD_t o_GDD;
static volatile LONG g_nGDS[2], g_nGDD[2];
typedef HRESULT(WINAPI *ACQ_t)(IDirectInputDevice8A *);
static ACQ_t o_ACQ;
static HRESULT WINAPI h_ACQ(IDirectInputDevice8A *d) { HRESULT r = o_ACQ(d); return FAILED(r) ? DI_OK : r; }
static IDirectInputDevice8A *g_kbd, *g_mouse;
static HRESULT WINAPI h_GDS(IDirectInputDevice8A *d, DWORD n, LPVOID p)
{
    HRESULT r = o_GDS(d, n, p);
    InterlockedIncrement(&g_nGDS[d == g_mouse]);
    if (n == 256) {
        int i; uint8_t *k = (uint8_t *)p;
        if (FAILED(r)) { memset(p, 0, n); r = DI_OK; }
        for (i = 0; i < 256; i++) if (g_kdown[i]) k[i] = 0x80;
    } else if (n == sizeof(DIMOUSESTATE) || n == sizeof(DIMOUSESTATE2)) {
        DIMOUSESTATE *m = (DIMOUSESTATE *)p;
        if (FAILED(r)) { memset(p, 0, n); r = DI_OK; }
        m->lX = InterlockedExchange(&g_dx, 0); m->lY = InterlockedExchange(&g_dy, 0);
        if (g_mbtn[0]) m->rgbButtons[0] = 0x80;
        if (g_mbtn[1]) m->rgbButtons[1] = 0x80;
    }
    return r;
}
static HRESULT WINAPI h_GDD(IDirectInputDevice8A *d, DWORD sz, LPDIDEVICEOBJECTDATA od, LPDWORD in, DWORD fl)
{
    HRESULT r = o_GDD(d, sz, od, in, fl);
    InterlockedIncrement(&g_nGDD[d == g_mouse]);
    Ev *q = 0; volatile LONG *qn = 0;
    if (d == g_kbd) { q = g_kq; qn = &g_kqn; }
    else if (d == g_mouse) { q = g_mq; qn = &g_mqn; }
    if (FAILED(r) && in) { *in = 0; r = DI_OK; }
    if (d == g_mouse && od && in) { DWORD i; for (i = 0; i < *in; ) { DIDEVICEOBJECTDATA *e = (DIDEVICEOBJECTDATA *)((char *)od + i * sz);
        if (e->dwOfs == DIMOFS_X || e->dwOfs == DIMOFS_Y || e->dwOfs == DIMOFS_Z) { memmove(e, (char *)e + sz, (*in - i - 1) * sz); (*in)--; } else i++; } }
    if (d == g_mouse && od && in && !(fl & DIGDD_PEEK) && (g_dx || g_dy)) {
        LONG dx = InterlockedExchange(&g_dx, 0), dy = InterlockedExchange(&g_dy, 0);
        DIDEVICEOBJECTDATA *e = (DIDEVICEOBJECTDATA *)((char *)od + (*in) * sz);
        memset(e, 0, sz); e->dwOfs = DIMOFS_X; e->dwData = (DWORD)dx; e->dwTimeStamp = GetTickCount(); (*in)++;
        e = (DIDEVICEOBJECTDATA *)((char *)od + (*in) * sz);
        memset(e, 0, sz); e->dwOfs = DIMOFS_Y; e->dwData = (DWORD)dy; e->dwTimeStamp = GetTickCount(); (*in)++;
    }
    if (q && od && in && !(fl & DIGDD_PEEK)) {
        EnterCriticalSection(&g_qcs);
        if (*qn) {
            DWORD cap = 0, i; LONG k = 0;
            /* 呼び出し側のバッファの空きに入れる（in は呼び出し時の容量だったはず。足りなければ次回） */
            cap = 32;
            for (i = *in; i < cap && k < *qn; i++, k++) {
                DIDEVICEOBJECTDATA *e = (DIDEVICEOBJECTDATA *)((char *)od + i * sz);
                memset(e, 0, sz); e->dwOfs = q[k].ofs; e->dwData = q[k].data; e->dwTimeStamp = GetTickCount();
            }
            *in = i;
            memmove(q, q + k, (*qn - k) * sizeof(Ev)); *qn -= k;
        }
        LeaveCriticalSection(&g_qcs);
    }
    return r;
}
typedef HRESULT(WINAPI *DICD_t)(IDirectInput8A *, REFGUID, LPDIRECTINPUTDEVICE8A *, LPUNKNOWN);
static DICD_t o_DICD;
static HRESULT WINAPI h_DICD(IDirectInput8A *self, REFGUID g, LPDIRECTINPUTDEVICE8A *dev, LPUNKNOWN u)
{
    HRESULT r = o_DICD(self, g, dev, u);
    if (SUCCEEDED(r) && dev && *dev) {
        void **vt = *(void ***)*dev;
        if (IsEqualGUID(g, &GUID_SysKeyboard)) g_kbd = *dev;
        if (IsEqualGUID(g, &GUID_SysMouse)) g_mouse = *dev;
        glog("DI CreateDevice kbd=%d mouse=%d", g_kbd == *dev, g_mouse == *dev);
        if (!o_GDS) {
            if (MH_CreateHook(vt[9], h_GDS, (void **)&o_GDS) == MH_OK) MH_EnableHook(vt[9]);
            if (MH_CreateHook(vt[10], h_GDD, (void **)&o_GDD) == MH_OK) MH_EnableHook(vt[10]);
            if (MH_CreateHook(vt[7], h_ACQ, (void **)&o_ACQ) == MH_OK) MH_EnableHook(vt[7]);
        }
    }
    return r;
}
typedef HRESULT(WINAPI *DI8C_t)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN);
static DI8C_t o_DI8C;
static HRESULT WINAPI h_DI8C(HINSTANCE h, DWORD v, REFIID id, LPVOID *out, LPUNKNOWN u)
{
    HRESULT r = o_DI8C(h, v, id, out, u);
    if (SUCCEEDED(r) && out && *out && !o_DICD) {
        void **vt = **(void ****)out;
        if (MH_CreateHook(vt[3], h_DICD, (void **)&o_DICD) == MH_OK) MH_EnableHook(vt[3]);
    }
    return r;
}
static BOOL WINAPI h_GetCursorPos(LPPOINT p)
{
    POINT q = { g_mx, g_my };
    ClientToScreen(g_hwnd, &q);
    *p = q;
    return TRUE;
}
static SHORT WINAPI h_GetAsyncKeyState(int vk)
{
    if (vk == VK_LBUTTON) return g_mbtn[0] ? (SHORT)0x8000 : 0;
    if (vk == VK_RBUTTON) return g_mbtn[1] ? (SHORT)0x8000 : 0;
    { UINT sc = MapVirtualKeyA(vk, 0); if (sc && sc < 256 && g_kdown[sc]) return (SHORT)0x8000; }
    return 0;
}

typedef HANDLE(WINAPI *CFA_t)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static CFA_t o_CFA;
static HANDLE WINAPI h_CFA(LPCSTR n, DWORD a, DWORD sh, LPSECURITY_ATTRIBUTES sa, DWORD cd, DWORD fl, HANDLE t)
{
    HANDLE h = o_CFA(n, a, sh, sa, cd, fl, t);
    DWORD e = GetLastError();
    if (n && !strstr(n, "Gothic3_JP")) glog("CreateFileA %s -> %p", n, h);
    SetLastError(e);
    return h;
}

static void di_key(int dik, int ms)
{
    g_kdown[dik] = 1; qpush(g_kq, &g_kqn, dik, 0x80);
    Sleep(ms);
    g_kdown[dik] = 0; qpush(g_kq, &g_kqn, dik, 0);
}
static void mouse_move(int x, int y)
{
    g_mx = x; g_my = y;
    InterlockedExchange(&g_dx, -5000); InterlockedExchange(&g_dy, -5000);
    Sleep(150);
    InterlockedExchange(&g_dx, x); InterlockedExchange(&g_dy, y);
    Sleep(150);
    PostMessageA(g_hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
}
static void mouse_click(int x, int y, int b)
{
    UINT dn = b ? WM_RBUTTONDOWN : WM_LBUTTONDOWN, up = b ? WM_RBUTTONUP : WM_LBUTTONUP;
    mouse_move(x + 1, y); Sleep(60); mouse_move(x, y); Sleep(120);
    g_mbtn[b] = 1; qpush(g_mq, &g_mqn, DIMOFS_BUTTON0 + b, 0x80);
    PostMessageA(g_hwnd, dn, b ? MK_RBUTTON : MK_LBUTTON, MAKELPARAM(x, y));
    Sleep(150);
    g_mbtn[b] = 0; qpush(g_mq, &g_mqn, DIMOFS_BUTTON0 + b, 0);
    PostMessageA(g_hwnd, up, 0, MAKELPARAM(x, y));
    Sleep(100);
}

/* ---- コマンド ---- */
static void run_cmd(char *line)
{
    char a[MAX_PATH]; int x, y;
    if (sscanf(line, "shot %259s", a) == 1) {
        sprintf(g_shot_name, "%scapture\\%s.bmp", g_dir, a);
        g_shot_req = 1;
        { int i; for (i = 0; i < 200 && g_shot_req; i++) Sleep(10); }
    } else if (!strncmp(line, "activate", 8)) {
        /* 前面には出さず、ゲームにだけ「アクティブになった」と知らせる */
        SendMessageA(g_hwnd, WM_ACTIVATEAPP, TRUE, 0);
        SendMessageA(g_hwnd, WM_NCACTIVATE, TRUE, 0);
        SendMessageA(g_hwnd, WM_ACTIVATE, WA_ACTIVE, 0);
        SendMessageA(g_hwnd, WM_SETFOCUS, 0, 0);
    } else if (sscanf(line, "vk %i", &x) == 1) {
        post_key(x);
    } else if (sscanf(line, "key %i %d", &x, &y) == 2) {
        di_key(x, y); movsub_skip();
    } else if (sscanf(line, "key %i", &x) == 1) {
        di_key(x, 120); movsub_skip();
    } else if (sscanf(line, "click %d %d", &x, &y) == 2) {
        mouse_click(x, y, 0); movsub_skip();
    } else if (sscanf(line, "rclick %d %d", &x, &y) == 2) {
        mouse_click(x, y, 1);
    } else if (sscanf(line, "rel %d %d", &x, &y) == 2) {
        InterlockedExchange(&g_dx, x); InterlockedExchange(&g_dy, y); Sleep(100);
    } else if (sscanf(line, "btn %d %d", &x, &y) == 2) {
        g_mbtn[x] = 1; qpush(g_mq, &g_mqn, DIMOFS_BUTTON0 + x, 0x80);
        Sleep(y);
        g_mbtn[x] = 0; qpush(g_mq, &g_mqn, DIMOFS_BUTTON0 + x, 0);
        Sleep(100);
    } else if (sscanf(line, "move %d %d", &x, &y) == 2) {
        mouse_move(x, y);
    } else if (sscanf(line, "type %259[^\n]", a) == 1) {
        int i; for (i = 0; a[i]; i++) { PostMessageA(g_hwnd, WM_CHAR, (uint8_t)a[i], 1); Sleep(30); }
    } else if (sscanf(line, "peek %x", (unsigned *)&x) == 1) {
        glog("peek %08x = %08x", x, *(uint32_t *)(uintptr_t)x);
    } else if (!strncmp(line, "distat", 6)) {
        glog("GDS kbd %ld mouse %ld / GDD kbd %ld mouse %ld", g_nGDS[0], g_nGDS[1], g_nGDD[0], g_nGDD[1]);
    } else if (sscanf(line, "sleep %d", &x) == 1) {
        Sleep(x);
    }
    glog("cmd: %s", line);
}

static DWORD WINAPI cmd_thread(LPVOID p)
{
    char path[MAX_PATH], done[MAX_PATH];
    sprintf(path, "%scmd.txt", g_dir);
    sprintf(done, "%scmd.done", g_dir);
    for (;;) {
        FILE *f = fopen(path, "r");
        if (f) {
            char line[1024];
            while (fgets(line, sizeof line, f)) {
                char *e = line + strlen(line);
                while (e > line && (e[-1] == '\n' || e[-1] == '\r')) *--e = 0;
                if (line[0]) run_cmd(line);
            }
            fclose(f);
            DeleteFileA(path);
            { FILE *g = fopen(done, "w"); if (g) { fprintf(g, "%ld\n", g_frames); fclose(g); } }
        }
        Sleep(50);
    }
    return 0;
}

void test_init(void)
{
    HMODULE en = GetModuleHandleA("Engine.dll");
    HMODULE mods[3]; int i;
    char cap[MAX_PATH];
    mods[0] = GetModuleHandleA(0); mods[1] = en; mods[2] = GetModuleHandleA("Game.dll");
    strcpy(g_title, "Gothic3JP TEST");
    sprintf(cap, "%scapture", g_dir); CreateDirectoryA(g_dir, 0); CreateDirectoryA(cap, 0);
    InitializeCriticalSection(&g_qcs);
    for (i = 0; i < 3; i++) {
        HMODULE m = mods[i];
        if (!m) continue;
        iat_hook(m, "user32.dll", "CreateWindowExW", h_CWEW, (void **)&o_CWEW);
        iat_hook(m, "user32.dll", "CreateWindowExA", h_CWEA, (void **)&o_CWEA);
        iat_hook(m, "user32.dll", "SetWindowTextA", h_SWTA, (void **)&o_SWTA);
        iat_hook(m, "user32.dll", "SetForegroundWindow", h_SetForegroundWindow, 0);
        iat_hook(m, "user32.dll", "GetForegroundWindow", h_GetForegroundWindow, 0);
        iat_hook(m, "user32.dll", "GetActiveWindow", h_GetActiveWindow, 0);
        iat_hook(m, "user32.dll", "ClipCursor", h_ClipCursor, 0);
        iat_hook(m, "user32.dll", "SetCursorPos", h_SetCursorPos, 0);
        iat_hook(m, "user32.dll", "SetWindowPos", h_SWP, (void **)&o_SWP);
        iat_hook(m, "user32.dll", "ShowWindow", h_SW, (void **)&o_SW);
        iat_hook(m, "dinput8.dll", "DirectInput8Create", h_DI8C, (void **)&o_DI8C);
        iat_hook(m, "user32.dll", "GetCursorPos", h_GetCursorPos, 0);
        iat_hook(m, "user32.dll", "GetAsyncKeyState", h_GetAsyncKeyState, 0);
    }
    CreateThread(0, 0, cmd_thread, 0, 0, 0);
}
#endif
