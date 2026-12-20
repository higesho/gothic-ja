/* テスト用（build.bat test のときだけ）
 *  - ウィンドウ名を "Gothic2JP TEST" にする
 *  - 描いた文字列を drawn.txt に記録（UTF-8）
 *  - GothicJP\cmd.txt のコマンドを毎フレーム読む:
 *      tap <DIK十進> [フレーム数]   キーを押す
 *      down <DIK> / up <DIK>
 *      shot <ファイル名.bmp>        バックバッファを保存
 *      wait <フレーム数>            次の行まで待つ
 *  - 非アクティブでも動くよう GetActiveWindow などを偽る
 */
#ifdef GJP_TEST
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define DIRECTINPUT_VERSION 0x0700
#include <ddraw.h>
#include <dinput.h>
#include <mmsystem.h>
#include <dsound.h>
static void con_eval(const char *s);
extern int g_ngd, g_npk, g_nerr, g_ninj;
#include "gjp.h"

extern char *euc_to_utf8_alloc(const char *s);

static HWND g_wnd;
static char g_cmdpath[MAX_PATH], g_dir2[MAX_PATH];
static uint8_t g_keys[256];          /* 押下中（フレーム残数） */
static DWORD g_keyhold[256]; static uint8_t g_keyon[256];
static IDirectDrawSurface7 *g_primary, *g_back, *g_rt;
static char g_shot[MAX_PATH];
static DWORD g_until;
static char *g_cmdbuf; static int g_spos;

/* ---- drawn.txt ---- */
static FILE *g_drawn;
static uint32_t g_seen[1 << 16];
static void frame(IDirectDrawSurface7 *back);
void test_drawn(const char *s, int x, int y)
{
    uint32_t h = 2166136261u; const uint8_t *p; int nb = 0;
    frame(0);   /* D3D11 Renderer では DirectDraw も入力取得も来ないことがあるので、文字描画からもコマンドを読む */
    for (p = (const uint8_t *)s; *p; p++) { h ^= *p; h *= 16777619u; }
    if (g_seen[h & 0xffff] == h) return;
    g_seen[h & 0xffff] = h;
    if (!g_drawn) {
        char path[MAX_PATH]; sprintf(path, "%sdrawn.txt", g_dir2);
        g_drawn = fopen(path, "ab");
        if (!g_drawn) return;
    }
    {
        /* EUC と cp1252 を UTF-8 に */
        WCHAR w[2048]; int wn = 0; char u[6144];
        for (p = (const uint8_t *)s; *p && wn < 2040; p++) {
            if (p[0] >= 0xA1 && p[1] >= 0xA1) { w[wn++] = euc_to_wc(p[0], p[1]); p++; }
            else { char c = (char)*p; MultiByteToWideChar(1252, 0, &c, 1, &w[wn++], 1); }
        }
        nb = WideCharToMultiByte(CP_UTF8, 0, w, wn, u, sizeof u, 0, 0);
        fprintf(g_drawn, "%d,%d\t", x, y);
        fwrite(u, 1, nb, g_drawn); fputc('\n', g_drawn); fflush(g_drawn);
    }
}

