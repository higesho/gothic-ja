/* VDFS フック：訳入りのスクリプト・会話・グリフ画像を仮想ファイルとして渡す */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "gjp.h"

typedef long (__cdecl *fopen_t)(const char *, long);
typedef long (__cdecl *fclose_t)(long);
typedef long (__cdecl *fread_t)(long, char *, long);
typedef long (__cdecl *fseek_t)(long, long);
typedef long (__cdecl *ftell_t)(long);
typedef long (__cdecl *fsize_t)(long);
typedef long (__cdecl *fexists_t)(const char *, long);
typedef long (__cdecl *search_t)(const char *, char *);

static fopen_t o_fopen; static fclose_t o_fclose; static fread_t o_fread;
static fseek_t o_fseek; static ftell_t o_ftell; static fsize_t o_fsize;
static fexists_t o_fexists; static search_t o_search;

#define VH_BASE 0x7E000000
#define NVF 64
typedef struct { uint8_t *data; int n, pos, used; } VFile;
static VFile g_vf[NVF];
static CRITICAL_SECTION g_cs;

typedef struct { char name[64]; uint8_t *data; int n; } Cache;
static Cache g_cache[16];
static int g_ncache;

static const char *base_upper(const char *name, char *out, int cap)
{
    const char *b = name, *p;
    for (p = name; *p; p++) if (*p == '\\' || *p == '/') b = p + 1;
    strncpy(out, b, cap - 1); out[cap - 1] = 0; _strupr(out);
    return out;
}

static uint8_t *real_read(const char *name, long flags, int *n)
{
    long h = o_fopen(name, flags), sz, got;
    uint8_t *b;
    if (h <= 0 && h != 0) return 0;
    if (h == -1) return 0;
    sz = o_fsize(h);
    if (sz <= 0) { o_fclose(h); return 0; }
    b = (uint8_t *)malloc(sz + 1);
    got = o_fread(h, (char *)b, sz);
    o_fclose(h);
    if (got != sz) { glog("real_read %s: %ld/%ld", name, got, sz); }
    b[sz] = 0;
    *n = sz;
    return b;
}

/* ---- DAT（zCParser）の文字列定数を置き換える ---- */
static uint8_t *xform_dat(const uint8_t *d, int n, int *on)
{
    int cap = n * 2 + (1 << 20), o = 0, p, i, cnt, rep = 0;
    uint8_t *out = (uint8_t *)malloc(cap);
#define NEED(k) do { if (o + (k) > cap) { cap = (o + (k)) * 2; out = (uint8_t *)realloc(out, cap); } } while (0)
#define COPY(src, k) do { NEED(k); memcpy(out + o, (src), (k)); o += (k); } while (0)
    p = 0;
    COPY(d, 5); cnt = *(int *)(d + 1); p = 5;
    COPY(d + p, cnt * 4); p += cnt * 4;
    for (i = 0; i < cnt && p < n; i++) {
        uint32_t named = *(uint32_t *)(d + p), bits;
        const char *nm = ""; int nml = 0;
        int count, type, flags, k, skip = 0;
        COPY(d + p, 4); p += 4;
        if (named) {
            const uint8_t *e = (const uint8_t *)memchr(d + p, '\n', n - p);
            nm = (const char *)(d + p); nml = (int)(e - (d + p));
            COPY(d + p, nml + 1); p += nml + 1;
        }
        bits = *(uint32_t *)(d + p + 4);
        COPY(d + p, 28); p += 28;
        count = bits & 0xfff; type = (bits >> 12) & 0xf; flags = (bits >> 16) & 0x3f;
        if (nml && nml < 128) {
            char up[128]; memcpy(up, nm, nml); up[nml] = 0; _strupr(up);
            if (map_get(&g_skip, up, nml)) skip = 1;
        }
        if (!(flags & 4)) {
            if (type == 1 || type == 2) { COPY(d + p, 4 * count); p += 4 * count; }
            else if (type == 3) {
                for (k = 0; k < count; k++) {
                    const uint8_t *e = (const uint8_t *)memchr(d + p, '\n', n - p);
                    int len = (int)(e - (d + p));
                    const char *v = (!skip && (flags & 1) && len) ? map_get(&g_script, (const char *)(d + p), len) : 0;
                    if (v) { int vl = (int)strlen(v); COPY(v, vl); NEED(1); out[o++] = '\n'; rep++; }
                    else COPY(d + p, len + 1);
                    p += len + 1;
                }
            } else if (type >= 4 && type <= 7) { COPY(d + p, 4); p += 4; }
        }
        COPY(d + p, 4); p += 4;    /* parent */
    }
    COPY(d + p, n - p);            /* バイトコード */
    *on = o;
    glog("dat: %d symbols, %d strings replaced, %d -> %d bytes", cnt, rep, n, o);
    return out;
#undef NEED
#undef COPY
}

