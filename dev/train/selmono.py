# 从 mono.en 里挑最像论文摘要的句子（Moore-Lewis：摘要词二元模型 与 全体 的对数似然差），再加上全部 rest.en；自动核对与三份考卷没有重句
import re,math,collections,random,sys
S='/tmp/claude-0/s/338965445000/scratchpad/ft/'; N=int(sys.argv[1]); rd=lambda f:[l.rstrip('\n') for l in open(f,encoding='utf8')]
M,R=rd(S+'mono.en'),rd(S+'rest.en'); D=[l.split('\t')[1] for l in rd(S+'all.p')]+R
def tok(s): return ['<s>']+re.findall(r"[a-z]+|\d|[^\sa-z\d]",re.sub(r'\b[A-Z][a-z]+ [a-z]{4,}\b',' LATIN ',s).lower() if 0 else s.lower())+['</s>']
def lm(X):
    u=collections.Counter(); b=collections.Counter()
    for s in X:
        t=tok(s); u.update(t); b.update(zip(t,t[1:]))
    n=sum(u.values()); V=len(u)+1
    def sc(t): return sum(math.log(.6*(b[(x,y)]/u[x] if u[x] else 0)+.4*(u[y]+.5)/(n+.5*V)) for x,y in zip(t,t[1:]))/max(1,len(t)-1)
    return sc
random.seed(3); a=lm(D); g=lm(random.sample(M,min(len(M),12000)))
def norm(s): return re.sub(r'[^a-z0-9]','',s.lower())
ex=set()
for f in ('../m500/sealed/en.txt','../m1300/sealed/en.txt'):
    try: t=open(S+f,encoding='utf8').read()
    except FileNotFoundError: continue
    ex|={norm(x) for x in re.split(r'(?<=[.!?。])\s+',t) if len(x)>40}
for l in open(S+'../m1300/sealed/examC.tsv',encoding='utf8'):     # 只取英文列做去重，不打印
    r=l.rstrip('\n').split('\t'); ex|={norm(x) for x in re.split(r'(?<=[.!?。])\s+',r[7]) if len(x)>40}
bad=re.compile(r'\bet al\b|\(\d{1,3}(?:[,–-] ?\d+)*\)|\[\d|\bFig|\bTable|https?:|www\.|MycoBank|Holotype|herb\.|leg\.|\bet\. al|this (?:chapter|review)|we thank|[A-Z]{3,}\d{5,}|×.*×|\bQ =',re.I)
desc=re.compile(r'^(?:Conidi|Ascospor|Basidiospor|Asci|Hymeni|Pile|Stipe|Hypha|Coloni|Ascomat|Basidi|Paraphys|Cystid|Peridi|Margin|Context|Lamell|Septa|Phialid)',re.I)
C=[]
for s in M:
    w=len(s.split())
    if not 8<=w<=48 or bad.search(s) or desc.search(s) or norm(s) in ex: continue
    t=tok(s); C.append((a(t)-g(t),s))
C.sort(reverse=True); print('候选',len(C)); P=[s for _,s in C[:N]]; r2=[s for s in R if norm(s) not in ex]; print('rest',len(R),'去重后',len(r2))
o=P+r2; random.shuffle(o); open(S+'sel.en','w',encoding='utf8').write('\n'.join(o)+'\n'); print('共',len(o)); random.seed(8)
for s in random.sample(C[:N],12): print('%.2f'%s[0],s[1][:200])
print('--- 落选'); 
for s in random.sample(C[N:],6): print('%.2f'%s[0],s[1][:200])
