#!/bin/bash
# nm.sh en|zh 模型 输入 输出 进程数
cd /tmp/claude-0/s/338965445000/scratchpad/ft; s=../tzh/vocab.spm; t=$s; [ $1 = en ] && s=../teacher/vocab.en.spm t=../teacher/vocab.zh.spm
x=$(mktemp -d); P=${5:-2}; split -n r/$P -d -a1 $3 $x/i; for ((i=0;i<P;i++)); do TH=1 B=4 ../nmtcli $2 $s $t < $x/i$i > $x/o$i 2>/dev/null & done; wait
python3 -I -c "
import sys; P=int(sys.argv[2]); o=[open(f'{sys.argv[1]}/o{i}',encoding='utf8',errors='replace').read().split('\n') for i in range(P)]; n=sum(len(x)-1 for x in o)
open(sys.argv[3],'w',encoding='utf8').write(''.join(o[i%P][i//P]+'\n' for i in range(n)))" $x $P $4; rm -rf $x
