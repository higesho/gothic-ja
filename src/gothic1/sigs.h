/* 検索式フックのパターン（tools/mksig.py が Steam 版 GothicMod.exe 1.08k_mod の .text から作る。手で直さない）
   pat: 伏せ字付きバイト列、off: 一致位置から目的の位置までの距離
   kind 0: その位置、1: その位置の 4 バイト値（即値のアドレス）、2: その位置の call の行き先 */
#pragma once
typedef struct { const char *name, *pat; int off, kind; } Sig;
enum { S_PRINTCHARS, S_GETFONTX, S_TEXLOAD, S_STR_TIDY, S_STR_ASSIGN, S_PRINTLINE, S_ZSTRING_VT, S_CONEVAL, S_ZCTOR, S_GKEY, S_OGAME, S_COUNT };
#ifdef GJP_SIGS_TABLE
static const Sig g_sigs[S_COUNT] = {
    { "PRINTCHARS", "64 a1 00 00 00 00 6a ff 68 ?? ?? ?? ?? 50 64 89 25 00 00 00 00 83 ec 60 55 56 8b f1 8b 46 60 33", 0, 0 },   /* Steam 006fff80 */
    { "GETFONTX", "8b 54 24 04 56 8b 72 08 33 c0 85 f6 74 19 8a 16", 0, 0 },   /* Steam 006e0210 */
    { "TEXLOAD", "64 a1 00 00 00 00 8b 4c 24 04 6a ff 68 ?? ?? ?? ?? 50 64 89 25 00 00 00 00 8b 41 0c", 0, 0 },   /* Steam 005c8af0 */
    { "STR_TIDY", "8a 44 24 04 84 c0 56 8b f1 74 23 8b 46 04 85 c0", 0, 0 },   /* Steam 004032d0 */
    { "STR_ASSIGN", "53 8b 5c 24 0c 83 fb fd 55 8b e9 76 05 e8 ?? ??", 0, 0 },   /* Steam 00403010 */
    { "PRINTLINE", "55 8b ec 83 e4 f8 83 ec 54 53 56 8b f1 8b 4d 08", 0, 0 },   /* Steam 00756b20 */
    { "ZSTRING_VT", "c3 56 8b f1 c7 06 ?? ?? ?? ?? 8b 46 08 85 c0 74 1c 8a 48 ff 48 84", 6, 1 },   /* Steam 00401265 */
    { "CONEVAL", "6a ff 68 ?? ?? ?? ?? 64 a1 00 00 00 00 50 64 89 25 00 00 00 00 81 ec 90 02 00 00 53", 0, 0 },   /* Steam 00641420 */
    { "ZCTOR", "8b 44 24 08 53 55 8b e9 8a 08 56 33 f6 88 4d 00", 0, 0 },   /* Steam 00409db0 */
    { "GKEY", "53 56 57 8b 7c 24 10 57 8b f1 e8 ?? ?? ?? ?? 8b d8 85 db 0f", 0, 0 },   /* Steam 00473220 */
    { "OGAME", "04 89 7b 0c 89 3d ?? ?? ?? ?? e8 ?? ?? ?? ?? e8 ?? ?? ?? ?? 8b 0d", 6, 1 },   /* Steam 00424a31 */
};
#endif
