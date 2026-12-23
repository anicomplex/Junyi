#!/bin/bash
# doc3.sh en|zh 输入(每行一篇) 输出 ：整篇翻译，4 篇并行，走与软件相同的断句。环境变量 CLI 程序、T 术语库、ENM 英译中模型、ZHM 中译英模型、W 权重
cd /tmp/claude-0/s/338965445000/scratchpad; d=$(mktemp -d); n=$(wc -l < "$2")
EN="${ENM:-enzh5.model} teacher/vocab.en.spm teacher/vocab.zh.spm"; ZH="${ZHM:-zhen5.model} tzh/vocab.spm tzh/vocab.spm"; [ $1 = en ] && A="$EN" B="$ZH" || { A="$ZH"; B="$EN"; }
seq 1 $n | DBG=1 DICT=/home/user/MycoTrans/out/raw/dict.bin TH=1 xargs -P${P:-4} -I{} sh -c "sed -n {}p '$2' | ./$CLI $1 $A $T $B > $d/o{} 2>$d/e{}"
for i in $(seq 1 $n); do echo "== $((i-1))"; cat $d/o$i; done > "$3"; for i in $(seq 1 $n); do echo "== $((i-1))"; cat $d/e$i; done > "$3.dbg"; grep -h "sentences" $d/e* | awk '{n+=$1;t+=$3} END{print n" 句，单线程合计 "t" 秒"}'; rm -rf $d
