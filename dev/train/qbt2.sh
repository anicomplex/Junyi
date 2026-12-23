#!/bin/bash
# qbt2.sh en|zh ct模型目录 单语文件 输出前缀 ：直译 → 术语错的换代号重译 → 还原
cd /tmp/claude-0/s/338965445000/scratchpad/ft; d=$1; b=bt/$4; rm -f $b.*; cp $3 $b.src; n=$(wc -l < $b.src); V=../teacher/vocab.en.spm; [ $d = zh ] && V=../tzh/vocab.spm
sed "s#'ct_'+d#'$2'#" bt.py > $b.py; cp mm.py bt/mm.py
PYTHONPATH=. v/bin/python $b.py $d $b.src $b.dir 0 $n 2; ./mk $d $V terms43 $b.src $b.dir > $b.s1
sed -n 's/^M //p' $b.s1 > $b.m; PYTHONPATH=. v/bin/python $b.py $d $b.m $b.mt 0 $(wc -l < $b.m) 2
awk 'NR==FNR{a[++n]=$0;next} /^M /{print a[++k];next}{print ""}' $b.mt $b.s1 > $b.mt2
./mk $d $V terms43 $b.src $b.dir $b.mt2 > $b.out; wc -l $b.src $b.m $b.out; touch $b.done
