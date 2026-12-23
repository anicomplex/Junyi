# 所有非考卷句对先做最小清理，不丢弃；A/B 卷句对同样处理，作验证
import re,json; exec(open('prep.py').read().split("nu=lambda")[0])
o={'all':[],'val':[]}
for r in L:
    k=next((k for k in 'ABC' if r[2] in sets[k]),'tr')
    if k=='C': continue
    z,e=cl(r[4],r[5])
    if not re.search('[\u4e00-\u9fff]',z) or not re.search('[A-Za-z]{2}',e): continue
    o['all' if k=='tr' else 'val'].append((z,e,r[2],r[3]))
for k,v in o.items(): open(k+'.p','w',encoding='utf8').write(''.join('\t'.join(x)+'\n' for x in v)); print(k,len(v))
