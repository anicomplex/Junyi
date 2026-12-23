# data.py zh|en ：生成 TRAIN.zh / TRAIN.en（原文\t译文\t类别），含占位代号增强
import re,random,sys
d=sys.argv[1]; random.seed(7); rd=lambda p:[l.rstrip('\n').split('\t') for l in open(p,encoding='utf8')]
# 术语：英文各形式 → 中文各形式
T=[]
for l in open('../mine/terms42f',encoding='utf8'):
    l=l.rstrip('\n')
    if not l or l[0] in '#[~<' or '=' not in l: continue
    a,b=l.lstrip('>').split('=',1); b=b.split('<')[0]; zh=[re.sub('（.*?）','',x).strip() for x in re.split('[;；^]',b)]; en=[x.strip() for x in a.split('|')]
    if zh[0] and re.search('[\u4e00-\u9fff]',zh[0]): T.append((en,[x for x in zh if x],l[0]=='>'))
Z={}; 
for t in T:
    for z in t[1]: Z.setdefault(z,[]).append(t)
ZR=re.compile('|'.join(map(re.escape,sorted((z for z in Z if len(z)>1),key=len,reverse=True))))
NAME=re.compile(r"\b(?:[A-Z][a-z]{3,}|[A-Z]\.) ?[a-z]{4,}(?![a-z])|\b[A-Z][A-Za-z]*[-0-9][A-Za-z0-9\-]*\b|\b[A-Z]{2,}[A-Za-z0-9]*\b")
def terms(z,e):          # 两边都出现的条目：(中文片段, 英文片段)
    r=[]; le=e.lower()
    for m in ZR.finditer(z):
        for en,zh,_ in Z[m[0]]:
            hit=next((q for w in en for q in [re.search(r'(?<![A-Za-z\-])'+re.escape(w.lower())+r'(?:s|es)?(?![A-Za-z\-])',le)] if q),None)
            if hit: r.append((m[0],e[hit.start():hit.end()])); break
    for m in NAME.finditer(e):
        w=m[0]
        if w in z and w.lower()!=w and not w.lower().startswith(('the ','this ','these ')): r.append((w,w))
    return list(dict.fromkeys(r))
def mask(z,e):
    t=terms(z,e); random.shuffle(t); t=t[:random.randint(1,4)]; t.sort(key=lambda x:-len(x[0])); f=random.choices(['X%d','T%d','NP%d'],[.7,.15,.15])[0]; n=0; S=[]
    for a,b in t:
        c=f%(n+1)
        if c in z or c in e or a not in z or b not in e: continue
        z2=''; p=0
        for m in re.finditer(re.escape(a),z):
            z2+=z[p:m.start()]; 
            if z2 and re.match(r'[A-Za-z0-9]',z2[-1]): z2+=' '
            z2+=c; p=m.end()
            if p<len(z) and re.match(r'[A-Za-z0-9]',z[p]): z2+=' '
        z2+=z[p:]; e2=re.sub(r'(?<![A-Za-z0-9\-])'+re.escape(b)+r'(?![A-Za-z0-9])',c,e)
        if e2==e: continue
        z,e=z2,e2; n+=1
    return (z,e) if n else None
out=[]
def add(z,e,k,pm,only=False):
    if not only: out.append((z,e,k))
    if random.random()<pm:
        m=mask(z,e)
        if m: out.append((*m,k+'m'))
P=rd('tr.ze'); lz=[float(x) for x in open('tr.lzh')]; le=[float(x) for x in open('tr.len')]; n=0
for (z,e),a,b in zip(P,lz,le):
    if a+b<-7.6 or min(a,b)<-4.6: n+=1; continue
    add(z,e,'real',.35)
print('真实句对',len(P)-n,'剔除',n)
import os
if os.path.exists(f"bt/{'en' if d=='zh' else 'zh'}.done"):
    s='en' if d=='zh' else 'zh'; src=open(f'bt/{s}.src',encoding='utf8').read().split('\n')[:-1]; o=open(f'bt/{s}.out',encoding='utf8').read().split('\n')[:-1]; assert len(o)==len(src); k=0; nu=lambda t:sorted(re.findall(r'\d+(?:\.\d+)?',t))
    for i,x in enumerate(src):
        y=o[i].strip(); q=(len(y)/max(1,len(x.split()))) if s=='en' else len(x)/max(1,len(y.split()))
        if not y or not .8<q<4 or nu(x)!=nu(y): continue
        if s=='zh' and re.search('[\u4e00-\u9fff]',y): continue
        k+=1; add(*((y,x) if s=='en' else (x,y)),'bt',.2)
    print('合成句对',k,'/',len(src))
W=[]
for en,zh,only in T:
    if d=='zh' and only: continue
    W.append((zh[0],en[0]))
random.shuffle(W); 
for i in range(0,len(W),5): out.append(('；'.join(a for a,_ in W[i:i+5]),'; '.join(b for _,b in W[i:i+5]),'term'))
import collections; print(d,collections.Counter(x[2] for x in out)); random.shuffle(out)
open('TRAIN.'+d,'w',encoding='utf8').write(''.join((f'{z}\t{e}\t{k}\n' if d=='zh' else f'{e}\t{z}\t{k}\n') for z,e,k in out))
