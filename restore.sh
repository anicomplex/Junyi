#!/bin/bash
# 把 models/ 里切块的模型拼好、校验，放到构建要用的 out/raw、out/models、out/payload
# 构建用的是 4.3 的模型（enzh43、zhen43），放进 out/ 后沿用软件里的文件名 enzh4、zhen4
set -e; cd "$(dirname "$0")"; mkdir -p out/raw out/models out/payload; M=out/models
for n in enzh zhen; do cat models/${n}43.model.gz.[0-9] > $M/${n}43.model.gz; done
(cd $M && grep -E '43\.model\.gz' ../../models/SHA256SUMS | sha256sum -c)
for n in enzh zhen; do mv $M/${n}43.model.gz $M/${n}4.model.gz; done
cp models/{enzh,zhen}.model.gz models/*.spm.gz $M/; cp models/dict.bin.gz out/payload/
for f in $M/{enzh,zhen,enzh4,zhen4}.model.gz $M/*.spm.gz out/payload/dict.bin.gz; do gzip -dc "$f" > "out/raw/$(basename "${f%.gz}")"; done
echo 完成
