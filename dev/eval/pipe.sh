#!/bin/bash
# pipe.sh en|zh 输入(每行一句/段) 输出 ：完整流程，P 个进程各 1 线程（CLI、T、ENM、ZHM、W、P）
cd /tmp/claude-0/s/338965445000/scratchpad; P=${P:-2}; x=$(mktemp -d); E="$ENM teacher/vocab.en.spm teacher/vocab.zh.spm"; Z="$ZHM tzh/vocab.spm tzh/vocab.spm"; [ $1 = en ] && a="$E" b="$Z" || a="$Z" b="$E"
split -n r/$P -d -a2 $2 $x/i; for f in $x/i*; do ( while IFS= read -r l; do printf '%s\n' "$l" > $f.one; done < /dev/null; DICT=/home/user/MycoTrans/out/raw/dict.bin TH=1 ./$CLI $1 $a $T $b < $f > ${f/\/i/\/o} 2>/dev/null ) & done; wait
python3 -I - $x $P $3 <<'P'
import sys; d,P,o=sys.argv[1],int(sys.argv[2]),sys.argv[3]; L=[open(f'{d}/o{i:02d}',encoding='utf8',errors='replace').read().split('\n') for i in range(P)]; I=[open(f'{d}/i{i:02d}',encoding='utf8').read().split('\n') for i in range(P)]
print([ (len(a)-1,len(b)-1) for a,b in zip(I,L)]); n=sum(len(x)-1 for x in I); open(o,'w',encoding='utf8').write('\n'.join(L[i%P][i//P] if i//P<len(L[i%P]) else '' for i in range(n))+'\n')
P
rm -rf $x
