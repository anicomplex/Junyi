# 菌译 4.3 成品

- `MycoTrans.exe`：标准版，下载就能用。
- `MycoTrans-Full.exe.0` 到 `.3`：完整版（约 338 MB）。GitHub 单个文件不能超过 100 MB，所以切成了四块。

四块下载到同一个文件夹，在那个文件夹里打开命令提示符（cmd），运行：

```
copy /b MycoTrans-Full.exe.0+MycoTrans-Full.exe.1+MycoTrans-Full.exe.2+MycoTrans-Full.exe.3 MycoTrans-Full.exe
certutil -hashfile MycoTrans-Full.exe SHA256
```

第二行显示的校验值要和 `SHA256SUMS` 里的一致。

## 4.3 有什么变化

- 完整版的翻译模型用论文摘要微调过。用 100 篇没见过的论文摘要和 4.2 对比，抽查的句子里影响理解的错误，中译英从 35% 降到 22%，英译中从 25% 降到 15%。详细成绩和说明见[使用说明](../../使用说明.md)。
- 译文里的数字、学名和原文对不上时，会画虚线提醒，指向它可以看到原因。
- 术语库增加到约 7200 条，品种名、地名按拼音或通行写法翻译。
- 设置页加了署名、许可和反馈入口。
