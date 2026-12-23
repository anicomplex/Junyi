#!/usr/bin/env python3
"""把 Mozilla 教师模型（Marian .npz，约 960 MB 浮点）转换成菌译大模型格式。
用法: build_model.py 输入.npz 输出.model [r=5]
量化：每个输出单元（每行）一个步长 = 该行标准差 / r，取整后限制在 ±64。每行另存步长与整数之和。
整数近似正态分布，r=5 时每个参数只有约 4.4 比特信息，gzip 后约 130 MB；运行时直接使用这些整数，无需还原。"""
import sys, struct, numpy as np
src, dst = sys.argv[1:3]; R = float(sys.argv[3]) if len(sys.argv) > 3 else 5.0
z = np.load(src); f = open(dst, 'wb'); info = n = 0
tied = 'Wemb' in z.files; trg = z['Wemb' if tied else 'decoder_Wemb']; se = trg if tied else z['encoder_Wemb']
cfg = z['special:model.yml'].tobytes().decode('utf8', 'ignore'); heads = int(cfg.split('transformer-heads:')[1].split()[0])
ne = sum(k.endswith('_self_Wq') and k.startswith('encoder') for k in z.files); nd = sum(k.endswith('_self_Wq') and k.startswith('decoder') for k in z.files)
f.write(b'MYCONMT1' + struct.pack('<8i', trg.shape[1], heads, z['encoder_l1_ffn_W1'].shape[1], ne, nd, se.shape[0], trg.shape[0], int(tied))); f.write(b'\0' * (64 - f.tell()))
def put(a):
    f.write(a.tobytes()); f.write(b'\0' * (-f.tell() % 64))
def quant(A):
    global info, n
    s = A.std(1, keepdims=True).astype(np.float32) / R; s[s == 0] = 1; q = np.clip(np.rint(A / s), -64, 64).astype(np.int8)
    c = np.bincount((q.astype(int) + 128).ravel(), minlength=256) / q.size; c = c[c > 0]; info -= (c * np.log2(c)).sum() * q.size; n += q.size
    put(q); put(s.ravel()); put(q.sum(1, dtype=np.int32))
def dense(w, b): quant(z[w].T); put(z[b].ravel().astype(np.float32))
def norm(p): put(z[p + '_scale'].ravel().astype(np.float32)); put(z[p + '_bias'].ravel().astype(np.float32))
def attn(p):
    for x in 'qkvo': dense(f'{p}_W{x}', f'{p}_b{x}')
    norm(p + '_Wo_ln')
def feed(p): dense(p + '_W1', p + '_b1'); dense(p + '_W2', p + '_b2'); norm(p + '_ffn_ln')
quant(trg)
if not tied: quant(se)
put(z['decoder_ff_logit_out_b'].ravel().astype(np.float32))
for l in range(1, ne + 1): attn(f'encoder_l{l}_self'); feed(f'encoder_l{l}_ffn')
for l in range(1, nd + 1): attn(f'decoder_l{l}_self'); attn(f'decoder_l{l}_context'); feed(f'decoder_l{l}_ffn')
print(dst, f.tell() >> 20, 'MB,', round(info / n, 2), '比特/参数, 压缩后约', round(info / 8e6), 'MB')
