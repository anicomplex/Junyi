import sys; from kw import *
d,tsv,*outs=sys.argv[1:]; P=load(tsv)
R=[l.rstrip('\n').split('\t') for l in open(tsv,encoding='utf-8')]
def chrf(h,r,n=6,b=2):
    f=0;k=0
    h=re.sub(r'\s','',h);r=re.sub(r'\s','',r)
    for i in range(1,n+1):
        a=collections.Counter(h[j:j+i] for j in range(len(h)-i+1)); c=collections.Counter(r[j:j+i] for j in range(len(r)-i+1)); m=sum((a&c).values())
        if not a or not c: continue
        p=m/sum(a.values()); q=m/sum(c.values()); k+=1; f+=(1+b*b)*p*q/(b*b*p+q) if m else 0
    return f/max(1,k)
for o in outs:
    h,n,m=score(P,d,o); B=re.split(r'^== \d+\n',open(o,encoding='utf-8').read(),flags=re.M)[1:]
    c=[chrf(b,R[i][7 if d=='zh' else 6]) for i,b in enumerate(B)]; print(o,'篇',len(B),'关键词命中 %d/%d = %.1f%%'%(h,n,100*h/n),'chrF %.2f'%(100*sum(c)/len(c)))
