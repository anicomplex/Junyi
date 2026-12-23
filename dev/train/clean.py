# clean.py all|val ：段级去除无依据内容；学名、菌株号、数字两边必须对得上
import re,sys,collections,unicodedata
name=sys.argv[1]; P=[l.rstrip('\n').split('\t') for l in open(name+'.p',encoding='utf8')]
SZ=[l.rstrip('\n').split('\t') for l in open(name+'.sz',encoding='utf8')]; SE=[l.rstrip('\n').split('\t') for l in open(name+'.se',encoding='utf8')]
W=dict(zip('one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen twenty thirty forty fifty first second third fourth fifth sixth single double triple twice both half once'.split(),
 '1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 30 40 50 1 2 3 4 5 6 1 2 3 2 2 0.5 1'.split()))
MO=dict(zip('january february march april may june july august september october november december'.split(),range(1,13)))
CN=dict(zip('一二两三四五六七八九十双单首半','1 2 2 3 4 5 6 7 8 9 10 2 1 1 0.5'.split()))
nf=lambda t:re.sub(r'(?<=\d)[ ,，](?=\d{3}(?!\d))','',re.sub(r'(?<=10) (?=[⁰¹²³⁴-⁹⁻])','',t))
nf2=lambda t:unicodedata.normalize('NFKC',nf(t))
def nums(t): return {f'{float(x):g}' for x in re.findall(r'(?<![A-Za-z\d.\-])\d+(?:\.\d+)?(?![A-Za-z]*\d*[A-Z])',nf2(t))}
def soft(t,en):
    s={f'{float(x):g}' for x in re.findall(r'\d+(?:\.\d+)?',nf2(t))}
    if en: s|={W[w] for w in re.findall('[a-z]+',t.lower()) if w in W}|{str(MO[w]) for w in re.findall('[a-z]+',t.lower()) if w in MO}
    else:
        s|={CN[c] for c in t if c in CN}
        for m in re.finditer('十([一二三四五六七八九])',t): s.add('1'+CN[m[1]])
        for m in re.finditer('([二三四五六七八九])十',t): s.add(CN[m[1]]+'0')
    return s
def merge(seg,en):      # 打分时切得过细，只在真正的句界处断开
    r=[]
    for x in seg:
        if not x: continue
        n,a,b,t=x.split('|',3); n=int(n); p=(float(a)-float(b)); 
        if r:
            q=r[-1][2]; brk=(bool(re.search(r'[.;] $',q)) and bool(re.match(r'[A-Z0-9]|the |and ',t)) and not re.search(r'\b(?:sp|spp|var|subsp|f|no|vs|cv|[A-Z])\. $',q)) or bool(re.search(r'[a-z\)]\.$',q) and re.match('[A-Z][a-z]',t)) if en else bool(re.search('[。；;？?] ?$',q))
            if not brk: m=r[-1]; m[1]=(m[1]*m[0]+p*n)/(m[0]+n); m[0]+=n; m[2]+=t; m[3]=min(m[3],p if n>=5 else 9); continue
        r.append([n,p,t,p if n>=5 else 9])
    return r
LN=re.compile(r'\b([A-Z][a-z]{3,}|[A-Z][a-z]?\.) ?((?!and\b|sp\b|spp\b)[a-z]{4,}(?:-[a-z]+)?)\b',re.A)
SUF=re.compile(r'(?:us|um|is|ae|i|a|ens|ans|es|or|ax|ix|on|ops|yces|ium|ea|e)$')
GEN=set(); L2Z=collections.defaultdict(set); vz=lambda s:s.replace('芽胞','芽孢').replace('镰孢菌','镰刀菌')
for l in open('terms43',encoding='utf8'):
    if '=' not in l or l[0] in '#[': continue
    a,b=l.rstrip('\n').lstrip('<>~').split('=',1)
    if l[0]=='<': a,b=b,a; a=a.split('^')[0]; zs=b.split('|'); en=[a]
    else: zs=[re.sub('（.*?）','',x) for x in re.split('[;；^]',b.split('<')[0])]; en=a.split('|')
    for w in en:
        w=w.strip(); m=re.match(r'^([A-Z][a-z]{3,})(?: ([a-z]{4,}(?:-[a-z]+)?))?(?: .*)?$',w)
        if m and (m[2] and SUF.search(m[2]) and SUF.search(m[1]) or (not m[2] and SUF.search(m[1]) and ' ' not in w)):
            GEN.add(m[1]); L2Z[' '.join(x for x in m.groups() if x)]|={vz(x) for x in zs if re.search('[\u4e00-\u9fff]',x)}