/* ---- 画面保存 ---- */
static void save_surface(IDirectDrawSurface7 *s, const char *file)
{
    DDSURFACEDESC2 d; FILE *f; int y, x;
    memset(&d, 0, sizeof d); d.dwSize = sizeof d;
    if (s->lpVtbl->Lock(s, 0, &d, DDLOCK_WAIT | DDLOCK_READONLY, 0) != DD_OK) { glog("shot: lock failed"); return; }
    f = fopen(file, "wb");
    if (f) {
        BITMAPFILEHEADER fh; BITMAPINFOHEADER ih; int W = d.dwWidth, H = d.dwHeight, bpp = d.ddpfPixelFormat.dwRGBBitCount;
        uint8_t *row = (uint8_t *)malloc(W * 3 + 4);
        memset(&fh, 0, sizeof fh); memset(&ih, 0, sizeof ih);
        fh.bfType = 0x4d42; fh.bfOffBits = sizeof fh + sizeof ih; fh.bfSize = fh.bfOffBits + ((W * 3 + 3) & ~3) * H;
        ih.biSize = sizeof ih; ih.biWidth = W; ih.biHeight = -H; ih.biPlanes = 1; ih.biBitCount = 24;
        fwrite(&fh, sizeof fh, 1, f); fwrite(&ih, sizeof ih, 1, f);
        for (y = 0; y < H; y++) {
            uint8_t *src = (uint8_t *)d.lpSurface + y * d.lPitch;
            for (x = 0; x < W; x++) {
                uint32_t v;
                if (bpp == 32) v = ((uint32_t *)src)[x];
                else { uint16_t c = ((uint16_t *)src)[x]; v = ((c >> 11) & 31) * 255 / 31 << 16 | ((c >> 5) & 63) * 255 / 63 << 8 | (c & 31) * 255 / 31; }
                row[x * 3] = (uint8_t)v; row[x * 3 + 1] = (uint8_t)(v >> 8); row[x * 3 + 2] = (uint8_t)(v >> 16);
            }
            fwrite(row, 1, (W * 3 + 3) & ~3, f);
        }
        free(row); fclose(f);
        glog("shot %s %dx%d bpp %d", file, W, H, bpp);
    }
    s->lpVtbl->Unlock(s, 0);
}

/* ---- コマンド ---- */
static DWORD g_lastflip;
static void poll_cmd(void)
{
    if ((int)(GetTickCount() - g_until) < 0 || g_shot[0]) return;
    if (!g_cmdbuf) {
        int n; char *b = (char *)read_all(g_cmdpath, &n);
        if (!b) return;
        DeleteFileA(g_cmdpath);
        g_cmdbuf = b; g_spos = 0;
        /* 背後で起動した窓はアクティブ通知を一度も受けていないので、ここで知らせる（前面には出さない） */
        if (g_wnd) { SendMessageA(g_wnd, WM_ACTIVATEAPP, TRUE, 0); SendMessageA(g_wnd, WM_ACTIVATE, WA_ACTIVE, 0); SendMessageA(g_wnd, WM_SETFOCUS, 0, 0); }
    }
    while (g_cmdbuf && (int)(GetTickCount() - g_until) >= 0 && !g_shot[0]) {
        char line[512]; int k = 0; char *p = g_cmdbuf + g_spos;
        if (!*p) { free(g_cmdbuf); g_cmdbuf = 0; break; }
        while (p[k] && p[k] != '\n' && k < 511) { line[k] = p[k]; k++; }
        g_spos += k + (p[k] == '\n');
        line[k] = 0; if (k && line[k - 1] == '\r') line[k - 1] = 0;
        if (!strncmp(line, "tap ", 4)) {
            int dik = 0, ms = 120; sscanf(line + 4, "%d %d", &dik, &ms);
            if (ms < 30) ms = 120;   /* 旧書式（フレーム数）は既定値に */
            if (dik > 0 && dik < 256) { g_keyhold[dik] = GetTickCount() + ms; g_keyon[dik] = 1; }
            g_until = GetTickCount() + ms + 100;
        } else if (!strncmp(line, "down ", 5)) { int dik = atoi(line + 5); if (dik > 0 && dik < 256) { g_keyon[dik] = 2; } }
        else if (!strncmp(line, "up ", 3)) { int dik = atoi(line + 3); if (dik > 0 && dik < 256) g_keyon[dik] = 0; }
        else if (!strncmp(line, "shot ", 5)) {
            /* D3D11 Renderer などで DirectDraw の表示が来ないときは撮らない（外から PrintWindow で撮る） */
            if (GetTickCount() - g_lastflip < 2000) sprintf(g_shot, "%s%s", g_dir2, line + 5);
            else glog("shot skipped (no ddraw)");
        }
        else if (!strncmp(line, "wait ", 5)) g_until = GetTickCount() + atoi(line + 5);
        else if (!strncmp(line, "vk ", 3)) {   /* vk <仮想キー> <スキャンコード>：窓へ WM_KEYDOWN/UP を送る */
            int vk = 0, sc = 0; sscanf(line + 3, "%d %d", &vk, &sc);
            if (g_wnd) {
                LPARAM ext = (sc >= 0xc8) ? (1 << 24) : 0;
                PostMessageA(g_wnd, WM_KEYDOWN, vk, 1 | ((sc & 0x7f) << 16) | ext);
                PostMessageA(g_wnd, WM_KEYUP, vk, 1 | ((sc & 0x7f) << 16) | ext | (3u << 30));
            }
            g_until = GetTickCount() + 150;
        }
        else if (!strncmp(line, "log ", 4)) glog("cmd: %s", line + 4);
        else if (!strncmp(line, "con ", 4)) con_eval(line + 4);
    }
}

