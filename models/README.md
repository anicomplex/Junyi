# 模型和词典

| 文件 | 用途 |
|---|---|
| `enzh43`、`zhen43` | 4.3 完整版的英译中、中译英模型，在 `enzh4`、`zhen4` 的基础上用论文摘要微调，再与原模型混合（微调后的占七成） |
| `enzh4`、`zhen4` | 4.2 完整版的模型，留作对照 |
| `enzh`、`zhen` | 标准版下载的轻量模型 |
| `dict.bin.gz` | 由 [ECDICT](https://github.com/skywind3000/ECDICT)（MIT）生成的词典 |

`.model.gz` 是软件能用的格式；`.f16.npz` 是半精度权重，用来继续训练，用法见 [`dev/train-win`](../dev/train-win)；`.spm.gz` 是词表。

模型都来自 [Mozilla Firefox Translations](https://github.com/mozilla/translations)（MPL 2.0），微调后的模型同样按 MPL 2.0 提供。

超过 100 MB 的文件切成了几块。在仓库根目录运行 `./restore.sh`，会拼好、校验 4.3 的模型，并解压到构建要用的 `out/`。
