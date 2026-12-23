# recur.py zh|en tsv 译文(== i 分篇) ：参考译文里出现≥2 次、我们的译文里 0 次的词，附原文里含可能对应词的句子
import sys,re,collections
d,tsv,out=sys.argv[1:4]; lo=int(sys.argv[4]) if len(sys.argv)>4 else 0; hi=int(sys.argv[5]) if len(sys.argv)>5 else 999
P=[l.rstrip('\n').split('\t') for l in open(tsv,encoding='utf8')]; B=re.split(r'^== \d+\n',open(out,encoding='utf8').read(),flags=re.M)[1:]
stop=set('的了和与在为是对其及中以被从将并而或也均可能有这该各种个等较未不还又都到由于因此通过进行研究结果表明显著影响分析处理条件')
def st(w): 
    w=w.lower(); 
    for a in ('ies','es','s'):
        if len(w)>4 and w.endswith(a) and not w.endswith(('ss','us','is')): return w[:-len(a)]+('y' if a=='ies' else '')
    return w
for i,(r,b) in enumerate(zip(P,B)):
    if not lo<=i<hi: continue
    b=b.replace('\n',' ')
    if d=='en':
        ref=re.sub(r'\s','',r[6]); o=re.sub(r'\s','',b); c=collections.Counter()
        for m in re.finditer('[\u4e00-\u9fff]+',ref):
            s=m[0]
            for n in range(2,9):
                for k in range(len(s)-n+1): c[s[k:k+n]]+=1
        X={w:n for w,n in c.items() if n>=2 and w not in o and w[0] not in stop and w[-1] not in stop}
        X={w:n for w,n in X.items() if not any(w!=v and w in v and m>=n for v,m in X.items())}
    else:
        t=lambda s:[st(w) for w in re.findall(r"[A-Za-z][A-Za-z\-]*",s)]; ref=t(r[7]); o=' '+' '.join(t(b))+' '; c=collections.Counter(); sw=set('the of and in to a an was were is are by with for on at from that this these which as be it its had has have than between under after during not no or but also could can may respectively'.split())
        for n in (1,2,3):
            for k in range(len(ref)-n+1):
                g=ref[k:k+n]
                if g[0] in sw or g[-1] in sw: continue
                c[' '.join(g)]+=1
        X={w:n for w,n in c.items() if n>=2 and ' '+w+' ' not in o and len(w)>3}
        X={w:n for w,n in X.items() if not any(w!=v and w in v and m>=n for v,m in X.items())}
    if X: print(i,'; '.join(f'{w}×{n}' for w,n in sorted(X.items(),key=lambda x:-x[1])))
