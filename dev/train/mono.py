import json,re,random,unicodedata
seal=set(re.findall(r'PMC\d+',open('../corpus2/sealed4.txt').read())); S=[];seen=set(); n=0
def walk(v):
    if isinstance(v,str): yield v
    elif isinstance(v,list):
        for x in v: yield from walk(x)
    elif isinstance(v,dict):
        for k,x in v.items():
            if k not in('doi','title','ref','refs'): yield from walk(x)
bad=re.compile(r'https?:|www\.|Figure \d|Fig\. ?\w|Table \w+|\bet al|Supplementa|\[[\d,–\- ]+\]|doi|©|patients?\b|hospital|mice\b|\bp ?[<=>]')
for p in ('../corpus/corpus.json','../corpus2/corpus.json'):
    for k,v in json.load(open(p)).items():
        if k in seal: continue
        n+=1
        for t in walk({a:b for a,b in v.items()}):
            t=re.sub(r'\s*\[[\d,–\-\s]+\]','',re.sub(r'\s+',' ',t)); t=re.sub(r'\s*\((?:[A-Z][^()]*?(?:19|20)\d\d[a-z]?[;,]?\s*)+\)','',t)
            for s in re.split(r'(?<=[a-z0-9\)%])\. (?=[A-Z])',t):
                s=s.strip().rstrip('.')+'.'; w=s.split()
                if not 9<=len(w)<=55 or not re.match('[A-Z]',s) or bad.search(s) or s in seen or s.count('(')!=s.count(')') or sum(c.isalpha() or c==' ' for c in s)/len(s)<.85: continue
                seen.add(s); S.append(s)
random.seed(3); random.shuffle(S); print(n,'篇',len(S),'句',sum(len(s.split()) for s in S)//max(1,len(S)),'词/句'); open('mono.en','w').write('\n'.join(S)+'\n')
