#!/bin/sh
# 生成单文件 exe。需要 MinGW-w64 与 .NET SDK 8/9；数据放在 out/raw（见 使用说明.md）
# 用法: ./build.sh        标准版（内嵌词典，翻译模型联网下载）   ./build.sh full  完整版（同时内嵌高精度模型，由 tools/build_model.py 生成）
set -e; cd "$(dirname "$0")"; G=x86_64-w64-mingw32-g++; command -v $G-posix >/dev/null && G=$G-posix
mkdir -p out/payload out/models out/raw
$G -std=c++17 -O3 -Wall -Wno-misleading-indentation -shared -static -s -o out/raw/myco_engine.dll src/engine.cpp
cp data/terms.txt out/raw/
gz() { [ -f "$2/$1.gz" ] && [ "$2/$1.gz" -nt "out/raw/$1" ] || gzip -9 -c "out/raw/$1" > "$2/$1.gz"; }
cp data/fonts/*.ttf data/fonts/*.otf out/raw/
for f in myco_engine.dll terms.txt dict.bin $(cd data/fonts; ls *.ttf *.otf); do gz $f out/payload; done
N=MycoTrans; P=false; [ "$1" = full ] && { P=true; N=MycoTrans-Full; for f in enzh4.model enzh4.src.spm enzh4.trg.spm zhen4.model zhen4.src.spm; do gz $f out/models; done; }
dotnet build ui/MycoTrans.csproj -c Release -v q -nologo -p:Full=$P
cp ui/bin/Release/net48/MycoTrans.exe out/$N.exe; ls -l out/*.exe
