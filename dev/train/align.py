# align.py en|zh 句对文件(源\t译) 输出.tsv ：两个方向逐词核对，给每一对标出“译文缺了多少、多了多少”
import sys,numpy as np,ctranslate2 as ct; from mm import spms
d=sys.argv[1]; S,T=spms(d); r='zh' if d=='en' else 'en'; RS,RT=spms(r); th=int(sys.argv[4]) if len(sys.argv)>4 else 2
P=[l.rstrip('\n').split('\t')[:2] for l in open(sys.argv[2],encoding='utf8')]; R=ct.Translator('ct_'+r,compute_type='int8',intra_threads=th); F=ct.Translator('ct_'+d,compute_type='int8',intra_threads=th)
def gap(lp,t):
    g=i=0; n=len(lp)
    while i<n:
        if lp[i]>=t: i+=1; continue
        j=i; low=0
        while j<n and (lp[j]<t or (j+1<n and lp[j+1]<t)): low+=lp[j]<t; j+=1
        g=max(g,low); i=j
    return g
out=open(sys.argv[3],'w',encoding='utf8')
for c in range(0,len(P),2000):
    Q=P[c:c+2000]
    a=R.score_batch([RS.encode(y,out_type=str)[:300] for x,y in Q],[RT.encode(x,out_type=str)[:300] for x,y in Q],max_batch_size=1500,batch_type='tokens')
    b=F.score_batch([S.encode(x,out_type=str)[:300] for x,y in Q],[T.encode(y,out_type=str)[:300] for x,y in Q],max_batch_size=1500,batch_type='tokens')
    for (x,y),u,v in zip(Q,a,b): out.write(f'{np.mean(u.log_probs):.3f}\t{gap(u.log_probs,-3.5)}\t{np.mean(v.log_probs):.3f}\t{gap(v.log_probs,-3.5)}\t{x}\t{y}\n')
    out.flush(); print(c+len(Q),flush=True)
