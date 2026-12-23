# 整篇对比：python3 -I cmpdoc.py 卷 方向 → 关键词命中、整篇 chrF、硬伤、编造学名
import sys,re,os,collections; S='/tmp/claude-0/s/338965445000/scratchpad'; sys.path.insert(0,S); os.chdir(S); import kw
s,d=sys.argv[1:3]; tsv={'C':'m1300/sealed/examC.tsv','A':'m500/sealed/exam.tsv','B':'m1300/sealed/examB.tsv'}[s]; o42=f'ev/r/C.{d}.v42' if s=='C' else ''
P=kw.load(tsv); R=[l.rstrip('\n').split('\t') for l in open(tsv)]
def sp(f): return [b.replace('\n',' ') for b in re.split(r'^== \d+\n',open(f,encoding='utf8',errors='replace').read(),flags=re.M)[1:]]
def chrf(h,r,n=6,b=2):
    f=k=0; h=re.sub(r'\s','',h).lower().replace('，',','); r=re.sub(r'\s','',r).lower().replace('，',',')
    for i in range(1,n+1):
        a=collections.Counter(h[j:j+i] for j in range(len(h)-i+1)); c=collections.Counter(r[j:j+i] for j in range(len(r)-i+1)); m=sum((a&c).values())
        if not a or not c: continue
        p=m/sum(a.values()); q=m/sum(c.values()); k+=1; f+=(1+b*b)*p*q/(b*b*p+q) if m else 0
    return f/max(1,k)
ref=[r[6] if d=='en' else r[7] for r in R]; M={}
for name,f in [('4.2',o42)]+[(x,f'ev/r/{s}.{d}.{x}') for x in sys.argv[3:]]:
    if not os.path.exists(f): continue
    h,n,m=kw.score(P,d,f); B=sp(f); c=[chrf(a,b) for a,b in zip(B,ref)]; M[name]=(set(m),c)
    print(f'{s} {d} {name:8} 关键词 {h}/{n} {100*h/n:.1f}%  chrF {100*sum(c)/len(c):.2f}')
k=list(M)
for a,b in zip(k,k[1:]): print(f'{a}→{b} 新命中 {len(M[a][0]-M[b][0])} 新丢 {len(M[b][0]-M[a][0])}；chrF 升 {sum(y>x+.002 for x,y in zip(M[a][1],M[b][1]))} 降 {sum(y<x-.002 for x,y in zip(M[a][1],M[b][1]))}')
if len(k)>1: print('新丢',sorted(M[k[-1]][0]-M[k[0]][0])[:30]); print('新得',sorted(M[k[0]][0]-M[k[-1]][0])[:30])
