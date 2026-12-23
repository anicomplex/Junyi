#!/usr/bin/env python3
# 生成 ui/app.ico：黑卡纸上的白孢子印。大尺寸用程序里的孢子印算法，小尺寸改为简化的辐射线。需要 g++、pillow、numpy
import math, os, subprocess, sys, tempfile
import numpy as np
from PIL import Image, ImageDraw
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); N = 1024
with tempfile.TemporaryDirectory() as d:
    open(d + '/a.cpp', 'w').write('#include "%s/src/spore.hpp"\n#include <cstdio>\n#include <vector>\nint main(){std::vector<uint8_t> v(%d*%d);spore::draw(7,%d,v.data());fwrite(v.data(),1,v.size(),stdout);}' % (root, N, N, N))
    subprocess.check_call(['g++', '-O2', '-std=c++17', '-pthread', '-o', d + '/a', d + '/a.cpp']); raw = np.frombuffer(subprocess.check_output([d + '/a']), np.uint8).reshape(N, N)
def tile(s):
    k = 8; m = Image.new('L', (s * k, s * k), 0); pad = 0 if s <= 32 else s * k * .04; ImageDraw.Draw(m).rounded_rectangle((pad, pad, s * k - 1 - pad, s * k - 1 - pad), s * k * .22, fill=255); return m.resize((s, s), Image.LANCZOS)
def big(s):
    p = Image.fromarray(raw).resize((int(s * .98),) * 2, Image.LANCZOS); a = Image.new('L', (s, s), 0); a.paste(p, ((s - p.width) // 2,) * 2); return a.point(lambda v: min(255, int(v * 1.25)))
def small(s):
    k = 16; w = s * k; a = Image.new('L', (w, w), 0); d = ImageDraw.Draw(a); n = 12 if s <= 24 else 16
    for i in range(n):
        t = math.pi * 2 * i / n; r0, r1 = (.13 if i % 2 == 0 else .24) * w, .39 * w; q = w * (.062 if n == 12 else .05) / 2
        x0, y0, x1, y1 = w / 2 + math.cos(t) * r0, w / 2 + math.sin(t) * r0, w / 2 + math.cos(t) * r1, w / 2 + math.sin(t) * r1; d.line((x0, y0, x1, y1), fill=255, width=int(q * 2)); [d.ellipse((x - q, y - q, x + q, y + q), fill=255) for x, y in ((x0, y0), (x1, y1))]
    return a.resize((s, s), Image.LANCZOS)
out = []
for s in (256, 128, 64, 48, 40, 32, 24, 20, 16):
    im = Image.new('RGBA', (s, s), (24, 22, 27, 255)); im.paste(Image.new('RGBA', (s, s), (240, 228, 239, 255)), (0, 0), big(s) if s >= 64 else small(s)); im.putalpha(tile(s)); out.append(im)
out[0].save(root + '/ui/app.ico', sizes=[i.size for i in out], append_images=out[1:])
if len(sys.argv) > 1:
    W = Image.new('RGB', (sum(i.width for i in out) + 100, 280), (200, 200, 205)); x = 8
    for i in out: W.paste(i, (x, 8), i); x += i.width + 10
    W.save(sys.argv[1])