/* ---- DirectDraw ---- */
typedef HRESULT (WINAPI *DDCreateEx_t)(GUID *, LPVOID *, REFIID, IUnknown *);
typedef HRESULT (STDMETHODCALLTYPE *CreateSurface_t)(IDirectDraw7 *, LPDDSURFACEDESC2, LPDIRECTDRAWSURFACE7 *, IUnknown *);
typedef HRESULT (STDMETHODCALLTYPE *Flip_t)(IDirectDrawSurface7 *, LPDIRECTDRAWSURFACE7, DWORD);
typedef HRESULT (STDMETHODCALLTYPE *Blt_t)(IDirectDrawSurface7 *, LPRECT, LPDIRECTDRAWSURFACE7, LPRECT, DWORD, LPDDBLTFX);
static DDCreateEx_t o_DDCreateEx; static CreateSurface_t o_CreateSurface; static Flip_t o_Flip; static Blt_t o_Blt;

/* 1 フレームに 1 回：キーボードの GetDeviceState から呼ぶ（窓モードでは Flip が来ないため） */
static void frame(IDirectDrawSurface7 *back)
{
    if (back) { static int nb; g_lastflip = GetTickCount(); if (g_shot[0] && ++nb >= 3) { nb = 0; save_surface(back, g_shot); g_shot[0] = 0; } return; }
    poll_cmd();
    {
        int i;
        for (i = 0; i < 256; i++) {
            if (g_keyon[i] == 1 && (int)(GetTickCount() - g_keyhold[i]) >= 0) g_keyon[i] = 0;
            g_keys[i] = g_keyon[i] ? 0x80 : 0;
        }
    }
}
static HRESULT STDMETHODCALLTYPE hk_Flip(IDirectDrawSurface7 *s, LPDIRECTDRAWSURFACE7 t, DWORD f)
{
    if (s == g_primary) {
        IDirectDrawSurface7 *b = g_back;
        if (!b) { DDSCAPS2 c; memset(&c, 0, sizeof c); c.dwCaps = DDSCAPS_BACKBUFFER; if (s->lpVtbl->GetAttachedSurface(s, &c, &b) == DD_OK) { g_back = b; } }
        frame(g_back);
    }
    return o_Flip(s, t, f);
}
static HRESULT STDMETHODCALLTYPE hk_Blt(IDirectDrawSurface7 *s, LPRECT dr, LPDIRECTDRAWSURFACE7 src, LPRECT sr, DWORD f, LPDDBLTFX fx)
{
    static int nlog;
    if (nlog < 20 && src) { nlog++; glog("Blt dst %p src %p (primary %p rt %p)", s, src, g_primary, g_rt); }
    { static DWORD t0; static int nb, np; if (s == g_primary && src) nb++; else np++; if (GetTickCount() - t0 > 5000) { t0 = GetTickCount(); glog("blt primary %d other %d getdata %d peek %d err %d inj %d", nb, np, g_ngd, g_npk, g_nerr, g_ninj); nb = np = 0; g_ngd = g_npk = g_nerr = g_ninj = 0; } }
    if (s == g_primary && src) { frame(src); frame(0); }
    return o_Blt(s, dr, src, sr, f, fx);
}
static void vt_patch(void **vt, int idx, void *fn, void **orig)
{
    DWORD old;
    if (vt[idx] == fn) return;
    VirtualProtect(&vt[idx], 4, PAGE_READWRITE, &old);
    *orig = vt[idx]; vt[idx] = fn;
    VirtualProtect(&vt[idx], 4, old, &old);
}
static HRESULT STDMETHODCALLTYPE hk_CreateSurface(IDirectDraw7 *dd, LPDDSURFACEDESC2 d, LPDIRECTDRAWSURFACE7 *out, IUnknown *u)
{
    HRESULT r = o_CreateSurface(dd, d, out, u);
    if (r == DD_OK && d && (d->ddsCaps.dwCaps & DDSCAPS_PRIMARYSURFACE)) {
        g_primary = *out; g_back = 0;
        vt_patch(*(void ***)g_primary, 11, hk_Flip, (void **)&o_Flip);
        vt_patch(*(void ***)g_primary, 5, hk_Blt, (void **)&o_Blt);
        glog("primary surface %p", g_primary);
    } else if (r == DD_OK && d && (d->ddsCaps.dwCaps & DDSCAPS_3DDEVICE)) {
        g_rt = *out; glog("render target %p %ux%u", g_rt, d->dwWidth, d->dwHeight);
    }
    return r;
}
static HRESULT WINAPI hk_DDCreateEx(GUID *g, LPVOID *o, REFIID iid, IUnknown *u)
{
    HRESULT r = o_DDCreateEx(g, o, iid, u);
    if (r == DD_OK) vt_patch(*(void ***)*o, 6, hk_CreateSurface, (void **)&o_CreateSurface);
    return r;
}

