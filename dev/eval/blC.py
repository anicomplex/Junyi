# 每篇随机抽一句（两版相同的也抽），隐去版本：blC.py 方向 种子 key
import re,random,sys,json
f=lambda p:[b.strip('\n').split('\n') for b in re.split(r'^== \d+\n',open(p,encoding='utf8',errors='replace').read(),flags=re.M)[1:]]
d,seed,key=sys.argv[1:4]; A,B,S=f(f'ev/r/C.{d}.v42'),f(f'ev/r/C.{d}.new'),f(f'ev/C.{d}.src'); r=random.Random(int(seed)); K=[]; o=list(range(len(S))); r.shuffle(o); skip=0
for i in o:
    if not len(A[i])==len(B[i])==len(S[i]): skip+=1; continue
    c=[k for k in range(len(S[i])) if len(S[i][k])>(18 if d=='zh' else 50)]
    if not c: continue
    k=r.choice(c); w=r.random()<.5; same=A[i][k]==B[i][k]; K.append((i,k,w,same)); x,y=(A[i][k],B[i][k]) if w else (B[i][k],A[i][k]); print(f'[{len(K)}] {S[i][k].strip()}\n 甲 {x}'+('\n 乙 同' if same else f'\n 乙 {y}'))
json.dump(K,open(key,'w')); print('句数对不上',skip,file=sys.stderr)
