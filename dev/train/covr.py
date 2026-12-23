# covr.py en|zh 原文 译文... ：用旧的反向模型逐词核对“原文有没有被译到”（漏译），用旧的正向模型核对“译文有没有依据”（多译）
import sys,re,math,numpy as np,ctranslate2 as ct; from mm import spms
d=sys.argv[1]; S,T=spms(d); r='zh' if d=='en' else 'en'; RS,RT=spms(r); rd=lambda f:[l.rstrip('\n') for l in open(f,encoding='utf8')]
src=rd(sys.argv[2]); R=ct.Translator('ct_'+r,compute_type='int8',intra_threads=2); F=ct.Translator('ct_'+d,compute_type='int8',intra_threads=2)
def spans(lp,tok,th,k):      # 连续 k 个以上词元的平均对数概率都很低的片段
    out=[]; i=0; n=len(lp)
    while i<n:
        if lp[i]<th:
            j=i; s=0; bad=0
            while j<n and (lp[j]<th or (j+1<n and lp[j+1]<th)): bad+=lp[j]<th; j+=1
            if bad>=k: out.append((i,j))
            i=j
        else: i+=1
    return out
def run(f,show):
    H=rd(f); assert len(H)==len(src)
    a=R.score_batch([RS.encode(h,out_type=str) for h in H],[RT.encode(s,out_type=str) for s in src],max_batch_size=1500,batch_type='tokens')
    b=F.score_batch([S.encode(s,out_type=str) for s in src],[T.encode(h,out_type=str) for h in H],max_batch_size=1500,batch_type='tokens')
    miss=add=mt=at=0; L=[]
    for i,(x,y) in enumerate(zip(a,b)):
        m=spans(x.log_probs,x.tokens,-3.5,5); q=spans(y.log_probs,y.tokens,-4.5,5); miss+=bool(m); add+=bool(q); mt+=sum(e-s for s,e in m); at+=sum(e-s for s,e in q)
        if m or q: L.append((i,[RT.decode(x.tokens[s:e]) for s,e in m],[T.decode(y.tokens[s:e]) for s,e in q]))
    print(f'{f} 句{len(H)} 疑漏译 {miss} 句/{mt} 词元；疑无依据 {add} 句/{at} 词元；反向均分 {np.mean([np.mean(x.log_probs) for x in a]):.3f}',flush=True)
    for i,m,q in L[:show]: print(' ',i,'漏:',m,'多:',q,'\n     ',src[i][:300],'\n     ',H[i][:300])
show=int(sys.argv[3]); 
for f in sys.argv[4:]: run(f,show)
