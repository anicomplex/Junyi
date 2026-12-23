# 追加条目：已有的英文键（非 <）或中文键（<）跳过并打印
import sys
p='/tmp/claude-0/s/338965445000/scratchpad/ft/terms43'; T=open(p,encoding='utf8').read().rstrip('\n').split('\n')
def keys(l):
    if not l or l[0] in '#[' or '=' not in l: return set()
    z=l[0]=='<'; return {(z,k.strip().lower()) for k in l.split('=')[0].lstrip('<>~').split('|')}
H={}
for l in T:
    for k in keys(l): H.setdefault(k,l)
n=0
for l in sys.stdin.read().strip().split('\n'):
    l=l.strip()
    if not l: continue
    d=[H[k] for k in keys(l) if k in H]
    if d: print('已有:',l,' ⇐ ',d[0][:120]); continue
    T.append(l); n+=1
    for k in keys(l): H[k]=l
open(p,'w',encoding='utf8').write('\n'.join(T)+'\n'); print('加入',n,'共',len(T))
