import re,random,sys
f=lambda p:[b.strip('\n').split('\n') for b in re.split(r'^== \d+\n',open(p,encoding='utf8',errors='replace').read(),flags=re.M)[1:]]
o,s,a,b=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]); N,S=f(o),f(s); r=random.Random(7)
P=[(i,k) for i in range(len(S)) if len(N[i])==len(S[i]) for k in range(len(S[i])) if len(S[i][k])>14]; r.shuffle(P)
for i,k in P[a:b]: print(f'[{i}.{k}]',S[i][k].strip(),'\n ',N[i][k])
