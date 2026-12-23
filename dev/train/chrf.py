# chrf.py 对照文件(src\thyp\tref) 译文... ：平均 chrF
import sys,re,collections
def chrf(h,r,n=6,b=2):
    f=k=0; h=re.sub(r'\s','',h).lower().replace('，',','); r=re.sub(r'\s','',r).lower().replace('，',',')
    for i in range(1,n+1):
        a=collections.Counter(h[j:j+i] for j in range(len(h)-i+1)); c=collections.Counter(r[j:j+i] for j in range(len(r)-i+1)); m=sum((a&c).values())
        if not a or not c: continue
        p=m/sum(a.values()); q=m/sum(c.values()); k+=1; f+=(1+b*b)*p*q/(b*b*p+q) if m else 0
    return f/max(1,k)
R=[l.rstrip('\n').split('\t')[2] for l in open(sys.argv[1],encoding='utf8')]
for f in sys.argv[2:]:
    H=[l.rstrip('\n') for l in open(f,encoding='utf8',errors='replace')]
    if '\t' in H[0]: H=[h.split('\t')[1] for h in H]
    assert len(H)==len(R),(len(H),len(R)); print(f,'chrF %.2f'%(100*sum(chrf(h,r) for h,r in zip(H,R))/len(R)))
