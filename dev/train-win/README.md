# 在自己的电脑上微调翻译模型

Windows 11 可用，只用 CPU，不需要独立显卡。内存至少 16 GB，建议 32 GB；硬盘留出 10 GB。

先想清楚要不要练。软件自带的模型已经用仓库里的全部训练句对练过，拿同样的数据再练不会更好。攒到**几千对新的、人工核对过的**中英文句子以后，才值得练。只是个别术语译错，在软件的“术语库”里加一条就行，马上生效。

## 一、准备（只做一次）

1. 安装 [Python](https://www.python.org/downloads/) 3.12，安装时勾选“Add python.exe to PATH”。
2. 下载仓库，把 `dev\train-win` 文件夹复制到一个空间够的地方，在里面新建 `model` 文件夹。
3. 把权重拼好，放进 `model`。在仓库的 `models` 文件夹里打开命令提示符（cmd），运行（把 `D:\train-win` 换成实际位置）：

   ```
   copy /b enzh43.f16.npz.0+enzh43.f16.npz.1+enzh43.f16.npz.2+enzh43.f16.npz.3+enzh43.f16.npz.4+enzh43.f16.npz.5 D:\train-win\model\enzh43.f16.npz
   copy /b zhen43.f16.npz.0+zhen43.f16.npz.1+zhen43.f16.npz.2+zhen43.f16.npz.3+zhen43.f16.npz.4+zhen43.f16.npz.5 D:\train-win\model\zhen43.f16.npz
   ```

   `enzh43` 用来练英译中，`zhen43` 用来练中译英，只练一个方向就只拼一个。

4. 从 `%LOCALAPPDATA%\MycoTrans\data` 复制 `enzh4.src.spm`、`enzh4.trg.spm`、`zhen4.src.spm` 到 `model`（完整版运行过一次才有）。
5. 在 `train-win` 文件夹里打开命令提示符，安装需要的库（这一步要联网，约 200 MB）：

   ```
   pip install torch numpy sentencepiece --index-url https://download.pytorch.org/whl/cpu --extra-index-url https://pypi.org/simple
   ```

## 二、准备句对

用 Excel 整理成两列，第一列原文，第二列译文，一行一句，不要表头。另存为“文本文件（制表符分隔）”，再用记事本打开，另存为 UTF-8 编码，例如 `my.tsv`。

- 练英译中：第一列英文，第二列中文。练中译英：反过来。
- 译文里不能有原文没有的内容。原文没写学名、译文却写了学名的句子要删掉，否则模型会学着编造学名。
- 要用来检验效果的论文，一句都不要放进去。

## 三、训练

```
python train.py en my.tsv my_en
```

`en` 是英译中，中译英写 `zh`。屏幕会显示进度和剩余时间。

- 每 100 步存一次进度（`my_en.ck`，约 2 GB）。中途关机或按 `Ctrl+C` 停下后，运行同一条命令就会接着练。
- 训练时内存占用约 8 GB。
- 用时：5000 对句子练 2 轮，在一台 4 核的 Linux 服务器上约半小时。i5-14400 估计差不多，没有在 Windows 上实测过。
- 验证损失越小越好。如果后面不降反升，说明练过头了，把轮数减到 1：`python train.py en my.tsv my_en 1`。

练完会把旧模型和新模型按 3:7 混合，存成 `my_en.npz`。

## 四、换进软件

1. 转换格式：

   ```
   python export.py my_en.npz enzh4.model
   ```

   中译英写成 `zhen4.model`。转换出来的文件大小必须是 244204608 字节（英译中）或 244332608 字节（中译英），否则软件不认。

2. 退出菌译（右键托盘图标）。打开 `%LOCALAPPDATA%\MycoTrans\data`，先把原来的 `enzh4.model` 复制一份留底，再用新文件替换。
3. 重新打开菌译，用几篇没练过的摘要对照新旧译文。没有变好就换回去。

软件升级或删除这个文件夹后，会恢复自带的模型。