/* コンソール命令をゲームの評価関数（A_CONEVAL）で直接実行する（テスト専用） */
typedef struct { void *vt; uint32_t al; char *p; uint32_t len, res; } GZStr;
typedef void (__fastcall *ZCtor_t)(void *self, void *edx, const char *s, void *al);
typedef void (__fastcall *ZTidy_t)(void *self, void *edx, int b);
typedef int (__cdecl *ConEval_t)(GZStr *in, GZStr *msg);
static void con_eval(const char *s)
{
    GZStr in, msg; char al = 0; int r;
    memset(&in, 0, sizeof in); memset(&msg, 0, sizeof msg);
    in.vt = msg.vt = (void *)A_ZSTRING_VT;
    ((ZCtor_t)A_ZCTOR)(&in.al, 0, s, &al);
    ((ZCtor_t)A_ZCTOR)(&msg.al, 0, "", &al);
    r = ((ConEval_t)A_CONEVAL)(&in, &msg);
    glog("con '%s' -> %d '%s'", s, r, msg.p ? msg.p : "");
    ((ZTidy_t)A_STR_TIDY)(&in.al, 0, 1);
    ((ZTidy_t)A_STR_TIDY)(&msg.al, 0, 1);
}
/* ---- DirectInput ---- */
typedef HRESULT (WINAPI *DICreateEx_t)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN);
typedef HRESULT (STDMETHODCALLTYPE *CreateDevEx_t)(void *, REFGUID, REFIID, LPVOID *, LPUNKNOWN);
typedef HRESULT (STDMETHODCALLTYPE *GetState_t)(void *, DWORD, LPVOID);
typedef HRESULT (STDMETHODCALLTYPE *GetData_t)(void *, DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD);
typedef HRESULT (STDMETHODCALLTYPE *Acquire_t)(void *);
static DICreateEx_t o_DICreateEx; static CreateDevEx_t o_CreateDevEx; static GetState_t o_GetState; static GetData_t o_GetData;
static Acquire_t o_Acquire;
static void *g_kbd;
static uint8_t g_prev[256];
static int g_usestate;
static DWORD g_seq;
int g_ngd, g_npk, g_nerr, g_ninj;

