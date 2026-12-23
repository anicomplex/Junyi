import sys,time,os; from mm import *
bf=sys.argv[1]=='bf'; torch.set_num_threads(4); torch.manual_seed(0); m=MT(np.load(NPZ['zh'])); m.trg.requires_grad_(False); m.bias.requires_grad_(False); m.train(); P=[p for p in m.parameters() if p.requires_grad]; o=torch.optim.AdamW(P,1e-9,fused=True)
x=torch.randint(10,60000,(40,56)); xm=torch.ones_like(x,dtype=torch.bool); T=[]
for k in range(4):
    t=time.time()
    with torch.autocast('cpu',torch.bfloat16,enabled=bf): l=m(x,xm,x,.1)
    (-l.float().log_softmax(-1).gather(-1,x[...,None]).mean()).backward(); torch.nn.utils.clip_grad_norm_(P,1.); o.step(); o.zero_grad(set_to_none=False); T.append(time.time()-t)
print(sys.argv[1],torch.backends.cpu.get_cpu_capability(),[round(v,2) for v in T],'最大内存GB',round(__import__('resource').getrusage(0).ru_maxrss/2**20,1))
a=torch.randn(4096,4096); b=torch.randn(4096,4096); t=time.time(); 
for _ in range(4): a@b
print('矩阵乘 GFLOPS',round(4*2*4096**3/(time.time()-t)/1e9))
