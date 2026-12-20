/* ムービー字幕（Forsaken Gods の G3_Intro / G3_EndGame にはナレーションと台詞がある）
 *  Engine.dll の IAT で BinkOpen / BinkClose をフックし、開いた動画の名前と HBINK を覚える。
 *  Present の直前に、HBINK のフレーム番号から求めた時刻で Gothic3FG_JP\movies.tsv の字幕を描く。
 *  movies.tsv: 動画名<TAB>開始秒<TAB>終了秒<TAB>字幕（UTF-8、\n で改行）
 *              band<TAB>動画名<TAB>開始秒<TAB>終了秒<TAB>上端%<TAB>下端%（英語の焼き込み字幕を隠す黒帯）
 */
#define COBJMACROS
#include <windows.h>
#include <d3d9.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "g3jp.h"
#include "minhook/include/MinHook.h"

/* ---- ID3DXFont の最小定義 ---- */
typedef struct XFont XFont;
typedef struct {
    HRESULT(WINAPI *QueryInterface)(XFont *, REFIID, void **);
    ULONG(WINAPI *AddRef)(XFont *);
    ULONG(WINAPI *Release)(XFont *);
    void *GetDevice, *GetDescA, *GetDescW, *GetTextMetricsA, *GetTextMetricsW, *GetDC, *GetGlyphData,
         *PreloadCharacters, *PreloadGlyphs, *PreloadTextA, *PreloadTextW, *DrawTextA;
    INT(WINAPI *DrawTextW)(XFont *, void *sprite, LPCWSTR s, INT n, RECT *r, DWORD fmt, DWORD color);
    HRESULT(WINAPI *OnLostDevice)(XFont *);
    HRESULT(WINAPI *OnResetDevice)(XFont *);
} XFontVtbl;
struct XFont { const XFontVtbl *v; };

/* HBINK の先頭（binkw32 1.x）: Width, Height, Frames, FrameNum, LastFrameNum, FrameRate, FrameRateDiv */
typedef struct { UINT Width, Height, Frames, FrameNum, LastFrameNum, FrameRate, FrameRateDiv; } BinkHead;

#define MAXCUE 256
typedef struct { char mv[32]; float st, en; WCHAR *s; } Cue;
static Cue g_cue[MAXCUE];
static int g_ncue;
#define MAXBAND 64
typedef struct { char mv[32]; float st, en; int y0, y1; } Band;
static Band g_band[MAXBAND];
static int g_nband;
static BinkHead *volatile g_bink;
static char g_mv[32];
static XFont *g_xf;
static int g_xf_h;

static void load_cues(void)
{
    char p[MAX_PATH]; int n; char *b, *s;
    sprintf(p, "%smovies.tsv", g_dir);
    b = (char *)read_all(p, &n);
    if (!b) return;
    s = b; if ((uint8_t)s[0] == 0xEF) s += 3;
    while (*s && g_ncue < MAXCUE) {
        char *e = s + strcspn(s, "\n"), *nx = *e ? e + 1 : e;
        char mv[64], txt[2048]; float a, z;
        if (e > s && e[-1] == '\r') e[-1] = 0;
        *e = 0;
        int y0, y1;
        if (!strncmp(s, "band\t", 5)) {
            if (g_nband < MAXBAND && sscanf(s + 5, "%63[^\t]\t%f\t%f\t%d\t%d", mv, &a, &z, &y0, &y1) == 5) {
                Band *bd = &g_band[g_nband++];
                lstrcpynA(bd->mv, mv, sizeof bd->mv); bd->st = a; bd->en = z; bd->y0 = y0; bd->y1 = y1;
            }
        } else if (s[0] != '#' && sscanf(s, "%63[^\t]\t%f\t%f\t%2047[^\n]", mv, &a, &z, txt) == 4) {
            Cue *c = &g_cue[g_ncue++];
            char *q, *w;
            /* 文字どおりの \n を改行に */
            for (q = w = txt; *q; q++) {
                if (q[0] == '\\' && q[1] == 'n') { *w++ = '\n'; q++; } else *w++ = *q;
            }
            *w = 0;
            lstrcpynA(c->mv, mv, sizeof c->mv); c->st = a; c->en = z;
            n = MultiByteToWideChar(CP_UTF8, 0, txt, -1, 0, 0);
            c->s = (WCHAR *)malloc(n * 2);
            MultiByteToWideChar(CP_UTF8, 0, txt, -1, c->s, n);
        }
        s = nx;
    }
    free(b);
    glog("movies.tsv: %d cues, %d bands", g_ncue, g_nband);
}

/* ---- Bink ---- */
typedef void *(WINAPI *BinkOpen_t)(const char *, UINT);
typedef void(WINAPI *BinkClose_t)(void *);
static BinkOpen_t o_BinkOpen;
static BinkClose_t o_BinkClose;

static void *WINAPI h_BinkOpen(const char *name, UINT fl)
{
    void *h = o_BinkOpen(name, fl);
    if (h && name) {
        const char *b = strrchr(name, '\\'), *b2 = strrchr(name, '/'), *dot;
        int i, n;
        if (b2 > b) b = b2;
        b = b ? b + 1 : name;
        dot = strrchr(b, '.');
        n = dot ? (int)(dot - b) : (int)strlen(b);
        if (n > 31) n = 31;
        memcpy(g_mv, b, n); g_mv[n] = 0;
        for (i = 0; i < g_ncue && _stricmp(g_cue[i].mv, g_mv); i++) ;
        g_bink = i < g_ncue ? (BinkHead *)h : 0;
        glog("BinkOpen %s -> %p (%ux%u %u frames %u/%u) subs=%d", name, h,
             ((BinkHead *)h)->Width, ((BinkHead *)h)->Height, ((BinkHead *)h)->Frames,
             ((BinkHead *)h)->FrameRate, ((BinkHead *)h)->FrameRateDiv, g_bink != 0);
    }
    return h;
}

