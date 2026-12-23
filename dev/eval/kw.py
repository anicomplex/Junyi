# 关键词对照：python3 kw.py tsv → 列表 (篇, zh, en)；score(方向, 译文文件)
import re,sys,collections,json
def norm(t):
    t=t.lower().replace('’',"'").replace('–','-').replace('‐','-').replace('−','-').replace('\u00a0',' '); return re.sub(r'\s+',' ',t)
def stem(w): 
    for a,b in (('ies','y'),('sses','ss'),('xes','x'),('ches','ch'),('shes','sh')):
        if w.endswith(a) and len(w)>5: return w[:-len(a)]+b
    return w[:-1] if len(w)>3 and w.endswith('s') and not w.endswith(('ss','us','is')) else w
IR={'fungi':'fungus','bacteria':'bacterium','hyphae':'hypha','conidia':'conidium','mycelia':'mycelium','spores':'spore','analyses':'analysis','colour':'color','mould':'mold','fibre':'fiber','sulphate':'sulfate'}
def en(t): return ' '+' '.join(stem(IR.get(w,w)) for w in re.findall(r"[a-z0-9α-ω']+",norm(t)))+' '
def split(s): return [x.strip() for x in re.split(r'\s*[;；]\s*',s) if x.strip()]
def load(f):
    P=[]
    for i,l in enumerate(open(f,encoding='utf-8')):
        r=l.rstrip('\n').split('\t'); z,e=split(r[10]),split(r[11])
        if len(z)!=len(e): continue
        for a,b in zip(z,e): P.append((i,a,b,r))
    return P
def score(P,d,out):
    T=open(out,encoding='utf-8').read(); B=re.split(r'^== \d+\n',T,flags=re.M)[1:]; B=[b.replace('\n',' ') for b in B]; h=n=0; miss=[]
    for i,a,b,r in P:
        if i>=len(B): continue
        a1=re.sub(r'\s','',a)
        if a1 not in re.sub(r'\s','',r[6]) or en(b) not in en(r[7]) or not re.search('[\u4e00-\u9fff]',a): continue
        ok=(en(b) in en(B[i])) if d=='zh' else (a1 in re.sub(r'\s','',B[i]) or bool(re.fullmatch(r'[A-Z][a-z]+ [a-z]*(?:a|um|us|is|i|ae|ens|ans|es|or|ax|ix|on)',b) and b in B[i])); n+=1; h+=ok
        if not ok: miss.append((i,a,b))
    return h,n,miss
if __name__=='__main__':
    P=load('m500/dev.tsv'); print(len(P)); c=collections.Counter((a,en(b).strip()) for _,a,b,_ in P); print(len(c)); 
    bad=sum(1 for l in open('m500/dev.tsv') for r in [l.rstrip('\n').split('\t')] if len(split(r[10]))!=len(split(r[11]))); print('不等长篇数',bad)
    use=[(i,a,b) for i,a,b,r in P if re.sub(r'\s','',a) in re.sub(r'\s','',r[6]) and en(b) in en(r[7]) and re.search('[\u4e00-\u9fff]',a)]; print('可评分',len(use))
