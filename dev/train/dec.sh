#!/bin/bash
# dec.sh zh|en npz 标签 ：转成软件用的格式，直译 A/B 卷句对，算 chrF
cd /tmp/claude-0/s/338965445000/scratchpad/ft; d=$1; s=../tzh/vocab.spm; t=$s; [ $d = en ] && s=../teacher/vocab.en.spm t=../teacher/vocab.zh.spm
[ -f $3.model ] || python3 /home/user/MycoTrans/tools/build_model.py $2 $3.model
x=$(mktemp -d); k=ze; [ $d = en ] && k=ez; cat A.$k B.$k | awk 'NR%3==1' > $x/r; cut -f1 $x/r > $x/s; split -n r/4 -d -a1 $x/s $x/i
for i in 0 1 2 3; do TH=1 B=4 ../nmtcli $3.model $s $t < $x/i$i > $x/o$i 2>/dev/null & done; wait
python3 - $x $3 $d <<'P'
import sys,re,collections
x,tag,d=sys.argv[1:]; R=[l.rstrip('\n').split('\t') for l in open(x+'/r')]; o=[open(f'{x}/o{i}',encoding='utf8',errors='replace').read().split('\n') for i in range(4)]; H=[o[i%4][i//4] for i in range(len(R))]
def chrf(h,r,n=6,b=2):
    f=k=0; h=re.sub(r'\s','',h).lower().replace('，',','); r=re.sub(r'\s','',r).lower().replace('，',',')
    for i in range(1,n+1):
        a=collections.Counter(h[j:j+i] for j in range(len(h)-i+1)); c=collections.Counter(r[j:j+i] for j in range(len(r)-i+1)); m=sum((a&c).values())
        if not a or not c: continue
        p=m/sum(a.values()); q=m/sum(c.values()); k+=1; f+=(1+b*b)*p*q/(b*b*p+q) if m else 0
    return f/max(1,k)
print(tag,'句',len(R),'空',sum(not h.strip() for h in H),'chrF %.2f'%(100*sum(chrf(h,r[1]) for h,r in zip(H,R))/len(R)))
open(tag+'.hyp','w').write(''.join(f'{r[0]}\t{h}\t{r[1]}\n' for h,r in zip(H,R)))
P
