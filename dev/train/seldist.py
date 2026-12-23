# seldist.py N M ：从没用过的 PMC 正文句里随机挑 N 句＋形态描述 M 句，供“用完整流程译好再教给模型”；与三份考卷、评测句去重（不打印考卷内容）
import re,random,sys
S='/tmp/claude-0/s/338965445000/scratchpad/ft/'; rd=lambda f:[l.rstrip('\n') for l in open(f,encoding='utf8')]; N,M=int(sys.argv[1]),int(sys.argv[2])
norm=lambda s:re.sub(r'[^a-z0-9]','',s.lower()); ex={norm(x) for x in rd(S+'sel.en')+rd(S+'../ev/cvt.en')}
for f in ('../m500/sealed/en.txt','../m1300/sealed/en.txt'): ex|={norm(x) for x in re.split(r'(?<=[.!?。])\s+',open(S+f,encoding='utf8').read()) if len(x)>40}
for l in open(S+'../m1300/sealed/examC.tsv',encoding='utf8'): r=l.rstrip('\n').split('\t'); ex|={norm(x) for x in re.split(r'(?<=[.!?。])\s+',r[7]) if len(x)>40}
bad=re.compile(r'https?:|www\.|MycoBank|Holotype|herb\.|leg\.|we thank|[A-Z]{3,}\d{5,}|\bQ =|\bFigs?\b.*\bFigs?\b|\(\d{1,3}(?:[,–-] ?\d+)*\)',re.I)
desc=re.compile(r'^(?:Conidi|Ascospor|Basidiospor|Asci|Hymeni|Pile|Stipe|Hypha|Coloni|Ascomat|Basidi|Paraphys|Cystid|Peridi|Margin|Context|Lamell|Septa|Phialid)',re.I)
A=[];B=[];seen=set()
for s in rd(S+'mono.en'):
    w=len(s.split()); k=norm(s)
    if k in ex or k in seen or not 9<=w<=50 or bad.search(s) or sum(c.isdigit() for c in s)>.2*len(s): continue
    seen.add(k); (B if desc.search(s) else A).append(s)
random.seed(6); print(len(A),len(B)); o=random.sample(A,N)+random.sample(B,min(M,len(B))); random.shuffle(o); open(S+'dist.en','w',encoding='utf8').write('\n'.join(o)+'\n')
for s in o[:8]: print(s[:220])