for l in open('../pack/species.dev.tsv',encoding='utf8'):
    z,w=l.rstrip('\n').split('\t')[:2]; m=re.match(r'^([A-Z][a-z]{3,}) ([a-z]{4,})$',w)
    if m and re.fullmatch('[\u4e00-\u9fff]{2,12}',z): GEN.add(m[1]); L2Z[w].add(vz(z))
GEN-={'Illumina','Bacillomycin','Iturin','Surfactin','Gram','Trizol','Tween','Agarose','China','India','Africa','America','Asia','Russia','Northern','Southern','Western','Eastern'}
LOW=collections.Counter(re.findall(r'\b[a-z]{4,}\b',open('mono.en',encoding='utf8').read()+' '+' '.join(p[1] for p in [l.split('\t') for l in open('all.p',encoding='utf8')])))
GEN={g for g in GEN if LOW[g.lower()]<2 or g in('Bacillus','Drosophila','Salmonella','Streptomyces','Lactobacillus','Pseudomonas')}
COMMON={'species','genus','isolates','strains','analysis','basis','colonies','were','hyphae','conidia','bacteria','fungus','fungi','virus','mycelium','medium','spores','various','previous','tissues','continuous'}
def latin(t):            # 文中的学名：(原样, 属/缩写, 种加词)
    r=[]
    for m in LN.finditer(t):
        g,s=m[1],m[2]
        if s in COMMON: continue
        if g.endswith('.') or g in GEN and SUF.search(s) or (SUF.search(s) and SUF.search(g) and (g+' '+s) in L2Z): r.append((m[0],g,s))
    for m in re.finditer(r'\b[A-Z][a-z]{4,}\b',t,re.A):
        if m[0] in GEN and not any(m[0] in x[0] for x in r): r.append((m[0],m[0],''))
    return list(dict.fromkeys(r))
DOC=collections.defaultdict(list)
for z,e,d,k in P: DOC[d].append(z)
GL={}                    # 本篇括注：学名 → 括号前的中文串
for d,v in DOC.items():
    g=collections.defaultdict(set)
    for z in v:
        for m in re.finditer(r'([\u4e00-\u9fff]{2,14})\s*[\(（]?\s*([A-Z][a-z]{3,}|[A-Z]\.) ?([a-z]{4,})?',z): g[(m[2][0],m[3] or m[2])].add(vz(m[1]))
    GL[d]=g
def zhname(z,d,g,s):     # 该学名在中文句里对应哪个中文名
    z=vz(z); c=set()
    for w,v in L2Z.items():
        p=w.split(' ')
        if (s and len(p)>1 and p[1]==s and p[0][0]==g[0]) or (not s and w==g): c|=v
    c={x for x in c if len(x)>1 and x in z}
    if c: return max(c,key=len)
    for run in GL[d].get((g[0],s or g),()):
        for n in range(len(run),1,-1):
            if run[-n:] in z and re.search('[菌霉虫病草树杉松竹孢酵母藻蕈菇芝耳麦稻豆瓜]$',run): return run[-n:]
    return None
