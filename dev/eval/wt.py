# 用候选记录重选译文，看打分权重是否合适：wt.py 卷 方向 标签
import sys,re,os,collections; S='/tmp/claude-0/s/338965445000/scratchpad'; os.chdir(S); s,d,x=sys.argv[1:4]
R=[l.rstrip('\n').split('\t') for l in open({'A':'m500/sealed/exam.tsv','B':'m1300/sealed/examB.tsv'}[s])]; ref=[r[6] if d=='en' else r[7] for r in R]
D=[]
for b in re.split(r'^== \d+\n',open(f'ev/r/{s}.{d}.{x}.dbg',encoding='utf8',errors='replace').read(),flags=re.M)[1:]:
    doc=[]
    for l in b.split('\n'):
        if l.startswith('# '): doc.append([])
        m=re.match(r'^[* ] (\d) fw(-?[\d.]+) rev(-?[\d.]+) bad([\d.]+) gap(\d+) (.*)$',l)
        if m and doc: doc[-1].append((int(m[1]),float(m[2]),float(m[3]),float(m[4]),int(m[5]),m[6]))
    D.append([c for c in doc if c])
def gr(t):
    t=re.sub(r'\s','',t).lower().replace('，',','); return [collections.Counter(t[j:j+i] for j in range(len(t)-i+1)) for i in range(1,7)]
G=[gr(r) for r in ref]
def chrf(h,g):
    f=0
    for a,c in zip(gr(h),g):
        m=sum((a&c).values()); 
        if m: p=m/sum(a.values()); q=m/sum(c.values()); f+=5*p*q/(4*p+q)
    return f/6
def ev(fw,rv,fl,gp): return 100*sum(chrf(' '.join(max(c,key=lambda k:rv*k[2]+fw*k[1]-fl*k[3]-gp*max(0,k[4]-2))[5] for c in doc),g) for doc,g in zip(D,G))/len(G)
for w in [(.3,1,.45,0),(.6,1,.45,0),(1,1,.45,0),(1,.5,.45,0),(.3,1,.3,0),(.3,1,.7,0),(.6,1,.45,.05),(.3,1,.45,.1)]: print(w,'%.2f'%ev(*w),flush=True)
