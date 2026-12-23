import re,random,sys,json
f=lambda p:[b.strip('\n').split('\n') for b in re.split(r'^== \d+\n',open(p,encoding='utf8',errors='replace').read(),flags=re.M)[1:]]
a,b,s,seed,n,key=sys.argv[1:7]; A,B,S=f(a),f(b),f(s); r=random.Random(int(seed)); d=[]
P=[(i,k) for i in range(len(S)) if len(A[i])==len(B[i])==len(S[i]) for k in range(len(S[i])) if len(S[i][k])>(18 if 'zh' in s else 50) and A[i][k]!=B[i][k]]; r.shuffle(P); c={};K=[]
for i,k in P:
    if c.get(i,0)>=1: continue
    c[i]=1; w=r.random()<.5; K.append((i,k,w)); x,y=(A[i][k],B[i][k]) if w else (B[i][k],A[i][k]); print(f'[{len(K)}] {S[i][k].strip()}\n 甲 {x}\n 乙 {y}')
    if len(K)==int(n): break
json.dump(K,open(key,'w'))
