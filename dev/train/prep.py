import re,unicodedata
R=lambda p:[l.rstrip('\r\n').split('\t') for l in open(p,encoding='utf-8-sig')]
L=R('../pack/sent.tsv')[1:]; sets={k:{r[2] for r in R(p)} for k,p in (('A','../m500/sealed/exam.tsv'),('B','../m1300/sealed/examB.tsv'),('C','../m1300/sealed/examC.tsv'))}
HZ='目的|目标|背景|研究背景|方法|材料与方法|材料和方法|结果|结果与分析|结论|讨论|意义|创新点|局限性'
HEN='Objectives?|Aims?|Purpose|Background|Materials? and [Mm]ethods?|Methods?|Results?|Conclusions?|Discussion|Significance|Novelty|Limitations?'
def cl(z,e):
    f=lambda t:re.sub(r'\s+',' ',t.replace('\u200b','').replace('\u00ad','').replace('\u2010','-').replace('\u2011','-').replace('’',"'").replace('\u00a0',' ').replace('\u2009',' ').replace('\u202f',' ')).strip()
    z,e=f(z),f(e)
    m=re.match(r'^[\[【(（]\s*(?:'+HZ+r')\s*[\]】)）]\s*[:：]?\s*',z); zb=bool(m); z=z[m.end():] if m else z
    m=re.match(r'^[\[【(（]\s*(?:'+HEN+r'|[A-Z ]{4,24})\s*[\]】)）]\s*[:：]?\s*',e); eb=bool(m); e=e[m.end():] if m else e
    if not eb:
        m=re.match(r'^(?:'+HEN+r')\s*[:：.]\s*(?=[A-Z\[(0-9])|^(?:'+HEN+r')\s*(?=[A-Z][a-z]|[A-Z] |\()',e)
        if m: e=e[m.end():]; eb=True
    if not zb:
        m=re.match(r'^(?:'+HZ+r')\s*[:：]\s*',z) or (eb and re.match(r'^(?:'+HZ+r')\s*(?!表明|显示|发现|证明|证实|说明|是|为(?![了明探筛研阐揭提获掌进评寻建])|基因|片段|蛋白|条带|菌|的|和|与)',z))
        if m: z=z[m.end():]
    return z.strip(),e.strip()
nu=lambda t:sorted(re.findall(r'\d+(?:\.\d+)?',re.sub(r'(?<=\d)[,，](?=\d{3})','',unicodedata.normalize('NFKC',t))))
out={'tr':[],'A':[],'B':[],'C':[]}; drop={}
for r in L:
    k=next((k for k in 'ABC' if r[2] in sets[k]),'tr'); z,e=cl(r[4],r[5]); why=''
    if not re.search('[\u4e00-\u9fff]',z) or not re.search('[A-Za-z]{2}',e): why='空'
    elif float(r[7] or 0)<1: why='置信低'
    else:
        a,b=nu(z),nu(e); import collections; ca,cb=collections.Counter(a),collections.Counter(b); miss=sum((ca-cb).values())+sum((cb-ca).values())
        q=len(z)/max(1,len(e.split())); 
        if miss>max(1,0.34*(len(a)+len(b))/2): why='数字不符'
        elif len(z)>8 and not 0.7<q<4.2: why='长度悬殊'
    if why and k=='tr': drop[why]=drop.get(why,0)+1; continue
    if k!='C': out[k].append((z,e,r[2],r[3]))
print({k:len(v) for k,v in out.items()},drop)
for k in ('tr','A','B'): open(f'{k}.tsv','w',encoding='utf8').write(''.join('\t'.join(x)+'\n' for x in out[k])); open(f'{k}.ze','w').write(''.join(f'{x[0]}\t{x[1]}\n' for x in out[k])); open(f'{k}.ez','w').write(''.join(f'{x[1]}\t{x[0]}\n' for x in out[k]))
