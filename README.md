# 菌译 MycoTrans

面向植物病理学、真菌学和微生物学的离线中英翻译软件。划词翻译、查词、整句互译，Windows 11 原生，单个 exe，双击即用。

[**下载最新版**](https://github.com/anicomplex/Junyi/releases/latest) · [使用说明](使用说明.md) · [反馈问题](https://github.com/anicomplex/Junyi/issues)

![首页：菌丝缓缓摆动，鼠标划过时被带动](screenshots/home.webp)

## 下载

| 文件 | 大小 | 适合 |
|---|---|---|
| [`MycoTrans-Full.exe`](https://github.com/anicomplex/Junyi/releases/latest/download/MycoTrans-Full.exe) | 约 338 MB | **推荐**。自带高精度翻译模型，全程不用联网 |
| [`MycoTrans.exe`](https://github.com/anicomplex/Junyi/releases/latest/download/MycoTrans.exe) | 约 35 MB | 查词和术语可离线使用；整句翻译需先下载一次轻量模型（约 65 MB），译文质量明显不如完整版 |

程序没有代码签名，首次运行时 Windows 可能提示“已保护你的电脑”，点“更多信息 → 仍要运行”。各版本的更新内容和 SHA256 见 [Releases](https://github.com/anicomplex/Junyi/releases)。

## 功能

### 整句互译

译文下方列出文中的专业术语，拉丁学名自动排成斜体。

![英译中](screenshots/en-zh.webp)

![中译英](screenshots/zh-en.webp)

### 划词翻译

在 PDF、浏览器或 Word 里选中文字，点鼠标旁的标记，或按快捷键，译文就在旁边弹出。

![在文献里选中一句，弹出译文](screenshots/popup.webp)

### 查词

内置约 7200 条专业术语、学名和农药名，先给专业释义，再给普通释义。也可以添加自己的译法，优先于内置术语。

![查词](screenshots/lookup.webp)

### 深色与浅色

首页的孢子印每天生成一枚，有四种配色。

![浅色主题](screenshots/home-light.webp)

## 准确率

机器翻译会出错，引用或写作前请核对数字、否定词和专有名词。译文里的数字或学名与原文对不上时，软件会画虚线提醒，但没有提醒不代表一定没错。

4.3 版定稿后，用 100 篇没有参与训练的中文期刊论文摘要抽查：中译英 100 句，22% 有影响理解的错误；英译中 99 句，15% 有。由 AI 助手对照原文判断，没有请专业译者复核，仅供参考。4.3.2 的翻译部分与 4.3 相同，详见[使用说明](使用说明.md#译文是怎么保证准确的)。

## 反馈问题

译错、漏译或程序出错，请到 [GitHub Issues](https://github.com/anicomplex/Junyi/issues) 提出。写上软件版本（设置页左下角）、原文和软件给出的译文；知道正确译法的话也请写上。Issues 是公开的，还没发表的论文内容请不要贴。

## 源码

| 目录 | 内容 |
|---|---|
| `src/` | 翻译引擎（C++17） |
| `ui/` | 界面（C#、WPF） |
| `data/` | 术语库、字体、语料来源 |
| `models/` | 模型和词典，超过 100 MB 的切成了几块 |
| `corpus/` | 语料、训练数据、考卷 |
| `dev/` | 训练和评测脚本，以及当前进度 |
| `tools/` | 生成词典、字体、模型的工具 |
| `release/` | 4.2 到 4.3.2 的成品存档 |

需要 MinGW-w64 和 .NET SDK 8 或 9，在 Linux、WSL 或 MSYS2 中构建。先运行 `./restore.sh` 还原模型，再运行 `./build.sh`（标准版）或 `./build.sh full`（完整版）。

`main` 上的代码就是 4.3.2 版，翻译部分和 4.3 完全相同。想用自己的句子继续微调模型，见 [`dev/train-win`](dev/train-win)。

## 许可

Copyright 2026 Dragon Jiang

源码公开，禁止商用。代码、界面、文档和自行整理的术语库采用 [PolyForm Noncommercial 1.0.0](LICENSE.md)：可以下载、编译、修改和转发，只限非商业用途；转发时必须保留协议和 [`NOTICE`](NOTICE) 里的署名行。

第三方内容按各自的许可：模型来自 [Mozilla Firefox Translations](https://github.com/mozilla/translations)（MPL 2.0），词典来自 [ECDICT](https://github.com/skywind3000/ECDICT)（MIT），字体为 SIL OFL 1.1。论文摘要和原文的版权归原作者和期刊。详见 [`NOTICE`](NOTICE)。
