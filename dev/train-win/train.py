# python train.py en|zh 训练.tsv 输出名 [轮数=2] [学习率=2e-5] [验证.tsv]
# en=英译中，zh=中译英。tsv 每行：原文<Tab>译文，UTF-8。每 100 步存一次进度，中断后运行同一条命令就会接着练。
import sys,time,random,os,gc; from mm import *
a=sys.argv[1:]
if len(a)<3 or a[0] not in ('en','zh'): sys.exit('用法：python train.py en|zh 训练.tsv 输出名 [轮数] [学习率] [验证.tsv]')
d,inp,out=a[:3]; ep=float(a[3]) if len(a)>3 else 2.; lr=float(a[4]) if len(a)>4 else 2e-5
torch.manual_seed(1); random.seed(1); S,Tk=spms(d); Z=load(NPZ[d]); m=MT(Z); names=m.names(); W0={k:p.detach().clone() for p,k,_ in names}
def enc(rows): return [(S.encode(x)[:380]+[0],Tk.encode(y)[:380]+[0]) for x,y in rows]
def rd(p):
    R=[]
    for n,l in enumerate(open(p,encoding='utf-8-sig'),1):
        c=l.rstrip('\r\n').split('\t')
        if len(c)<2 or not c[0].strip() or not c[1].strip(): print('第',n,'行不是“原文<Tab>译文”，跳过'); continue
        R.append((c[0].strip(),c[1].strip()))
    return R
def han(s): return sum('\u4e00'<=c<='\u9fff' for c in s)
R=rd(inp)
if len(R)<20: sys.exit('句对太少')
if sum((han(x)>han(y))==(d=='zh') for x,y in R)<.8*len(R): sys.exit('原文和译文的语言好像反了：en 要求第一列英文，zh 要求第一列中文')
if len(a)>5: V=rd(a[5])
else: random.Random(3).shuffle(R); k=min(300,max(5,len(R)//20)); V,R=R[:k],R[k:]          # 没给验证集就留出 5%
D,V=enc(R),enc(V)[:360]; bf=torch.backends.cpu.get_cpu_capability().startswith('AVX512') and getattr(torch.cpu,'_is_avx512_bf16_supported',lambda:False)()
def batches(D,cap,shuf):
    I=list(range(len(D))); r=random.Random(shuf)
    if shuf: r.shuffle(I)
    B=[]
    for c in range(0,len(I),4000):
        J=sorted(I[c:c+4000],key=lambda i:max(len(D[i][0]),len(D[i][1]))); b=[]
        for i in J:
            n=max(len(D[i][0]),len(D[i][1]))
            if b and n*(len(b)+1)>cap: B.append(b); b=[]
            b.append(i)
        B.append(b)
    if shuf: r.shuffle(B)
    return B
def go(D,b,tr):
    x,xm=pad([D[i][0] for i in b]); y,ym=pad([D[i][1] for i in b])
    with torch.autocast('cpu',torch.bfloat16,enabled=bf): o=m(x,xm,y,0.1)[ym]
    lp=o.float().log_softmax(-1); t=y[ym]; nll=-lp.gather(-1,t[:,None])[:,0]; return (0.9*nll-0.1*lp[:,7:].mean(-1)) if tr else nll
def val():
    m.eval(); s=n=0
    with torch.no_grad():
        for b in batches(V,2400,0): l=go(V,b,False); s+=float(l.sum()); n+=len(l)
    m.train(); return round(s/n,4)
for p in (m.trg,m.bias,m.src):                              # 词向量不动，防止学歪生词
    if p is not None: p.requires_grad_(False)
P=[p for p,_,_ in names]; opt=torch.optim.AdamW(P,lr,betas=(.9,.98),weight_decay=0)
E=max(1,int(ep+.999)); sched=[b for e in range(E) for b in batches(D,2400,e+1)]; N=max(1,int(len(sched)*ep/E)); st=0; ckf=out+'.ck'
if os.path.exists(ckf):
    c=torch.load(ckf); 
    if c['n']!=(N,len(D)): sys.exit(f'{ckf} 是另一次训练留下的（数据或轮数不同）。想从头练，先把它删掉；想接着练，用原来的命令。')
    st=c['i']; opt.load_state_dict(c['o'])
    with torch.no_grad():
        for p,k,_ in names: p.copy_(c['w'][k])
    del c; gc.collect(); print('从第',st,'步继续',flush=True)
def ck(i): torch.save({'i':i,'n':(N,len(D)),'o':opt.state_dict(),'w':{k:p.detach() for p,k,_ in names}},ckf+'.t'); os.replace(ckf+'.t',ckf)
def save(t,f):
    z=dict(Z)
    for p,k,tr in names: q=W0[k].lerp(p.detach(),t).numpy(); z[k]=(q.T if tr else q).reshape(Z[k].shape)
    np.savez(f,**{k:v.astype(np.float16) if v.dtype==np.float32 else v for k,v in z.items()})
print('训练句对',len(D),'验证句对',len(V),'共',N,'步；开始时验证损失',val(),flush=True); m.train(); acc=cnt=0; t0=time.time()
for i in range(st,N):
    for g in opt.param_groups: g['lr']=lr*min(1,(i+1)/60)*max(.05,1-i/N)
    l=go(D,sched[i],True); l.mean().backward(); torch.nn.utils.clip_grad_norm_(P,1.); opt.step(); opt.zero_grad(set_to_none=False); acc+=float(l.detach().sum()); cnt+=len(l)
    if (i+1)%10==0: e=(time.time()-t0)/(i+1-st); print(f'第 {i+1}/{N} 步　损失 {acc/cnt:.4f}　还要约 {e*(N-i-1)/60:.0f} 分钟',flush=True); acc=cnt=0
    if (i+1)%200==0 or i+1==N: print('  验证损失',val(),'（越小越好）',flush=True)
    if (i+1)%100==0 and i+1<N: ck(i+1)
save(.7,out+'.npz')                                          # 新旧权重按 7:3 混合，比全用新权重稳
if os.path.exists(ckf): os.remove(ckf)
print('练完：',out+'.npz','　下一步：python export.py',out+'.npz',{'en':'enzh4','zh':'zhen4'}[d]+'.model')
