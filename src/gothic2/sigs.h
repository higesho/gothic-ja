/* 検索式フックのパターン（tools/mksig.py が Steam 版 Gothic2.exe 2.6 の .text から作る。手で直さない）
   pat: 伏せ字付きバイト列、off: 一致位置から目的の位置までの距離
   kind 0: その位置、1: その位置の 4 バイト値（即値のアドレス）、2: その位置の call の行き先 */
#pragma once
typedef struct { const char *name, *pat; int off, kind; } Sig;
enum { S_PRINTCHARS, S_GETFONTX, S_TEXLOAD, S_STR_TIDY, S_STR_ASSIGN, S_PRINTLINE, S_ZSTRING_VT, S_CONEVAL, S_ZCTOR, S_GKEY, S_OGAME, S_COUNT };
#ifdef GJP_SIGS_TABLE
static const Sig g_sigs[S_COUNT] = {
    { "PRINTCHARS", "64 a1 00 00 00 00 6a ff 68 ?? ?? ?? ?? 50 64 89 25 00 00 00 00 83 ec 64 55 56 8b f1", 0, 0 },   /* Steam 007a9b10 */
    { "GETFONTX", "8b 54 24 04 56 8b 72 08 33 c0 85 f6 74 19 8a 16", 0, 0 },   /* Steam 007894f0 */
    { "TEXLOAD", "64 a1 00 00 00 00 8b 4c 24 04 6a ff 68 ?? ?? ?? ?? 50 64 89 25 00 00 00 00 8b 41 0c", 0, 0 },   /* Steam 005f36a0 */
    { "STR_TIDY", "8a 44 24 04 84 c0 56 8b f1 74 23 8b 46 04 85 c0", 0, 0 },   /* Steam 00403280 */
    { "STR_ASSIGN", "53 8b 5c 24 0c 83 fb fd 55 8b e9 76 05 e8 ?? ??", 0, 0 },   /* Steam 00402fc0 */
    { "PRINTLINE", "55 8b ec 83 e4 f8 83 ec 5c 53 8b 5d 08 56 57 8b", 0, 0 },   /* Steam 00693650 */
    { "ZSTRING_VT", "24 0c 5e 5d c7 00 ?? ?? ?? ?? 5b 59 c2 04 00 5f c7 06 ?? ?? ?? ??", 6, 1 },   /* Steam 00401126 */
    { "CONEVAL", "6a ff 68 ?? ?? ?? ?? 64 a1 00 00 00 00 50 64 89 25 00 00 00 00 81 ec 08 04 00 00 53", 0, 0 },   /* Steam 006cc0a0 */
    { "ZCTOR", "8b 44 24 08 53 55 8b e9 8a 08 56 33 f6 88 4d 00", 0, 0 },   /* Steam 0040a110 */
    { "GKEY", "53 56 57 8b 7c 24 10 57 8b f1 e8 ?? ?? ?? ?? 8b d8 85 db 0f", 0, 0 },   /* Steam 00479ff0 */
    { "OGAME", "?? ?? ?? ?? 8b 4e 0c 8b 01 c6 44 24 58 06 ff 50", 0, 1 },   /* Steam 00425329 */
};
#endif