static HRESULT STDMETHODCALLTYPE hk_GetState(void *dev, DWORD n, LPVOID buf)
{
    HRESULT r = o_GetState(dev, n, buf);
    if (dev == g_kbd && n == 256) {
        int i;
        g_usestate = 1;
        frame(0);
        if (r != DI_OK) { memset(buf, 0, 256); r = DI_OK; }
        for (i = 0; i < 256; i++) ((uint8_t *)buf)[i] |= g_keys[i];
    }
    return r;
}
static HRESULT STDMETHODCALLTYPE hk_GetData(void *dev, DWORD sz, LPDIDEVICEOBJECTDATA d, LPDWORD n, DWORD fl)
{
    HRESULT r;
    DWORD cap = n ? *n : 0, got = 0;
    if (dev != g_kbd) return o_GetData(dev, sz, d, n, fl);

    r = o_GetData(dev, sz, d, n, fl);
    if (fl & DIGDD_PEEK) g_npk++; else g_ngd++;
    if (r != DI_OK && r != DI_BUFFEROVERFLOW) { g_nerr++; r = DI_OK; if (n) *n = 0; }
    got = n ? *n : 0;
    if (d && n) {
        /* PEEK のときは同じイベントを見せるだけで消費しない */
        int i, peek = (fl & DIGDD_PEEK) != 0;
        for (i = 0; i < 256 && got < cap; i++) if ((g_keys[i] & 0x80) != (g_prev[i] & 0x80)) {
            LPDIDEVICEOBJECTDATA e = (LPDIDEVICEOBJECTDATA)((char *)d + got * sz);
            memset(e, 0, sz);
            e->dwOfs = i; e->dwData = g_keys[i]; e->dwTimeStamp = GetTickCount(); e->dwSequence = g_seq + 1 + got;
            if (!peek) { g_prev[i] = g_keys[i]; g_seq++; g_ninj++; glog("inj %02x %02x", i, g_keys[i]); }
            got++;
        }
        *n = got;
    }
    return r;
}
typedef HRESULT (STDMETHODCALLTYPE *SetCoop_t)(void *, HWND, DWORD);
static SetCoop_t o_SetCoop;
/* 背景でも Acquire できるようにする（実キーは hk_GetData で捨て、注入だけを渡す） */
static HRESULT STDMETHODCALLTYPE hk_SetCoop(void *dev, HWND w, DWORD fl)
{
    if (dev == g_kbd) fl = (fl & ~(DISCL_FOREGROUND | DISCL_EXCLUSIVE)) | DISCL_BACKGROUND | DISCL_NONEXCLUSIVE;
    return o_SetCoop(dev, w, fl);
}
static HRESULT STDMETHODCALLTYPE hk_Acquire(void *dev) { HRESULT r = o_Acquire(dev); return dev == g_kbd ? DI_OK : r; }
static HRESULT STDMETHODCALLTYPE hk_CreateDevEx(void *di, REFGUID g, REFIID iid, LPVOID *o, LPUNKNOWN u)
{
    HRESULT r = o_CreateDevEx(di, g, iid, o, u);
    if (r == DI_OK && IsEqualGUID(g, &GUID_SysKeyboard)) {
        void **vt = *(void ***)*o;
        g_kbd = *o;
        vt_patch(vt, 9, hk_GetState, (void **)&o_GetState);
        vt_patch(vt, 10, hk_GetData, (void **)&o_GetData);
        vt_patch(vt, 7, hk_Acquire, (void **)&o_Acquire);
        glog("keyboard %p", g_kbd);
    }
    return r;
}
static HRESULT WINAPI hk_DICreateEx(HINSTANCE h, DWORD v, REFIID iid, LPVOID *o, LPUNKNOWN u)
{
    HRESULT r = o_DICreateEx(h, v, iid, o, u);
    if (r == DI_OK) vt_patch(*(void ***)*o, 9, hk_CreateDevEx, (void **)&o_CreateDevEx);
    return r;
}

