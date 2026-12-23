# 翻译模型的 PyTorch 实现（后归一化 Transformer，6+6 层，16 头，正弦位置）
import torch,math,numpy as np,torch.nn as nn,torch.nn.functional as F,sentencepiece as spm
class LN(nn.Module):
    def __init__(s,d): super().__init__(); s.scale=nn.Parameter(torch.ones(d)); s.bias=nn.Parameter(torch.zeros(d))
    def forward(s,x): return F.layer_norm(x.float(),(x.shape[-1],),s.scale,s.bias,1e-9)
class Att(nn.Module):
    def __init__(s,d,h):
        super().__init__(); s.h=h; s.q,s.k,s.v,s.o=(nn.Linear(d,d) for _ in range(4)); s.ln=LN(d)
    def forward(s,x,m,mask=None,causal=False,p=0.):
        B,L,D=x.shape; f=lambda t:t.view(B,-1,s.h,D//s.h).transpose(1,2)
        y=F.scaled_dot_product_attention(f(s.q(x)),f(s.k(m)),f(s.v(m)),attn_mask=mask,is_causal=causal)
        return s.ln(x+F.dropout(s.o(y.transpose(1,2).reshape(B,L,D)),p,s.training))
class FF(nn.Module):
    def __init__(s,d,k): super().__init__(); s.a=nn.Linear(d,k); s.b=nn.Linear(k,d); s.ln=LN(d)
    def forward(s,x,p=0.): return s.ln(x+F.dropout(s.b(F.relu(s.a(x))),p,s.training))
class MT(nn.Module):
    def __init__(s,z):
        super().__init__(); s.tied='Wemb' in z.files; d=1024; s.d=d
        s.trg=nn.Parameter(torch.tensor(z['Wemb' if s.tied else 'decoder_Wemb'])); s.src=None if s.tied else nn.Parameter(torch.tensor(z['encoder_Wemb']))
        s.bias=nn.Parameter(torch.tensor(z['decoder_ff_logit_out_b']).view(-1))
        s.es=nn.ModuleList(Att(d,16) for _ in range(6)); s.ef=nn.ModuleList(FF(d,4096) for _ in range(6))
        s.ds=nn.ModuleList(Att(d,16) for _ in range(6)); s.dc=nn.ModuleList(Att(d,16) for _ in range(6)); s.df=nn.ModuleList(FF(d,4096) for _ in range(6))
        pos=torch.arange(1024).float()[:,None]/torch.pow(10000.,2*torch.arange(d//2).float()/d); s.register_buffer('pos',torch.cat([pos.sin(),pos.cos()],1),persistent=False)
        with torch.no_grad():
            for p,k,t in s.names(): p.copy_(torch.tensor(z[k].T.copy() if t else z[k]).view(p.shape))
    def names(s):          # (参数, npz 名, 是否转置)
        r=[]
        def att(m,n):
            for x in 'qkvo': r.extend([(getattr(m,x).weight,f'{n}_W{x}',1),(getattr(m,x).bias,f'{n}_b{x}',0)])
            r.extend([(m.ln.scale,n+'_Wo_ln_scale',0),(m.ln.bias,n+'_Wo_ln_bias',0)])
        def ff(m,n): r.extend([(m.a.weight,n+'_W1',1),(m.a.bias,n+'_b1',0),(m.b.weight,n+'_W2',1),(m.b.bias,n+'_b2',0),(m.ln.scale,n+'_ffn_ln_scale',0),(m.ln.bias,n+'_ffn_ln_bias',0)])
        for i in range(6): att(s.es[i],f'encoder_l{i+1}_self'); ff(s.ef[i],f'encoder_l{i+1}_ffn'); att(s.ds[i],f'decoder_l{i+1}_self'); att(s.dc[i],f'decoder_l{i+1}_context'); ff(s.df[i],f'decoder_l{i+1}_ffn')
        return r
    def forward(s,x,xm,y,p=0.):       # x,y 以 0(</s>) 结尾；xm 有效位；返回每个目标位置的 logits
        E=s.trg if s.tied else s.src; q=math.sqrt(s.d); h=F.dropout(F.embedding(x,E)*q+s.pos[:x.shape[1]],p,s.training); m=xm[:,None,None,:]
        for a,f in zip(s.es,s.ef): h=f(a(h,h,m,p=p),p)
        t=F.embedding(y,s.trg)*q; t=torch.cat([torch.zeros_like(t[:,:1]),t[:,:-1]],1)+s.pos[:y.shape[1]]; t=F.dropout(t,p,s.training)
        for a,c,f in zip(s.ds,s.dc,s.df): t=f(c(a(t,t,causal=True,p=p),h,m,p=p),p)
        return F.linear(t,s.trg,s.bias)
def spms(d):
    S=lambda f:spm.SentencePieceProcessor(model_proto=open('model/'+f,'rb').read())      # 读成字节，路径里有中文也行
    return (S('enzh4.src.spm'),S('enzh4.trg.spm')) if d=='en' else (S('zhen4.src.spm'),)*2
NPZ={'en':'model/enzh43.f16.npz','zh':'model/zhen43.f16.npz'}
class load(dict):                  # 半精度权重，读入时转成单精度
    def __init__(s,p):
        with np.load(p) as z: super().__init__({k:z[k].astype(np.float32) if z[k].dtype==np.float16 else z[k] for k in z.files})
    files=property(lambda s:list(s))
def pad(L):
    n=max(map(len,L)); return torch.tensor([a+[0]*(n-len(a)) for a in L]),torch.tensor([[1]*len(a)+[0]*(n-len(a)) for a in L],dtype=torch.bool)
