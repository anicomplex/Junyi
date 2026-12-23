#!/usr/bin/env python3
"""由 ECDICT 的 ecdict.csv 生成 dict.bin（内存映射只读词典）。用法: build_dict.py ecdict.csv dict.bin
布局(小端): 'MYCD0001' u32:nEntry nPhrase  u32:off entOff,ent,phOff,ph
 entOff[n]  各词条在 ent 中的偏移（按小写英文排序）
 ent: word\\0 phonetic\\0 translation\\0 definition\\0 exchange\\0 tag\\0 rank(u32)
 phOff[m]   各中文短语在 ph 中的偏移（按 UTF-8 排序）;  ph: 短语\\0 u8:k u32[k] 词条序号"""
import csv, re, struct, sys, collections
csv.field_size_limit(1 << 30)
fold = lambda b: bytes(c + 32 if 65 <= c <= 90 else c for c in b)
clean = lambda t: '\n'.join(x.strip() for x in t.replace('\\r', '').replace('\\n', '\n').replace('\0', '').replace('\r', '').split('\n') if x.strip())
best = {}
for r in csv.DictReader(open(sys.argv[1], encoding='utf-8')):
    w = r['word'].strip(); t = clean(r['translation'])
    if not w or not (t or r['definition']) or len(w.encode()) > 120: continue
    ranks = [int(x) for x in (r['bnc'], r['frq']) if x and x != '0']
    rank = min(ranks) if ranks else 0
    df = clean(r['definition'])
    e = (w, r['phonetic'].strip(), t, df if len(df) < 1500 else df[:1500] + '…', r['exchange'].strip(), r['tag'].strip(), rank)
    best[(fold(w.encode()), w)] = e
items = sorted(best.items(), key=lambda x: (x[0][0], -bool(x[1][6]), x[0][1]))
ent = bytearray(); off = []; ph = collections.defaultdict(list)
han = re.compile(r'^[\u4e00-\u9fff]{2,12}$')
for i, (_, e) in enumerate(items):
    off.append(len(ent))
    for f in e[:6]: ent += f.encode() + b'\0'
    ent += struct.pack('<I', e[6])
    net = '[网络]' in e[2]
    for ln in e[2].split('\n'):
        ln = re.sub(r'^\s*(\[[^\]]*\]|[a-z]+\.)\s*', '', ln); ln = re.sub(r'[（(\[【<《][^）)\]】>》]*[）)\]】>》]', '', ln)
        for pos, p in enumerate(re.split(r'[,，;；、/\s:：。.]+', ln)):
            if han.match(p):
                q = pos * 40000 + (e[6] or 60000) + 20000 * e[0].count(' ') + (200000 if net else 0) + (50000 if e[0][:1].isupper() else 0)
                ph[p].append((q, i))
pb = bytearray(); poff = []
for p in sorted(ph, key=lambda x: x.encode()):
    seen = []; 
    for _, i in sorted(ph[p]):
        if i not in seen: seen.append(i)
        if len(seen) == 24: break
    poff.append(len(pb)); pb += p.encode() + b'\0' + bytes([len(seen)]) + struct.pack('<%dI' % len(seen), *seen)
h = 32; a = h; b = a + 4 * len(off); c = (b + len(ent) + 3) & ~3; d = c + 4 * len(poff)
with open(sys.argv[2], 'wb') as f:
    f.write(b'MYCD0001' + struct.pack('<6I', len(off), len(poff), a, b, c, d))
    f.write(struct.pack('<%dI' % len(off), *off)); f.write(ent); f.write(b'\0' * (c - b - len(ent)))
    f.write(struct.pack('<%dI' % len(poff), *poff)); f.write(pb)
print('词条', len(off), '中文短语', len(poff), 'ent', len(ent), 'ph', len(pb))
