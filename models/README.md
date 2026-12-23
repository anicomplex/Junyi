# 模型和词典

- `enzh4`、`zhen4`：4.2 完整版用的模型；`enzh`、`zhen`：标准版的轻量模型。来自 [Mozilla Firefox Translations](https://github.com/mozilla/translations)（MPL 2.0）。
- `en2`：在 `enzh4` 的基础上用论文摘要微调的英译中模型，还没有定稿。`en2.model.gz` 是软件能用的格式；`en2.f16.npz` 是半精度权重，用来继续训练或混合。
- `zh1`：第一版微调的中译英模型。会编造学名，已弃用，只留作对照。
- `dict.bin.gz`：由 [ECDICT](https://github.com/skywind3000/ECDICT)（MIT）生成的词典。

超过 100 MB 的文件切成了几块。在仓库根目录运行 `./restore.sh`，会拼好、校验，并解压到构建要用的 `out/`。
