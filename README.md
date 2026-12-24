# 菌译 MycoTrans

面向植物病理学、真菌学和微生物学的离线翻译软件，支持划词翻译、查词和整句互译。Windows 11 原生（WPF），单个 exe，不用联网。

## 下载

成品在 [`release/4.3.2`](release/4.3.2)，旧版在 [`release/4.3.1`](release/4.3.1)、[`release/4.3`](release/4.3) 和 [`release/4.2`](release/4.2)。标准版 `MycoTrans.exe` 下载就能用；完整版翻译更准，切成了四块，拼接方法见那里的说明。用法见[使用说明](使用说明.md)。

## 反馈问题

译错、漏译或程序出错，请到 [GitHub Issues](https://github.com/anicomplex/Junyi/issues) 提出。写上软件版本（设置页左下角）、原文和软件给出的译文；知道正确译法的话也请写上。Issues 是公开的，还没发表的论文内容请不要贴。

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

`main` 上的代码就是 4.3.2 版，翻译部分和 4.3 完全相同。想用自己的句子继续微调模型，见 [`dev/train-win`](dev/train-win)。

## 许可

Copyright 2026 Dragon Jiang

源码公开，禁止商用。代码、界面、文档和自行整理的术语库采用 [PolyForm Noncommercial 1.0.0](LICENSE.md)：可以下载、编译、修改和转发，只限非商业用途；转发时必须保留协议和 [`NOTICE`](NOTICE) 里的署名行。

第三方内容按各自的许可：模型来自 [Mozilla Firefox Translations](https://github.com/mozilla/translations)（MPL 2.0），词典来自 [ECDICT](https://github.com/skywind3000/ECDICT)（MIT），字体为 SIL OFL 1.1。论文摘要和原文的版权归原作者和期刊。详见 [`NOTICE`](NOTICE)。