/* ---- OU.CSL（ASCII 書庫）の text= 行を置き換える ---- */
static uint8_t *xform_csl(const uint8_t *d, int n, int *on)
{
    int cap = n * 2 + (1 << 20), o = 0, p = 0, rep = 0;
    uint8_t *out = (uint8_t *)malloc(cap);
    char blk[256] = "";
    while (p < n) {
        const uint8_t *e = (const uint8_t *)memchr(d + p, '\n', n - p);
        int len = e ? (int)(e - (d + p)) + 1 : n - p;
        const char *line = (const char *)(d + p);
        const char *q;
        int i = 0;
        while (i < len && (line[i] == '\t' || line[i] == ' ')) i++;
        if (o + len * 4 + 1024 > cap) { cap = (o + len * 4 + 1024) * 2; out = (uint8_t *)realloc(out, cap); }
        if (!strncmp(line + i, "blockName=string:", 17)) {
            int bl = 0; q = line + i + 17;
            while (q + bl < line + len && q[bl] != '\r' && q[bl] != '\n' && bl < 255) bl++;
            memcpy(blk, q, bl); blk[bl] = 0; _strupr(blk);
            memcpy(out + o, line, len); o += len;
        } else if (!strncmp(line + i, "text=string:", 12)) {
            const char *v = map_get(&g_ou, blk, (int)strlen(blk));
            if (v) {
                int vl = (int)strlen(v);
                memcpy(out + o, line, i + 12); o += i + 12;
                if (o + vl + 4 > cap) { cap = (o + vl + 4) * 2; out = (uint8_t *)realloc(out, cap); }
                memcpy(out + o, v, vl); o += vl;
                if (len >= 2 && line[len - 2] == '\r') out[o++] = '\r';
                if (line[len - 1] == '\n') out[o++] = '\n';
                rep++;
            } else { memcpy(out + o, line, len); o += len; }
        } else { memcpy(out + o, line, len); o += len; }
        p += len;
    }
    *on = o;
    glog("csl: %d texts replaced, %d -> %d bytes", rep, n, o);
    return out;
}

static Cache *cache_get(const char *key)
{
    int i;
    for (i = 0; i < g_ncache; i++) if (!strcmp(g_cache[i].name, key)) return &g_cache[i];
    return 0;
}
static Cache *cache_add(const char *key, uint8_t *d, int n)
{
    Cache *c = &g_cache[g_ncache < 16 ? g_ncache++ : 15];
    strncpy(c->name, key, 63); c->data = d; c->n = n;
    return c;
}

static long vf_open(uint8_t *d, int n)
{
    int i;
    EnterCriticalSection(&g_cs);
    for (i = 0; i < NVF; i++) if (!g_vf[i].used) {
        g_vf[i].used = 1; g_vf[i].data = d; g_vf[i].n = n; g_vf[i].pos = 0;
        LeaveCriticalSection(&g_cs);
        return VH_BASE + i;
    }
    LeaveCriticalSection(&g_cs);
    return -1;
}
#define ISVF(h) ((h) >= VH_BASE && (h) < VH_BASE + NVF && g_vf[(h) - VH_BASE].used)

static int is_page(const char *b) { return !strncmp(b, "GJP", 3) && strstr(b, "-C.TEX"); }

