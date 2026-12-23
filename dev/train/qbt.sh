#!/bin/bash
# qbt.sh en|zh 单语 句数 ：直译 → 术语错的换代号重译 → 还原
cd /tmp/claude-0/s/338965445000/scratchpad/ft; d=$1; n=$3; b=bt/$d; rm -f $b.*; head -$n $2 > $b.src; V=../teacher/vocab.en.spm; [ $d = zh ] && V=../tzh/vocab.spm
v/bin/python bt.py $d $b.src $b.dir 0 $n 2; ./mk $d $V ../mine/terms42f $b.src $b.dir > $b.s1
sed -n 's/^M //p' $b.s1 > $b.m; v/bin/python bt.py $d $b.m $b.mt 0 $(wc -l < $b.m) 2
awk 'NR==FNR{a[++n]=$0;next} /^M /{print a[++k];next}{print ""}' $b.mt $b.s1 > $b.mt2
./mk $d $V ../mine/terms42f $b.src $b.dir $b.mt2 > $b.out; wc -l $b.src $b.m $b.out; touch $b.done