static void WINAPI h_BinkClose(void *h)
{
    if (h == g_bink) g_bink = 0;
    o_BinkClose(h);
}

void movsub_skip(void) {}

/* 字幕のフォント: D3DXCreateFontW（g3jp.c が持つ本物）で作る */
typedef HRESULT(WINAPI *CF_t)(void *, INT, UINT, UINT, UINT, BOOL, DWORD, DWORD, DWORD, DWORD, LPCWSTR, void **);
extern CF_t g_realCreateFontW;

void movsub_present(void *dv)
{
    IDirect3DDevice9 *d = (IDirect3DDevice9 *)dv;
    BinkHead *bk = g_bink;
    IDirect3DSurface9 *bb = 0; D3DSURFACE_DESC desc;
    const WCHAR *s = 0; int i, W, H; float t;
    if (!bk || !bk->FrameRate) return;
    t = (float)(bk->FrameNum ? bk->FrameNum - 1 : 0) * (float)bk->FrameRateDiv / (float)bk->FrameRate;
    for (i = 0; i < g_ncue; i++)
        if (t >= g_cue[i].st && t < g_cue[i].en && !_stricmp(g_cue[i].mv, g_mv)) { s = g_cue[i].s; break; }
    if (FAILED(IDirect3DDevice9_GetBackBuffer(d, 0, 0, D3DBACKBUFFER_TYPE_MONO, &bb))) return;
    IDirect3DSurface9_GetDesc(bb, &desc);
    IDirect3DSurface9_Release(bb);
    W = desc.Width; H = desc.Height;
    {   /* 動画に焼き込まれた英語字幕（画面下 85〜94%）を、字幕付きの動画のあいだずっと黒い帯で隠す */
        D3DRECT band = { 0, H * 83 / 100, W, H * 97 / 100 };
        IDirect3DDevice9_Clear(d, 1, &band, D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
        /* 画面の上などに出る英語字幕は band 行の時間と位置で隠す */
        for (i = 0; i < g_nband; i++)
            if (t >= g_band[i].st && t < g_band[i].en && !_stricmp(g_band[i].mv, g_mv)) {
                D3DRECT b2 = { 0, H * g_band[i].y0 / 100, W, H * g_band[i].y1 / 100 };
                IDirect3DDevice9_Clear(d, 1, &b2, D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
            }
    }
    if (!s) return;
    {
        int fh = H / 24;
        if (fh < 16) fh = 16;
        if (g_xf && g_xf_h != fh) { g_xf->v->Release(g_xf); g_xf = 0; }
        if (!g_xf) {
            if (!g_realCreateFontW || FAILED(g_realCreateFontW(d, fh, 0, FW_BOLD, 1, FALSE, SHIFTJIS_CHARSET, OUT_DEFAULT_PRECIS,
                                 ANTIALIASED_QUALITY, DEFAULT_PITCH, g_face, (void **)&g_xf))) { g_xf = 0; return; }
            g_xf_h = fh;
        }
    }
    if (SUCCEEDED(IDirect3DDevice9_BeginScene(d))) {
        static const int off[8][2] = { {-2,0},{2,0},{0,-2},{0,2},{-2,-2},{2,-2},{-2,2},{2,2} };
        RECT r0 = { W / 12, H * 84 / 100, W - W / 12, H * 97 / 100 }, r;
        DWORD fmt = DT_CENTER | DT_WORDBREAK | DT_NOCLIP;
        for (i = 0; i < 8; i++) {
            r = r0; OffsetRect(&r, off[i][0], off[i][1]);
            g_xf->v->DrawTextW(g_xf, 0, s, -1, &r, fmt, 0xff000000);
        }
        r = r0;
        g_xf->v->DrawTextW(g_xf, 0, s, -1, &r, fmt, 0xfff0f0f0);
        IDirect3DDevice9_EndScene(d);
    }
}

/* ---- Reset でフォントを作り直す ---- */
typedef HRESULT(WINAPI *Reset_t)(IDirect3DDevice9 *, D3DPRESENT_PARAMETERS *);
static Reset_t o_Reset;
static HRESULT WINAPI h_Reset(IDirect3DDevice9 *d, D3DPRESENT_PARAMETERS *pp)
{
    HRESULT r;
    if (g_xf) g_xf->v->OnLostDevice(g_xf);
    r = o_Reset(d, pp);
    if (g_xf && SUCCEEDED(r)) g_xf->v->OnResetDevice(g_xf);
    return r;
}

void movsub_on_device(void *dev)
{
    void **vt = *(void ***)dev;
    static int done;
    if (done) return;
    done = 1;
    if (MH_CreateHook(vt[16], h_Reset, (void **)&o_Reset) == MH_OK) MH_EnableHook(vt[16]);
}

void movsub_init(void)
{
    HMODULE en = GetModuleHandleA("Engine.dll");
    load_cues();
    iat_hook(en, "binkw32.dll", "_BinkOpen@8", h_BinkOpen, (void **)&o_BinkOpen);
    iat_hook(en, "binkw32.dll", "_BinkClose@4", h_BinkClose, (void **)&o_BinkClose);
}