static long __cdecl hk_fopen(const char *name, long flags)
{
    char b[128]; Cache *c;
    if (!name) return o_fopen(name, flags);
    base_upper(name, b, sizeof b);
#ifdef GJP_TEST
    glog("fopen %s %lx", name, flags);
#endif
    if (!strcmp(b, "GOTHIC.DAT") || !strcmp(b, "MENU.DAT")) {
        if (!(c = cache_get(b))) {
            int n, on; uint8_t *d = real_read(name, flags, &n);
            if (!d) return o_fopen(name, flags);
            { uint8_t *x = xform_dat(d, n, &on); c = cache_add(b, x, on); }
            free(d);
        }
        return vf_open(c->data, c->n);
    }
    if (!strcmp(b, "OU.BIN") && g_ou.count) {
        if (!(c = cache_get(b))) {
            char csl[MAX_PATH]; int n, on; uint8_t *d; char *dot;
            strncpy(csl, name, MAX_PATH - 1); csl[MAX_PATH - 1] = 0;
            dot = strrchr(csl, '.'); if (!dot) return o_fopen(name, flags);
            strcpy(dot, (dot[1] == 'b') ? ".csl" : ".CSL");
            d = real_read(csl, flags, &n);
            if (!d) { glog("no %s", csl); return o_fopen(name, flags); }
            { uint8_t *x = xform_csl(d, n, &on); c = cache_add(b, x, on); }
            free(d);
        }
        return vf_open(c->data, c->n);
    }
    if (is_page(b)) {
        uint8_t *d; int n;
        if (font_page_file(b, &d, &n)) return vf_open(d, n);
    }
    return o_fopen(name, flags);
}
static long __cdecl hk_fclose(long h)
{
    if (ISVF(h)) { g_vf[h - VH_BASE].used = 0; return 0; }
    return o_fclose(h);
}
static long __cdecl hk_fread(long h, char *buf, long n)
{
    if (ISVF(h)) {
        VFile *f = &g_vf[h - VH_BASE];
        long k = f->n - f->pos; if (k > n) k = n; if (k < 0) k = 0;
        memcpy(buf, f->data + f->pos, k); f->pos += k;
        return k;
    }
    return o_fread(h, buf, n);
}
static long __cdecl hk_fseek(long h, long pos)
{
    if (ISVF(h)) { VFile *f = &g_vf[h - VH_BASE]; f->pos = pos < 0 ? 0 : (pos > f->n ? f->n : pos); return 0; }
    return o_fseek(h, pos);
}
static long __cdecl hk_ftell(long h)
{
    if (ISVF(h)) return g_vf[h - VH_BASE].pos;
    return o_ftell(h);
}
static long __cdecl hk_fsize(long h)
{
    if (ISVF(h)) return g_vf[h - VH_BASE].n;
    return o_fsize(h);
}
static long __cdecl hk_fexists(const char *name, long flags)
{
    char b[128];
    if (name) {
        base_upper(name, b, sizeof b);
        if (is_page(b)) return 1;
    }
    {
        long r = o_fexists(name, flags);
#ifdef GJP_TEST
        glog("fexists %s %lx -> %lx", name ? name : "(null)", flags, r);
#endif
        return r;
    }
}
static long __cdecl hk_search(const char *name, char *full)
{
    char b[128];
    if (name) {
        base_upper(name, b, sizeof b);
        if (is_page(b)) {
            sprintf(full, "\\_WORK\\DATA\\TEXTURES\\_COMPILED\\%s", b);
            return 1;
        }
    }
    {
        long r = o_search(name, full);
#ifdef GJP_TEST
        glog("search %s -> %ld %s", name ? name : "(null)", r, r ? full : "");
#endif
        return r;
    }
}

static void *iat(uint32_t a, void *fn)
{
    void *old = *(void **)a;
    gjp_wr32(a, (uint32_t)fn);
    return old;
}

void vdf_install(void)
{
    InitializeCriticalSection(&g_cs);
    o_fopen = (fopen_t)iat(IAT(FOPEN), hk_fopen);
    o_fclose = (fclose_t)iat(IAT(FCLOSE), hk_fclose);
    o_fread = (fread_t)iat(IAT(FREAD), hk_fread);
    o_fseek = (fseek_t)iat(IAT(FSEEK), hk_fseek);
    o_ftell = (ftell_t)iat(IAT(FTELL), hk_ftell);
    o_fsize = (fsize_t)iat(IAT(FFILESIZE), hk_fsize);
    o_fexists = (fexists_t)iat(IAT(FEXISTS), hk_fexists);
    o_search = (search_t)iat(IAT(SEARCHFILE), hk_search);
    glog("vdf hooked (fopen %p)", o_fopen);
}
