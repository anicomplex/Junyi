# mix.py 旧.npz 新.npz 比例 输出.npz ：新旧权重按比例混合
import sys,numpy as np
a,b=np.load(sys.argv[1]),np.load(sys.argv[2]); t=float(sys.argv[3]); z={}
for k in a.files: z[k]=((1-t)*a[k]+t*b[k]).astype(a[k].dtype) if a[k].dtype.kind=='f' and k in b.files and a[k].shape==b[k].shape else a[k]
np.savez(sys.argv[4],**z); print(sys.argv[4],len(z))
