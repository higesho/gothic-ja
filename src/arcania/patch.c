/* 実行ファイルのコードを検索式で探して直す: 和文の禁則つき折り返しと、起動時に字幕を「入」にする処理。見つからなければ何もしない */
#include "arcjp.h"
#include <string.h>
static uint8_t *g_t, *g_te, *g_b, *g_be;
/* 語の区切り: 原作は空白・改行・ハイフンだけで行を折る。和文は 1 字ごとに折れるようにし、行頭・行末に来てはいけない字は離さない */
static int wide(wchar_t c) { return c >= 0x2e80 || (c >= 0x2010 && c <= 0x2027 && c != 0x2019) || (c >= 0x2190 && c <= 0x27ff); }
static int __cdecl brk(const wchar_t *s, int i)
{
    static const wchar_t head[] = L"、。，．・：；？！ー－―…‥」』）】〉》〕］｝”’ゝゞヽヾ々〜～％ぁぃぅぇぉっゃゅょゎゕゖァィゥェォッャュョヮヵヶ,.!?:;)]}%", tail[] = L"「『（【〈《〔［｛“‘([{";
    wchar_t c = s[i], n = s[i + 1]; if (c == '-') return 1;
    if (!n || n == ' ' || n == '\r' || n == '\n' || (n == '\\' && s[i + 2] == 'n')) return 0;
    if (!wide(c) && !wide(n)) return 0;
    return !(wcschr(head, n) || wcschr(tail, c));
}
static __declspec(naked) void t_brk(void)       /* cmp ecx,'-' / jne の 5 バイトを置き換える。折らないときは戻り先を jne の飛び先（+0x0b）にする */
{
    __asm {
        mov eax, [ebp - 0x18]
        push eax
        mov eax, [ebp + 0x14]
        push eax
        call brk
        add esp, 8
        test eax, eax
        jnz done
        add dword ptr [esp], 0x0b
    done:
        ret
    }
}
typedef int(__fastcall *Load)(void *, void *, void *, void *, void *, void *); typedef int(__fastcall *Set)(void *, void *, int, int);
static Load o_load; static Set o_set;
static int __fastcall h_load(void *t, void *x, void *a, void *b, void *c, void *d) { int r = o_load(t, x, a, b, c, d); if (t) o_set(t, 0, 6, 1); return r; }   /* 6 = subtitles */
static void put(uint8_t *a, const void *p, int n) { DWORD o; VirtualProtect(a, n, PAGE_EXECUTE_READWRITE, &o); memcpy(a, p, n); VirtualProtect(a, n, o, &o); FlushInstructionCache(GetCurrentProcess(), a, n); }
static void call(uint8_t *a, void *f) { uint8_t c[5]; c[0] = 0xe8; *(int32_t *)(c + 1) = (int32_t)((uint8_t *)f - (a + 5)); put(a, c, 5); }
static uint8_t *dest(uint8_t *a) { return a + 5 + *(int32_t *)(a + 1); }
/* 検索式: 16 進 2 桁、?? は何でもよい */
static uint8_t *scan(uint8_t *a, uint8_t *e, const char *sig)
{
    int v[64], n = 0; const char *s; 
    for (s = sig; *s && n < 64;) { if (*s == ' ') { s++; continue; } if (*s == '?') v[n++] = -1; else { int h = 0, k; for (k = 0; k < 2; k++) h = h * 16 + (s[k] <= '9' ? s[k] - '0' : s[k] - 'A' + 10); v[n++] = h; } s += 2; }
    for (; a + n <= e; a++) { int i; for (i = 0; i < n && (v[i] < 0 || a[i] == v[i]); i++); if (i == n) return a; }
    return 0;
}
static int wrap(void)
{
    uint8_t *a = g_t; int n = 0;
    while ((a = scan(a, g_te, "0F B7 4D ?? 83 F9 2D 75 0B 8B 55 E8 83 C2 01 89 55 E8"))) { uint8_t *f = a - 0x90; if (f > g_t && (scan(f, a, "8B 4D 14 66 8B 14 41") || scan(f, a, "8B 45 14 66 8B 0C 50") || scan(f, a, "8B 55 14 66 8B 04 4A"))) { call(a + 4, t_brk); n++; } a += 9; }
    return n;
}
static int subs(void)
{
    static const char nm[] = "GameSoundSettings.xml"; uint8_t *s, *a, *c, *d, *f, *x, one = 1;
    for (s = g_b; s < g_be - sizeof nm; s++) if (*s == 'G' && !memcmp(s, nm, sizeof nm)) break; if (s >= g_be - sizeof nm) return 0;
    for (a = g_t; a < g_te - 5; a++) {
        if (*a != 0x68 || *(uint8_t **)(a + 1) != s) continue;
        c = scan(a, a + 0xc0, "52 E8 ?? ?? ?? ?? EB 07 8B CB E8"); if (!c) continue;        /* 読み込み; jmp; 既定値 */
        d = dest(c + 10); if (d < g_t || d > g_te - 0x300) return 0;
        x = scan(d, d + 0x280, "6A 00 6A 06 8B CF C7 44 24 ?? 06 00 00 00 E8 ?? ?? ?? ?? 3C 01 74 1B"); if (!x) return 0;
        f = dest(x + 14); if (f < g_t || f > g_te) return 0;
        o_set = (Set)f; o_load = (Load)dest(c + 1); put(x + 1, &one, 1); f = scan(x + 20, x + 0x40, "6A 00 8B F8 E8"); if (f) put(f + 1, &one, 1);
        call(c + 1, (void *)h_load); return 1;
    }
    return 0;
}
void patch_init(void)
{
    IMAGE_NT_HEADERS *nt; IMAGE_SECTION_HEADER *s; int w, u; g_b = (uint8_t *)GetModuleHandleA(0); nt = (IMAGE_NT_HEADERS *)(g_b + ((IMAGE_DOS_HEADER *)g_b)->e_lfanew); s = IMAGE_FIRST_SECTION(nt);
    g_t = g_b + s->VirtualAddress; g_te = g_t + s->Misc.VirtualSize; g_be = s[1].VirtualAddress ? g_b + s[1].VirtualAddress + s[1].Misc.VirtualSize : g_te;
    w = wrap(); u = subs(); glog("wrap %d subtitles %d", w, u); (void)w; (void)u;
}
