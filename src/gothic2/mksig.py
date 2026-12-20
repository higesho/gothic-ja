# 検索式フックのパターンを Steam 版 Gothic2.exe（2.6）の .text から作り、src/sigs.h に書く
#   python tools/mksig.py [Gothic2.exe のパス]
# 各パターンは「伏せ字付きバイト列」「一致位置からの距離」「種類」。実行時は DLL が .text を検索して位置を得る。
#   種類 0: 一致位置+距離がその関数
#   種類 1: 一致位置+距離にある 4 バイトの値（命令の即値＝データのアドレス）
#   種類 2: 一致位置+距離にある call（e8 rel32）の行き先
#   伏せる: 再配置表に載る 4 バイト（絶対アドレス）、call/jmp/jcc の rel32
import os, struct, sys
import pefile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
EXE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, '..', 'system', 'Gothic2.exe')

pe = pefile.PE(EXE)
BASE = pe.OPTIONAL_HEADER.ImageBase
for s in pe.sections:
    if s.Name.rstrip(b'\0') == b'.text':
        CVA = BASE + s.VirtualAddress
        CODE = s.get_data()[:s.Misc_VirtualSize]
RELOC = set()
for blk in pe.DIRECTORY_ENTRY_BASERELOC:
    for e in blk.entries:
        if e.type == 3: RELOC.add(BASE + e.rva)

MASKED = bytearray(len(CODE))
for r in RELOC:
    if CVA <= r < CVA + len(CODE) - 3:
        for k in range(4): MASKED[r - CVA + k] = 1
for i in range(len(CODE) - 5):
    b = CODE[i]
    if b in (0xe8, 0xe9):
        t = CVA + i + 5 + struct.unpack_from('<i', CODE, i + 1)[0]
        if CVA <= t < CVA + len(CODE):
            for k in range(1, 5): MASKED[i + k] = 1
    if b == 0x0f and 0x80 <= CODE[i + 1] <= 0x8f and i + 6 <= len(CODE):
        t = CVA + i + 6 + struct.unpack_from('<i', CODE, i + 2)[0]
        if CVA <= t < CVA + len(CODE):
            for k in range(2, 6): MASKED[i + k] = 1

def hits(lo, hi, limit=2):
    pat = CODE[lo:hi]; m = [not MASKED[j] for j in range(lo, hi)]
    k = next((j for j in range(len(m) - 3) if all(m[j:j + 4])), None)
    if k is None: return None
    key = pat[k:k + 4]; out = []; i = CODE.find(key)
    while i >= 0:
        s = i - k
        if s >= 0 and s + len(pat) <= len(CODE) and all(not mm or CODE[s + j] == pat[j] for j, mm in enumerate(m)):
            out.append(s)
            if len(out) >= limit: break
        i = CODE.find(key, i + 1)
    return out

def make(va, pres=(0, 8, 16, 24, 32), minpost=16):
    t = va - CVA
    for post in range(minpost, 129, 4):
        for pre in pres:
            lo, hi = t - pre, t + post
            if lo < 0: continue
            if sum(1 for j in range(lo, hi) if not MASKED[j]) < 10: continue
            if hits(lo, hi) == [lo]:
                s = ' '.join('??' if MASKED[j] else '%02x' % CODE[j] for j in range(lo, hi))
                return s, pre
    return None

def calls_to(target):
    out = []
    for i in range(len(CODE) - 5):
        if CODE[i] == 0xe8 and CVA + i + 5 + struct.unpack_from('<i', CODE, i + 1)[0] == target: out.append(CVA + i)
    return out

def imm_refs(value):
    return sorted(r for r in RELOC if CVA <= r < CVA + len(CODE) - 3 and struct.unpack_from('<I', CODE, r - CVA)[0] == value)

# (名前, Steam 版の位置, 種類)。種類 0 は関数の先頭で探し、見つからなければその関数を呼ぶ call の位置で探す（種類 2）
SIGS = [
    ('PRINTCHARS', 0x7a9b10, 0),   # zCView::PrintChars(int x, int y, const zSTRING&)
    ('GETFONTX',   0x7894f0, 0),   # zCFont::GetFontX(const zSTRING&)
    ('TEXLOAD',    0x5f36a0, 0),   # zCTexture::Load(zSTRING&, int)
    ('STR_TIDY',   0x403280, 0),   # std::string::_Tidy(bool)
    ('STR_ASSIGN', 0x402fc0, 0),   # std::string::assign(const char*, size_t)
    ('PRINTLINE',  0x693650, 0),   # 1 行描画（会話の選択肢など）
    ('ZSTRING_VT', 0x82e6f0, 1),   # zSTRING の vtable
    # テスト用
    ('CONEVAL',    0x6cc0a0, 0),   # コンソール命令の評価
    ('ZCTOR',      0x40a110, 0),   # std::string(const char*, allocator)
    ('GKEY',       0x479ff0, 0),   # キー入力
    # 無くてもよい
    ('OGAME',      0xab0884, 1),   # oCGame* ogame（D3D11 Renderer の文字の拡大率を swimBar の幅から求める）
]

if __name__ == '__main__':
    out = []
    for name, va, kind in SIGS:
        r = None
        if kind == 0:
            r = make(va, (0,))
            if r: s, pre = r; out.append((name, s, pre, 0, va))
            else:
                for site in calls_to(va):
                    r = make(site)
                    if r: s, pre = r; out.append((name, s, pre, 2, site)); break
        else:
            for site in imm_refs(va):
                r = make(site, (0, 2, 3, 6, 8, 12, 16))
                if r: s, pre = r; out.append((name, s, pre, 1, site)); break
        if not r: raise SystemExit('not unique: %s %08x' % (name, va))
        print('%-11s kind=%d site=%08x pre=%2d len=%d' % (name, out[-1][3], out[-1][4], out[-1][2], len(out[-1][1].split())))
    lines = ['    { "%s", "%s", %d, %d },   /* Steam %08x */' % (n, s, pre, k, site) for n, s, pre, k, site in out]
    hdr = ('/* 検索式フックのパターン（tools/mksig.py が Steam 版 Gothic2.exe 2.6 の .text から作る。手で直さない）\n'
           '   pat: 伏せ字付きバイト列、off: 一致位置から目的の位置までの距離\n'
           '   kind 0: その位置、1: その位置の 4 バイト値（即値のアドレス）、2: その位置の call の行き先 */\n'
           '#pragma once\n'
           'typedef struct { const char *name, *pat; int off, kind; } Sig;\n'
           'enum { ' + ', '.join('S_' + e[0] for e in SIGS) + ', S_COUNT };\n'
           '#ifdef GJP_SIGS_TABLE\n'
           'static const Sig g_sigs[S_COUNT] = {\n' + '\n'.join(lines) + '\n};\n'
           '#endif\n')
    d = os.path.join(ROOT, 'src')
    if not os.path.isdir(d): d = os.path.dirname(os.path.abspath(__file__))   # リポジトリでは src/gothic1 に同居
    open(os.path.join(d, 'sigs.h'), 'w', encoding='utf-8', newline='\r\n').write(hdr)
    print(os.path.join(d, 'sigs.h'))