/* ---- ウィンドウ ---- */
static HWND WINAPI hk_GetActiveWindow(void) { return g_wnd ? g_wnd : GetActiveWindow(); }
typedef int (__fastcall *GKey_t)(void *self, void *edx, int key);
static GKey_t o_GKey;
static int __fastcall hk_GKey(void *self, void *edx, int key)
{
    int r = o_GKey(self, 0, key);
    glog("gamekey %x -> %d", key, r);
    return r;
}
static HWND WINAPI hk_GetFocus(void) { return g_wnd ? g_wnd : GetFocus(); }
static BOOL WINAPI hk_SetForegroundWindow(HWND h) { (void)h; return TRUE; }   /* 前面に出さない */
/* 背後にあっても止まらないよう、非アクティブ化の通知を握りつぶす */
static WNDPROC o_wndproc;
static LRESULT CALLBACK test_wndproc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_ACTIVATEAPP && !w) w = TRUE;
    else if (m == WM_ACTIVATE && LOWORD(w) == WA_INACTIVE) w = WA_ACTIVE;
    else if (m == WM_KILLFOCUS) return 0;
    return CallWindowProcA(o_wndproc, h, m, w, l);
}
typedef HWND (WINAPI *CWE_t)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
static HWND WINAPI hk_CreateWindowExA(DWORD ex, LPCSTR cls, LPCSTR nm, DWORD st, int x, int y, int w, int h, HWND p, HMENU m, HINSTANCE i, LPVOID l)
{
    HWND r = CreateWindowExA(ex, cls, "Gothic2JP TEST", st, x, y, w, h, p, m, i, l);
    if (!g_wnd && !p && r) {
        g_wnd = r;
        o_wndproc = (WNDPROC)SetWindowLongPtrA(r, GWLP_WNDPROC, (LONG_PTR)test_wndproc);
    }
    return r;
}
static BOOL WINAPI hk_SetWindowTextA(HWND w, LPCSTR s) { return SetWindowTextA(w, w == g_wnd ? "Gothic2JP TEST" : s); }

/* 例外の発生場所を記録（最初の数回だけ） */
static LONG CALLBACK veh(EXCEPTION_POINTERS *e)
{
    static int cnt;
    DWORD code = e->ExceptionRecord->ExceptionCode;
    if (code == EXCEPTION_ACCESS_VIOLATION && cnt < 6) {
        HMODULE m = 0; char nm[MAX_PATH] = "?"; CONTEXT *c = e->ContextRecord; DWORD *sp = (DWORD *)c->Esp; int i;
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)c->Eip, &m);
        if (m) GetModuleFileNameA(m, nm, MAX_PATH);
        cnt++;
        glog("AV eip=%08lx (%s+%lx) addr=%08lx rw=%lu eax=%08lx ecx=%08lx edx=%08lx esi=%08lx edi=%08lx",
             c->Eip, strrchr(nm, '\\') ? strrchr(nm, '\\') + 1 : nm, c->Eip - (DWORD)m,
             (DWORD)e->ExceptionRecord->ExceptionInformation[1], (DWORD)e->ExceptionRecord->ExceptionInformation[0],
             c->Eax, c->Ecx, c->Edx, c->Esi, c->Edi);
        for (i = 0; i < 24; i++) {
            HMODULE m2 = 0; char n2[MAX_PATH];
            if (IsBadReadPtr(sp + i, 4)) break;
            if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)sp[i], &m2) && m2) {
                GetModuleFileNameA(m2, n2, MAX_PATH);
                glog("  [%d] %08lx %s+%lx", i, sp[i], strrchr(n2, '\\') + 1, sp[i] - (DWORD)m2);
            }
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

