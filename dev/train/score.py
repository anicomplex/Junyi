# score.py en|zh 输入tsv(原文\t译文) 输出：每行 平均对数概率
import sys; from mm import *
d,inp,out=sys.argv[1:4]; torch.set_num_threads(2); S,T=spms(d); m=MT(np.load(NPZ[d])).eval()
P=[l.rstrip('\n').split('\t') for l in open(inp,encoding='utf8')]; X=[S.encode(a)+[0] for a,_ in P]; Y=[T.encode(b)+[0] for _,b in P]; R=[0]*len(P)
I=sorted(range(len(P)),key=lambda i:(len(Y[i]),len(X[i]))); B=[]; 
for i in I:
    if B and len(B[-1])<64 and max(max(len(X[j]),len(Y[j])) for j in B[-1]+[i])*(len(B[-1])+1)<3000: B[-1].append(i)
    else: B.append([i])
with torch.no_grad(),torch.autocast('cpu',torch.bfloat16):
    for b in B:
        x,xm=pad([X[i][:400] for i in b]); y,ym=pad([Y[i][:400] for i in b]); l=(m(x,xm,y).float().log_softmax(-1).gather(-1,y[...,None])[...,0]*ym).sum(1)/ym.sum(1)
        for i,v in zip(b,l): R[i]=float(v)
open(out,'w').write(''.join(f'{v:.4f}\n' for v in R))
