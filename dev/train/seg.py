# seg.py zh|en 句对文件(中\t英\t...) 输出 ：对译文每一段，算“给定原文”与“给定无关原文”时的平均对数概率
# 两者之差大 → 这段内容在原文里有依据；差小 → 原文里没有（增译、错位）
import sys,re,random; from mm import *
d,inp,out,th=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4]); torch.set_num_threads(th); S,T=spms(d); m=MT(np.load(NPZ[d])).eval()
P=[l.rstrip('\n').split('\t')[:2] for l in open(inp,encoding='utf8')]; P=[(a,b) if d=='zh' else (b,a) for a,b in P]; n=len(P)
def offs(b,n):
    r=[a+(a<len(b) and b[a]==' ') for a,_ in T.encode(b,out_type='offset_mapping')['offsets']]; assert len(r)==n,(len(r),n); return r
def cuts(t):
    if d=='zh': return [x.end() for x in re.finditer(r'(?<=[a-z0-9\)\]%℃])[.;] ?(?=[A-Z0-9]|the |and )|; ',t)]
    return [x.end() for x in re.finditer(r'[，,；;。？?](?![0-9])',t)]
X=[S.encode(a)[:380]+[0] for a,_ in P]; Y=[];K=[];Sg=[]
for _,b in P:
    c=[x for x in cuts(b) if x<len(b)-1]; seg=[b[i:j] for i,j in zip([0]+c,c+[len(b)])]; ids=[];ks=[]
    ids=T.encode(b); ks=[sum(o>=v for v in c) for o in offs(b,len(ids))]
    Y.append(ids[:380]+[0]); K.append(ks[:380]+[-1]); Sg.append(seg)
random.seed(2); I=sorted(range(n),key=lambda i:len(X[i])); R=[0]*n          # 无关原文：长度相近的另一篇
for a in range(n): b=a+random.randint(30,80); R[I[a]]=I[b if b<n else a-random.randint(30,80)]
def score(src):
    J=sorted(range(n),key=lambda i:max(len(Y[i]),len(X[src[i]]))); B=[]; r=[None]*n
    for i in J:
        if B and max(max(len(X[src[j]]),len(Y[j])) for j in (B[-1][0],i))*(len(B[-1])+1)<2600: B[-1].append(i)
        else: B.append([i])
    with torch.no_grad(),torch.autocast('cpu',torch.bfloat16):
        for b in B:
            q=lambda t:F.pad(t,(0,-t.shape[1]%8)); x,xm=pad([X[src[i]] for i in b]); y,ym=pad([Y[i] for i in b]); x,xm,y,ym=q(x),q(xm),q(y),q(ym)
            l=m(x,xm,y).float().log_softmax(-1).gather(-1,y[...,None])[...,0]
            for i,v in zip(b,l): r[i]=v[:len(Y[i])].tolist()
    return r
A=score(list(range(n))); Z=score(R)
with open(out,'w',encoding='utf8') as f:
    for i in range(n):
        o=[]
        for k,s in enumerate(Sg[i]):
            t=[j for j,v in enumerate(K[i]) if v==k]
            if t: o.append(f"{len(t)}|{sum(A[i][j] for j in t)/len(t):.2f}|{sum(Z[i][j] for j in t)/len(t):.2f}|{s}")
        f.write('\t'.join(o)+'\n')
