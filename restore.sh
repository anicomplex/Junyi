#!/bin/bash
# 把 models/ 里切块的模型拼好、校验，放到构建要用的 out/raw、out/models、out/payload
set -e; cd "$(dirname "$0")"; mkdir -p out/raw out/models out/payload
for n in enzh4 zhen4 en2; do cat models/$n.model.gz.[0-9] > out/models/$n.model.gz; done
cat models/en2.f16.npz.[0-9] > out/models/en2.f16.npz
(cd out/models && sha256sum -c ../../models/SHA256SUMS)
cp models/{enzh,zhen}.model.gz models/*.spm.gz out/models/; cp models/dict.bin.gz out/payload/
for f in out/models/*.gz out/payload/dict.bin.gz; do gzip -dc "$f" > "out/raw/$(basename "${f%.gz}")"; done
echo 完成
