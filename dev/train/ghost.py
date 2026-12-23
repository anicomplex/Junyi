# 译文里出现、原文没有的拉丁学名（属名取自词库与训练语料）
import re,sys,collections
G=set()
for l in open('terms43',encoding='utf8'):
    if '=' in l and l[0]!='#':
        for x in l.split('=',1)[0].lstrip('<>~').split('|')+l.split('=',1)[1].split('^'):
            m=re.match(r'^([A-Z][a-z]{4,}) [a-z]{4,}$',x.strip()); m and G.add(m[1])
            m=re.match(r'^([A-Z][a-z]{4,}(?:um|us|ium|ia|a|is|ys|es|ces|myces|spora|phora))$',x.strip()); m and G.add(m[1])
G-={'China','India','Africa','America','Asia','Northern','Southern','Chinese','Indian'}
EP=re.compile(r'\b([A-Z][a-z]{3,}|[A-Z]\.) ([a-z]{5,}(?:us|um|is|ae|ii|ana|ata|ica|osa|ens|ans|ola|cola|ides|orum|arum|rum|ea|i))\b')
OK=set('species genus colonies analysis basis bacteria various hyphae previous conidia virus fungus mycelium medium serious famous tissues continuous homologous heterologous endogenous exogenous nitrogenous infectious obvious contagious simultaneous vigorous numerous dangerous porous indigenous filamentous leguminous minimum maximum optimum potassium sodium calcium magnesium ammonium'.split())
def ghosts(src,out):
    r=[]; s=src.lower()
    for m in EP.finditer(out):
        if m[2] in OK or m[2] in s: continue
        r.append(m[0])
    for w in re.findall(r'\b[A-Z][a-z]{4,}\b',out):
        if w in G and w.lower() not in s and not any(w in x for x in r): r.append(w)
    return r
if __name__=='__main__':
    for f in sys.argv[1:]:
        L=[l.rstrip('\n').split('\t') for l in open(f)]; n=0; c=collections.Counter(); ex=[]
        for a,h,_ in L:
            g=ghosts(a,h); n+=bool(g); c.update(g); 
            if g: ex.append((a[:90],g))
        print(f,'句',len(L),'凭空学名句',n); print('  ',c.most_common(40))
