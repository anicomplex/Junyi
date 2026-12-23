"""合并术语表里重复的条目，并整理成统一写法：英文=显示的译名^也可接受的译名<错误译法。 用法：merge_terms.py 旧表 新表... 输出"""
import sys
def parse(l):
    k,v=l.split('=',1); fl=''
    while k[:1] in '~>': fl+=k[0]; k=k[1:]
    v,_,bad=v.partition('<'); v,_,acc=v.partition('^'); sp=lambda s:[x.strip() for x in s.split('；') if x.strip()]
    return {'fl':fl,'en':[x.strip() for x in k.split('|') if x.strip()],'zh':sp(v),'acc':sp(acc),'bad':sp(bad)}
def uniq(a): return list(dict.fromkeys(a))
rows=[]; idx={}
for fi,p in enumerate(sys.argv[1:-1]):
    for l in open(p,encoding='utf-8'):
        l=l.rstrip('\n')
        if not l.strip() or l[0] in '#[' or '=' not in l: rows.append(l); continue
        e=parse(l.strip()); e['new']=fi>0
        if fi>0 and not e['acc'] and len(e['zh'])>2: e['acc']=e['zh'][2:]; e['zh']=e['zh'][:2]
        o=next((idx[x.lower()] for x in e['en'] if x.lower() in idx),None)
        if o is not None:
            low={x.lower() for x in o['en']}; o['en']+=[x for x in e['en'] if x.lower() not in low]
            if o.get('new')==e['new'] or e['new']: o['fl']=e['fl'] if e['new'] else o['fl']
            o['acc']=uniq([x for x in o['acc']+e['zh']+e['acc'] if x not in o['zh']]); o['bad']=uniq(o['bad']+e['bad'])
        else: o=e; rows.append(e)
        for x in o['en']: idx.setdefault(x.lower(),o)
out=[]; n=0
for r in rows:
    if isinstance(r,str): out.append(r); continue
    ok=r['zh']+r['acc']; bad=[b for b in r['bad'] if b not in ok]; n+=1
    out.append(r['fl']+'|'.join(r['en'])+'='+'；'.join(r['zh'])+('^'+'；'.join(r['acc']) if r['acc'] else '')+('<'+'；'.join(bad) if bad else ''))
open(sys.argv[-1],'w',encoding='utf-8').write('\n'.join(out)+'\n'); print(n,'条')
