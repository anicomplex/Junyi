# 关键词没译对的清单：kwm.py 方向 tsv 译文 源文(每行一篇)
import sys,re; sys.path.insert(0,'/tmp/claude-0/s/338965445000/scratchpad'); import kw
d,tsv,out=sys.argv[1:4]; P=kw.load(tsv); h,n,miss=kw.score(P,d,out); print(h,n,round(100*h/n,1))
T=open(out,encoding='utf8').read(); B=re.split(r'^== \d+\n',T,flags=re.M)[1:]
S=re.split(r'^== \d+\n',open(tsv.rsplit('/',1)[0]+'/'+d+'.src',encoding='utf8').read(),flags=re.M)[1:]
for i,a,b in miss:
    s=S[i].split('\n'); o=B[i].split('\n'); key=b if d=='en' else a; hit=''
    for x,y in zip(s,o):
        k=(kw.en(key).strip() in kw.en(x)) if d=='en' else re.sub(r'\s','',key) in re.sub(r'\s','',x)
        if k: hit=y; break
    print(f'{i}| {b} = {a} || {hit[:150]}')
