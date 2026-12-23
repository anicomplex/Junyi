# train.py zh|en 训练文件 输出前缀 轮数 学习率 ：微调（词向量与输出偏置冻结），定期在 A/B 卷句对上看损失
import sys,time,random,os,gc; from mm import *
d,inp,out,ep,lr=sys.argv[1],sys.argv[2],sys.argv[3],float(sys.argv[4]),float(sys.argv[5]); torch.set_num_threads(4); torch.manual_seed(1); random.seed(1)
S,Tk=spms(d); m=MT(np.load(NPZ[d])); names=m.names(); os.makedirs('w0'+d,exist_ok=True)
for p,k,_ in names:
    f=f'w0{d}/{k}.npy'
    if not os.path.exists(f): np.save(f,p.detach().numpy())
class L0:                      # 原始权重放磁盘，用时映射，不占内存
    def __getitem__(s,k): return torch.from_numpy(np.load(f'w0{d}/{k}.npy',mmap_mode='c'))
W0=L0(); gc.collect()
rss=lambda:int([l for l in open('/proc/self/status') if l.startswith('VmRSS')][0].split()[1])>>20
def enc(rows): return [(S.encode(a)[:380]+[0],Tk.encode(b)[:380]+[0]) for a,b in rows]
rd=lambda p:[l.rstrip('\n').split('\t')[:2] for l in open(p,encoding='utf8')]
D=enc(rd(inp)); V=enc(rd('VAL2.'+d)); random.Random(5).shuffle(V); V=V[:360]
def batches(D,cap,shuf):
    I=list(range(len(D))); r=random.Random(shuf); 
    if shuf: r.shuffle(I)
    B=[]; 
    for c in range(0,len(I),4000):
        J=sorted(I[c:c+4000],key=lambda i:(max(len(D[i][0]),len(D[i][1])))); b=[]
        for i in J:
            n=max(len(D[i][0]),len(D[i][1]))
            if b and n*(len(b)+1)>cap: B.append(b); b=[]
            b.append(i)
        B.append(b)
    if shuf: r.shuffle(B)
    return B
def go(D,b,tr):
    x,xm=pad([D[i][0] for i in b]); y,ym=pad([D[i][1] for i in b])
    q=lambda t:F.pad(t,(0,-t.shape[1]%8)); x,xm,y,ym=q(x),q(xm),q(y),q(ym)
    with torch.autocast('cpu',torch.bfloat16): o=m(x,xm,y,0.1)[ym]
    lp=o.float().log_softmax(-1); t=y[ym]; nll=-lp.gather(-1,t[:,None])[:,0]; return (0.9*nll-0.1*lp[:,7:].mean(-1)) if tr else nll
def val(a=1.):
    m.eval(); 
    if a!=1:
        torch.save({k:p.detach() for p,k,_ in names},out+'.cur')
        with torch.no_grad():
            for p,k,_ in names: p.lerp_(W0[k],1-a)
    s=n=0
    with torch.no_grad():
        for b in batches(V,2400,0): l=go(V,b,False); s+=float(l.sum()); n+=len(l)
    if a!=1:
        with torch.no_grad():
            cur=torch.load(out+'.cur',mmap=True)
            for p,k,_ in names: p.copy_(cur[k])
        del cur; os.remove(out+'.cur')
    m.train(); return s/n
for p in (m.trg,m.bias,m.src): p is not None and p.requires_grad_(False)
P=[p for p,_,_ in names]; opt=torch.optim.AdamW(P,lr,betas=(.9,.98),weight_decay=0,fused=True)
sched=[b for e in range(int(ep+.999)) for b in batches(D,2400,e+1)]; N=int(len(sched)*ep/int(ep+.999)); t0=time.time(); print('句',len(D),'步',N,'初始验证',round(val(),4),flush=True); m.train(); acc=0;cnt=0
def save(a,f):
    z=dict(np.load(NPZ[d])); 
    for p,k,t in names: q=W0[k].lerp(p.detach(),a).numpy(); z[k]=(q.T if t else q).reshape(z[k].shape).copy()
    np.savez(f,**z)
st=0
if os.path.exists(out+'.ck'):
    c=torch.load(out+'.ck',mmap=True); st=c['i']; opt.load_state_dict(c['o'])
    with torch.no_grad():
        for p,k,_ in names: p.copy_(c['w'][k])
    del c; gc.collect(); print('从第',st,'步继续',flush=True)
def ck(i): torch.save({'i':i,'o':opt.state_dict(),'w':{k:p.detach() for p,k,_ in names}},out+'.ck.t'); os.replace(out+'.ck.t',out+'.ck')
for i in range(st,N):
    for g in opt.param_groups: g['lr']=lr*min(1,(i+1)/60)*max(.05,1-i/N)
    l=go(D,sched[i],True); l.mean().backward(); torch.nn.utils.clip_grad_norm_(P,1.); opt.step(); opt.zero_grad(set_to_none=False); acc+=float(l.detach().sum()); cnt+=len(l)
    if (i+1)%25==0: print(i+1,'损失',round(acc/cnt,4),'用时',round(time.time()-t0),'内存',rss(),flush=True); acc=cnt=0
    if (i+1)%200==0 or i+1==N: print('  验证',round(val(),4),flush=True)
    if (i+1)%100==0 and i+1<N: ck(i+1)
print('插值验证',{a:round(val(a),4) for a in (.3,.5,.7,.85,1.)},flush=True); save(1.,out+'.npz')
