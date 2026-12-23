#!/bin/bash
# bt.sh en|zh 单语文件 总句数 ：用 4.2 完整流程译成另一种语言，分 4 路，随到随写
cd /tmp/claude-0/s/338965445000/scratchpad; d=$1; mkdir -p ft/bt; head -$3 ft/$2 > ft/bt/$d.src; split -n r/4 -d -a1 ft/bt/$d.src ft/bt/$d.i
EN="enzh5.model teacher/vocab.en.spm teacher/vocab.zh.spm"; ZH="zhen5.model tzh/vocab.spm tzh/vocab.spm"; [ $d = en ] && A="$EN" B="$ZH" || { A="$ZH"; B="$EN"; }
for i in 0 1 2 3; do DICT=/home/user/MycoTrans/out/raw/dict.bin TH=1 B=1 RAW=1 stdbuf -oL ./textcli42f $d $A mine/terms42f $B < ft/bt/$d.i$i > ft/bt/$d.o$i 2>/dev/null & done; wait; touch ft/bt/$d.done
