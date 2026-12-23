# 菌译 MycoTrans

面向植物病理学、真菌学和微生物学的离线翻译软件，支持划词翻译、查词和整句互译。Windows 11 原生（WPF），单个 exe，不用联网。

## 下载

成品在 [`release/4.2`](release/4.2)。标准版 `MycoTrans.exe` 下载就能用；完整版翻译更准，切成了四块，拼接方法见那里的说明。用法见[使用说明](使用说明.md)。

## 目录

| 目录 | 内容 |
|---|---|
| `src/` | 翻译引擎（C++17） |
| `ui/` | 界面（C#、WPF） |
| `data/` | 术语库、字体、语料来源 |
| `models/` | 模型和词典，超过 100 MB 的切成了几块 |
| `corpus/` | 语料、训练数据、考卷 |
| `dev/` | 训练和评测脚本，以及当前进度 |
| `tools/` | 生成词典、字体、模型的工具 |

构建前先运行 `./restore.sh` 还原模型，再运行 `./build.sh`（标准版）或 `./build.sh full`（完整版）。

`main` 上的代码是还没定稿的 4.3 开发版。

## 来源和许可

模型来自 [Mozilla Firefox Translations](https://github.com/mozilla/translations)（MPL 2.0），词典来自 [ECDICT](https://github.com/skywind3000/ECDICT)（MIT）。论文摘要和原文的版权归原作者和期刊，只作研究用。