/* ---- 音：裏にあっても鳴り続けるよう DSBCAPS_GLOBALFOCUS を足す（窓が裏だと発話が終わらず会話が止まるため） ---- */
typedef HRESULT (WINAPI *DSCreate_t)(LPCGUID, void **, void *);
typedef HRESULT (STDMETHODCALLTYPE *DSCreateBuf_t)(void *, DSBUFFERDESC *, void **, void *);
static DSCreate_t o_DSCreate, o_DSCreate8; static DSCreateBuf_t o_DSCreateBuf;
static HRESULT STDMETHODCALLTYPE hk_DSCreateBuf(void *ds, DSBUFFERDESC *d, void **out, void *u)
{
    if (d && !(d->dwFlags & DSBCAPS_PRIMARYBUFFER)) d->dwFlags |= DSBCAPS_GLOBALFOCUS;
    return o_DSCreateBuf(ds, d, out, u);
}
static HRESULT WINAPI hk_DSCreate(LPCGUID g, void **o, void *u)
{
    HRESULT r = o_DSCreate(g, o, u);
    if (r == DS_OK) vt_patch(*(void ***)*o, 3, hk_DSCreateBuf, (void **)&o_DSCreateBuf);
    return r;
}
static HRESULT WINAPI hk_DSCreate8(LPCGUID g, void **o, void *u)
{
    HRESULT r = o_DSCreate8(g, o, u);
    if (r == DS_OK) vt_patch(*(void ***)*o, 3, hk_DSCreateBuf, (void **)&o_DSCreateBuf);
    return r;
}
static FARPROC WINAPI hk_GetProcAddress(HMODULE m, LPCSTR n)
{
    FARPROC f = GetProcAddress(m, n);
    if (f && (uintptr_t)n > 0xffff) {
        if (!strcmp(n, "DirectSoundCreate")) { o_DSCreate = (DSCreate_t)f; glog("hook DirectSoundCreate"); return (FARPROC)hk_DSCreate; }
        if (!strcmp(n, "DirectSoundCreate8")) { o_DSCreate8 = (DSCreate_t)f; glog("hook DirectSoundCreate8"); return (FARPROC)hk_DSCreate8; }
    }
    return f;
}
static void iat_patch(HMODULE m, const char *dll, const char *fn, void *hk)
{
    uint8_t *b = (uint8_t *)m; IMAGE_NT_HEADERS *nt; IMAGE_IMPORT_DESCRIPTOR *d;
    if (!m) return;
    nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    d = (IMAGE_IMPORT_DESCRIPTOR *)(b + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    for (; d->Name; d++) {
        IMAGE_THUNK_DATA *on, *ft;
        if (_stricmp((char *)(b + d->Name), dll)) continue;
        on = (IMAGE_THUNK_DATA *)(b + d->OriginalFirstThunk); ft = (IMAGE_THUNK_DATA *)(b + d->FirstThunk);
        for (; on->u1.AddressOfData; on++, ft++) {
            if (IMAGE_SNAP_BY_ORDINAL(on->u1.Ordinal)) continue;
            if (!strcmp((char *)((IMAGE_IMPORT_BY_NAME *)(b + on->u1.AddressOfData))->Name, fn)) {
                gjp_wr32((uint32_t)&ft->u1.Function, (uint32_t)hk); glog("iat %s!%s patched", dll, fn);
            }
        }
    }
}

void test_install(void)
{
    char exe[MAX_PATH], *s;
    AddVectoredExceptionHandler(1, veh);
    GetModuleFileNameA(0, exe, MAX_PATH);
    s = strrchr(exe, '\\'); if (s) s[1] = 0;
    sprintf(g_dir2, "%sGothicJP\\", exe);
    sprintf(g_cmdpath, "%scmd.txt", g_dir2);
    o_DDCreateEx = *(DDCreateEx_t *)IAT(DDCREATEEX); gjp_wr32(IAT(DDCREATEEX), (uint32_t)hk_DDCreateEx);
    o_DICreateEx = *(DICreateEx_t *)IAT(DICREATEEX); gjp_wr32(IAT(DICREATEEX), (uint32_t)hk_DICreateEx);
    gjp_wr32(IAT(CREATEWINDOWEXA), (uint32_t)hk_CreateWindowExA);
    gjp_wr32(IAT(SETWINDOWTEXTA), (uint32_t)hk_SetWindowTextA);
    gjp_wr32(IAT(GETACTIVEWINDOW), (uint32_t)hk_GetActiveWindow);
    gjp_wr32(IAT(GETFOCUS), (uint32_t)hk_GetFocus);
    o_GKey = (GKey_t)gjp_hook(A_GKEY, 7, "\x53\x56\x57\x8b\x7c\x24\x10", hk_GKey);
    gjp_wr32(IAT(SETFOREGROUNDWINDOW), (uint32_t)hk_SetForegroundWindow);
    iat_patch(GetModuleHandleA("mss32.dll"), "KERNEL32.dll", "GetProcAddress", hk_GetProcAddress);
    glog("test hooks installed");
}
#endif
