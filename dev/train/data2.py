# data2.py zh|en [合成语料前缀...] ：生成 TRAIN2.<d>。真实句对与合成句对都要通过依据检查；
# 只有中文名而没有拉丁名的学名一律换成代号（软件里由词库负责），不让模型去猜
import sys,re,random,collections; sys.path.insert(0,'.')
from grd import *
import importlib.util
src=open('data.py',encoding='utf8').read(); i=src.index('# 术语：'); j=src.index('out=[]'); exec(src[i:j].replace("../mine/terms42f","terms43"))   # ZR NAME terms
d=sys.argv[1]; random.seed(11); out=[]; why=collections.Counter()
FM=lambda:random.choices(['X%d','T%d','NP%d'],[.7,.15,.15])[0]
def code(z,e,t):                     # 把条目两边同时换成代号；任何一项换不了就返回 None
    f=FM(); n=0; t=sorted(set(t),key=lambda x:(-len(x[0]),-len(x[1])))
    by=collections.OrderedDict()
    for a,b in t: by.setdefault(a,[]).append(b)
    for a,bs in by.items():
        c=f%(n+1)
        if re.search(r'(?<![A-Za-z0-9])'+c+r'(?![0-9])',z+e): return None
        zz=z.replace('芽胞','芽孢') if a not in z else z
        if a not in zz: return None
        z2='';p=0
        for m in re.finditer(re.escape(a),zz):
            z2+=zz[p:m.start()]
            if z2 and re.match(r'[A-Za-z0-9]',z2[-1]): z2+=' '
            z2+=c; p=m.end()
            if p<len(zz) and re.match(r'[A-Za-z0-9]',zz[p]): z2+=' '
        z2+=zz[p:]; e2=e
        for b in bs: e2=re.sub(r'(?<![A-Za-z0-9\-])'+re.escape(b)+r'(?![A-Za-z0-9])',c,e2)
        if e2==e: return None
        z,e=z2,e2; n+=1
    return z,e
KNOWN={'Escherichia coli','E. coli','Fusarium','Bacillus','Trichoderma','Saccharomyces cerevisiae','S. cerevisiae','Bacillus subtilis','B. subtilis','Aspergillus','Penicillium','Drosophila','Streptomyces','Pseudomonas','Lactobacillus','Phytophthora','Candida albicans','Agrobacterium','Salmonella','Ascomycota','Basidiomycota','Proteobacteria','Actinobacteria','Firmicutes','Bacteroidetes','Acidobacteria'}
ADJ=re.compile(r'([\u4e00-\u9fff]{2,16})(\s*[\(（]?\s*)((?:[A-Z][a-z]{3,}|[A-Z]\.)(?: ?[a-z]{4,}(?:-[a-z]+)?)?)([^\(（\)）\u4e00-\u9fff]{0,40}[\)）])?',re.A)
def strip(z,e,doc):                  # 英译中：去掉紧挨拉丁名的中文名（英文里没有，属于凭空添加）；分不清边界返回 None
    o='';p=0
    for m in ADJ.finditer(z):
        L=latin(m[3])
        if not L or m.start()<p: continue
        _,g,s=L[0]; run=m[1]; v=vz(run); c=[x for w,V in L2Z.items() for x in V if ((s and w.endswith(' '+s) and w[0]==g[0]) or (not s and w==g)) and v.endswith(x)]
        if not c:
            R=[r for r in GL.get(doc,{}).get((g[0],s or g),()) if r!=v]
            k=0
            for r in R:
                q=0
                while q<min(len(r),len(v)) and r[-1-q]==v[-1-q]: q+=1
                k=max(k,q)
            if k>=2 and re.search('[菌霉虫病草树杉松竹孢酵母藻蕈菇芝耳麦稻豆瓜属科门纲]$',v): c=[v[-k:]]
            elif re.search('[菌霉虫草树杉松竹孢藻蕈菇芝耳麦稻豆瓜属科门纲螨蚜蛾蝇蚊蜂]$',v) and not re.search('(?:病原菌|致病菌|病菌|真菌|细菌|菌株|生防菌|拮抗菌|内生菌|杆菌|分离菌|该菌)$',v): return None
            else: continue
        n=len(max(c,key=len)); br='(' in m[2] or '（' in m[2]; o+=z[p:m.start()]+run[:-n]+m[3]; p=m.end() if br or not m[4] else m.start()+len(m[1])+len(m[2])+len(m[3])
        if br and not m[4]: return None
    return o+z[p:]
def add(z,e,doc,k,pm):
    r=check(z,e,doc)
    if isinstance(r,str): why[k+r]+=1; return False
    z,e,ms=r
    if d=='en':
        q=strip(z,e,doc)
        if q is None: why[k+'中文名边界不清']+=1; return False
        z=q
    if ms:
        if d=='zh' and all(b in KNOWN for _,b in ms) and random.random()<.5: pass
        else:
            q=code(z,e,ms)
            if q is None: why[k+'代号替换失败']+=1; return False
            out.append((*q,k+'m')); return True
    out.append((z,e,k))
    if random.random()<pm:
        t=[(a,b) for a,b in terms(z,e)]; random.shuffle(t); t=t[:random.randint(1,4)]; q=code(z,e,t) if t else None
        if q: out.append((*q,k+'m'))
    return True
for l in open('val.c',encoding='utf8'): z,e,doc,k,*_=l.rstrip('\n').split('\t'); add(z,e,doc,'val',0)
open('VAL2.'+d,'w',encoding='utf8').write(''.join((f'{z}\t{e}\n' if d=='zh' else f'{e}\t{z}\n') for z,e,k in out)); print('验证',len(out)); out=[]; why.clear()
n=0
for l in open('all.c',encoding='utf8'): z,e,doc,k,*_=l.rstrip('\n').split('\t'); n+=add(z,e,doc,'real',.35)
print('真实',n)
for b in sys.argv[2:]:
    S=open(f'bt/{b}.src',encoding='utf8').read().split('\n')[:-1]; O=open(f'bt/{b}.out',encoding='utf8').read().split('\n')[:-1]; assert len(S)==len(O); n=0
    for x,y in zip(S,O):
        y=y.strip(); z,e=(x,y) if d=='en' else (y,x)
        if re.match('(?:Objective|Background|Method|Result|Conclusion)s?[A-Z]',e) or re.match('(?:目的|背景|方法|结论)(?!是|为(?!了)|基因|片段|的|蛋白)',z): why['bt标题粘连']+=1; continue
        if not y or (d=='en' and re.search('[\u4e00-\u9fff]',e)): why['bt空']+=1; continue
        n+=add(z,e,'','bt',.2)
    print('合成',b,n,'/',len(S))
W2=[(zh[0],en[0]) for en,zh,only in T if not (d=='zh' and only) and not latin(en[0]) and len(zh[0])>1]; random.shuffle(W2)
for i in range(0,len(W2),5): out.append(('；'.join(a for a,_ in W2[i:i+5]),'; '.join(b for _,b in W2[i:i+5]),'term'))
print(d,len(out),collections.Counter(x[2] for x in out),dict(why)); random.shuffle(out)
open('TRAIN2.'+d,'w',encoding='utf8').write(''.join((f'{z}\t{e}\t{k}\n' if d=='zh' else f'{e}\t{z}\t{k}\n') for z,e,k in out))