CODE=re.compile(r'(?<![A-Za-z0-9])(?=[A-Za-z\-]*\d)(?=[\d\-]*[A-Za-z])[A-Za-z0-9]+(?:-[A-Za-z0-9]+)*(?![A-Za-z0-9])'); UN=re.compile(r'^\d+(?:-\d+)?(?:st|nd|rd|th|h|d|g|m|min|mm|cm|mL|ml|L|kg|kb|bp|kD|kDa|fold|nt|aa|a|year|day|days|month|x|X|s|week|weeks|hour|hours|years|months|v|V|W|Hz|nm|km|mg|ug|um|t|U|K|M|C|D)(?:-.*)?$')
okc=lambda x:not UN.match(x) and not re.search('[a-z]{4,}',x)
cn=lambda t:re.sub(r'[\s\-–−_]','',unicodedata.normalize('NFKC',t)).lower()
why=collections.Counter(); out=[]; ex=collections.defaultdict(list)
for (z,e,d,k),a,b in zip(P,SZ,SE):
    def no(w): why[w]+=1; ex[w].append((z,e))
    E_,Z_=merge(a,True),merge(b,False)
    if not E_ or not Z_: no('空'); continue
    good=lambda x:(x[1]>=1.5 and x[3]>=.9) or (x[0]<5)
    e2=[x for x in E_ if good(x)]; z2=[x for x in Z_ if good(x)]
    if not e2 or not z2 or sum(x[0] for x in e2)<.4*sum(x[0] for x in E_) or sum(x[0] for x in z2)<.4*sum(x[0] for x in Z_): no('整对无依据'); continue
    cut=len(e2)<len(E_) or len(z2)<len(Z_); z1=''.join(x[2] for x in z2).strip(); e1=''.join(x[2] for x in e2).strip()
    if cut: z1=re.sub('[；;，,]$','。',z1); e1=re.sub('[;,]$','.',e1); z1=re.sub('^(并|且|而|但|其中|同时)[，,]?','',z1); e1=e1[:1].upper()+e1[1:] if re.match('and |the ',e1) else e1; e1=re.sub('^And ','',e1); e1=e1[:1].upper()+e1[1:]
    # 学名
    lz,le=latin(z1),latin(e1); bad=''; msk=[]
    kz={(g[0],s or g) for _,g,s in lz}; ke={(g[0],s or g) for _,g,s in le}
    for w,g,s in le:
        if (g[0],s or g) in kz:
            if s:
                full=[x for x in lz if x[2]==s and x[1][0]==g[0]]
                if full and w not in z1: e1=re.sub(r'(?<![A-Za-z])'+re.escape(w)+r'(?![A-Za-z])',full[0][0],e1)
            continue
        if not s and any(x[1]==g for x in lz) : continue
        n=zhname(z1,d,g,s)
        if n: msk.append((n,w)); continue
        q=re.sub(r'\s*\([^()]*'+re.escape(w)+r'[^()]*\)','',e1)
        if q!=e1 and w not in q: e1=q; continue
        bad='英文学名无依据'; break
    if bad: no(bad); continue
    for w,g,s in lz:
        if (g[0],s or g) in ke or w not in z1: continue
        q=re.sub(r'\s*[\(（][^()（）]*'+re.escape(w)+r'[^()（）]*[\)）]','',z1)
        if q==z1 or w in q: q=re.sub(r'(?<=[\u4e00-\u9fff]) ?'+re.escape(w)+' ?','',z1)
        if w in q: bad='中文学名漏译'; break
        z1=q
    if bad: no(bad); continue
    # 菌株号
    cz={x for x in CODE.findall(unicodedata.normalize('NFKC',nf(z1))) if okc(x)}; ce={x for x in CODE.findall(unicodedata.normalize('NFKC',nf(e1))) if okc(x)}; tz,te=cn(z1),cn(e1)
    if [x for x in ce if cn(x) not in tz]: no('英文编号无依据'); continue
    if [x for x in cz if cn(x) not in te]: no('中文编号漏译'); continue
    # 数字
    if nums(z1)-soft(e1,True): no('漏译数字'); continue
    if nums(e1)-soft(z1,False): no('多出数字'); continue
    q=len(re.findall('[\u4e00-\u9fff]',z1))/max(1,len([w for w in e1.split() if re.match('[a-z]',w)])); 
    if len(z1)>10 and not .7<q<4.6 or len(z1)<4: no('长度悬殊'); continue
    out.append((z1,e1,d,k,'cut' if cut else 'ok','|'.join(f'{a}={b}' for a,b in msk)))
print(name,len(P),'→',len(out),'(其中删过无依据句的',sum(x[4]=='cut' for x in out),') 含需代号的学名',sum(bool(x[5]) for x in out),dict(why))
open(name+'.c','w',encoding='utf8').write(''.join('\t'.join(x)+'\n' for x in out))
import random; random.seed(4)
if len(sys.argv)>2:
    for w in ex:
        for z,e in random.sample(ex[w],min(2,len(ex[w]))): print('#',w,'|',z[:200],'|||',e[:300])
    for x in random.sample([x for x in out if x[4]=='cut'],5): print('## 删后',x[0][:300],'|||',x[1][:420])
    for x in random.sample([x for x in out if x[5]],6): print('## 学名',x[5],'|',x[0][:160],'|||',x[1][:260])
