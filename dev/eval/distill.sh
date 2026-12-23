#!/bin/bash
# distill.sh en|zh 输入(每行一句) 输出前缀 进程数 ：完整流程逐句译，保留入选译文的硬伤分、漏译长度、回译分（可断点续跑：每 40 句一份）
cd /tmp/claude-0/s/338965445000/scratchpad; d=$1; D=$3.d; mkdir -p $D; split -l 40 -d -a3 $2 $D/i; E="$ENM teacher/vocab.en.spm teacher/vocab.zh.spm"; Z="$ZHM tzh/vocab.spm tzh/vocab.spm"; [ $d = en ] && a="$E" b="$Z" || a="$Z" b="$E"
export DBG=1 RAW=1 TH=1 DICT=/home/user/MycoTrans/out/raw/dict.bin
ls $D | grep '^i' | sed 's/^i//' | xargs -P${4:-4} -I{} sh -c "[ -s $D/o{} ] && [ \$(wc -l < $D/o{}) = \$(wc -l < $D/i{}) ] || ./$CLI $d $a $T $b < $D/i{} > $D/o{} 2>$D/e{}"
cat $D/i* > $3.i; cat $D/o* > $3.o; cat $D/e* > $3.e; wc -l $3.i $3.o; touch $3.done
