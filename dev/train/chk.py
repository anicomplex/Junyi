import sys,time; from mm import *
d=sys.argv[1]; S,T=spms(d); m=MT(np.load(NPZ[d])).eval(); L=[l.rstrip('\n').split('\t') for l in open('../pack/dev.sent.tsv',encoding='utf8')][200:232]
P=[(r[5],r[4]) if d=='en' else (r[4],r[5]) for r in L]; X=[S.encode(a)+[0] for a,_ in P]; Y=[T.encode(b)+[0] for _,b in P]; x,xm=pad(X); y,ym=pad(Y)
for ac in (False,True):
    t=time.time()
    with torch.no_grad(),torch.autocast('cpu',torch.bfloat16,enabled=ac): lp=m(x,xm,y).float().log_softmax(-1).gather(-1,y[...,None])[...,0]*ym
    print('bf16' if ac else 'f32',round(time.time()-t,2),'s',[round(float(v),3) for v in lp.sum(1)/ym.sum(1)][:8])
if d=='en':
    import ctranslate2 as ct
    c=ct.Translator('../teacher/f32',compute_type='float32',intra_threads=4); r=c.score_batch([S.encode(a,out_type=str) for a,_ in P],[T.encode(b,out_type=str) for _,b in P]); print('ct2',[round(sum(q.log_probs)/len(q.log_probs),3) for q in r][:8])
m.train(); opt=torch.optim.Adam([p for n,p in m.named_parameters() if n not in('trg','src','bias')],1e-9,fused=True); m.trg.requires_grad_(False); m.bias.requires_grad_(False); m.src is not None and m.src.requires_grad_(False)
for k in range(3):
    t=time.time()
    with torch.autocast('cpu',torch.bfloat16): o=m(x,xm,y,0.1); 
    l=F.cross_entropy(o.float().view(-1,o.shape[-1]),y.view(-1),reduction='none').view(y.shape); (l*ym).sum().div(ym.sum()).backward(); a=time.time(); opt.step(); opt.zero_grad(); print('训练一步',round(a-t,2),'+',round(time.time()-a,2),'s, 词元',int(xm.sum()),int(ym.sum()),x.shape,y.shape)
