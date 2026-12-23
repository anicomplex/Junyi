# 盲评抽样：python3 blind.py zh|en 份数 种子 → 打印 原文/参考整篇不给/甲/乙；对应关系存 key
import re,random,sys,json
d,N,seed,base,out=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4],sys.argv[5]
f=lambda p:[b.strip('\n').split('\n') for b in re.split(r'^== \d+\n',open(p,encoding='utf8',errors='replace').read(),flags=re.M)[1:]]
A,B,S=f(f'{base}/{d}.o41'),f(f'{base}/{d}.o42'),f(f'{base}/{d}.src'); ok=[i for i in range(len(A)) if len(A[i])==len(B[i])==len(S[i])]
print('可对齐篇数',len(ok),'/',len(A)); P=[(i,k) for i in ok for k in range(len(S[i])) if len(S[i][k])>(14 if d=='zh' else 40)]; r=random.Random(seed); r.shuffle(P)
if len(sys.argv)>6: K0={tuple(x[:2]) for x in json.load(open(sys.argv[6]))}; P=[x for x in P if x not in K0]
seen=set(); Q=[]
for i,k in P:
    if i in seen: continue
    seen.add(i); Q.append((i,k))
    if len(Q)==N: break
key=[]
for n,(i,k) in enumerate(Q):
    w=r.random()<.5; key.append((i,k,w)); a,b=(A[i][k],B[i][k]) if w else (B[i][k],A[i][k])
    print(f'[{n+1}] {S[i][k]}\n 甲 {a}\n 乙 '+('（同甲）' if a==b else b))
json.dump(key,open(out,'w'))
