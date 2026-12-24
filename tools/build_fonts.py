#!/usr/bin/env python3
"""裁剪并改名内嵌字体（SIL OFL 1.1；“Source” 是保留字体名，修改版必须改名）。
用法: build_fonts.py 源字体目录 输出目录   需要 fonttools
  MycoEn*  西文（含弯引号）         —— 英文原文、词头
  MycoZh   西文，略放大、不含弯引号 —— 与中文混排（引号、破折号改用中文字体的全角字形）
  MycoHan  思源宋体 Medium，常用汉字"""
import sys, os
from fontTools.ttLib import TTFont
from fontTools import subset
from fontTools.ttLib.tables._g_l_y_f import Glyph
here = os.path.dirname(os.path.abspath(__file__))
# 各种空格的宽度（几分之一字宽）。字体里缺了它们，Windows 会画出“缺字”方框
SPACES = {0x2002: 2, 0x2003: 1, 0x2004: 3, 0x2005: 4, 0x2006: 6, 0x2007: 2, 0x2008: 4, 0x2009: 5, 0x200a: 10, 0x205f: 4.5, 0x3000: 1}
def blanks(font):
    maps = [t.cmap for t in font['cmap'].tables if t.isUnicode()]
    if 'CFF ' in font:                                                                    # 中文字体：普通空格也指向全角空格的空字形。WPF 用“普通空格”的字形代替特殊空白，没有它就取到 .notdef
        for m in maps: m[0x20] = m[0xa0] = m[0x3000]
        return
    em = font['head'].unitsPerEm
    for u, k in SPACES.items():
        if u in maps[0]: continue
        g = 'uni%04X' % u; font.setGlyphOrder(font.getGlyphOrder() + [g]); font['glyf'][g] = Glyph(); font['hmtx'][g] = (round(em / k), 0)
        for m in maps: m[u] = g
def make(f, to, family, chars, italic=False, scale=1.0):
    font = TTFont(os.path.join(src, f)); o = subset.Options(); o.layout_features = ['kern', 'liga', 'ccmp', 'locl', 'mark', 'mkmk']; o.hinting = False; o.desubroutinize = False; o.notdef_outline = True; o.name_IDs = []
    s = subset.Subsetter(o); s.populate(unicodes=[ord(c) for c in chars]); s.subset(font)
    n = font['name']; n.names = []; sub = 'Italic' if italic else 'Regular'
    for i, v in {0: 'Copyright Adobe. Modified subset. SIL Open Font License 1.1.', 1: family, 2: sub, 3: family + sub + '2', 4: family + ' ' + sub, 5: 'Version 2.0', 6: family.replace(' ', '') + '-' + sub, 13: 'SIL Open Font License, Version 1.1', 14: 'https://openfontlicense.org'}.items(): n.setName(v, i, 3, 1, 0x409)
    font['OS/2'].usWeightClass = 400; font['OS/2'].fsSelection = 1 if italic else 64; font['head'].macStyle = 2 if italic else 0
    if 'CFF ' in font: c = font['CFF '].cff; c.fontNames = [family.replace(' ', '') + '-' + sub]
    if scale != 1: font['head'].unitsPerEm = int(font['head'].unitsPerEm / scale)          # 中文用：放大
    blanks(font)
    font.save(os.path.join(out, to)); print(to, os.path.getsize(os.path.join(out, to)), len(font.getBestCmap()))
src, out = sys.argv[1], sys.argv[2]
rng = lambda *r: ''.join(chr(c) for a, b in r for c in range(a, b + 1))
en = rng((0x20, 0x7e), (0xa0, 0x17f), (0x2c0, 0x2dd), (0x370, 0x3ff), (0x1e00, 0x1eff), (0x2010, 0x2044), (0x2070, 0x209f), (0x2190, 0x2193), (0x2200, 0x22ff)) + '™№'
zh = ''.join(c for c in en if c not in '‘’“”…—·')
make('SourceSerif4-Regular.ttf', 'en.ttf', 'Myco En', en); make('SourceSerif4-It.ttf', 'en-i.ttf', 'Myco En', en, True)
make('SourceSerif4Display-Regular.ttf', 'enD.ttf', 'Myco Display', en); make('SourceSerif4Display-It.ttf', 'enD-i.ttf', 'Myco Display', en, True)
make('SourceSerif4-Regular.ttf', 'zh.ttf', 'Myco Zh', zh, scale=1.09); make('SourceSerif4-It.ttf', 'zh-i.ttf', 'Myco Zh', zh, True, 1.09)
han = set(rng((0x3000, 0x303f), (0xff00, 0xffef)) + '‘’“”…—·①②③④⑤⑥⑦⑧⑨⑩℃％‰±×÷°→←')
for a in range(0xb0, 0xf8):
    for b in range(0xa1, 0xff):
        try: han.add(bytes([a, b]).decode('gb2312'))
        except UnicodeDecodeError: pass
for f in sys.argv[3:] + [here + '/../data/terms.txt']: han |= {c for c in open(f, encoding='utf-8', errors='ignore').read() if '\u4e00' <= c <= '\u9fff'}
make('han.otf', 'han.otf', 'Myco Han', ''.join(sorted(han)))
