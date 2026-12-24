# 菌译 4.3.1 成品

- `MycoTrans.exe`：标准版，下载就能用。
- `MycoTrans-Full.exe.0` 到 `.3`：完整版（约 338 MB）。GitHub 单个文件不能超过 100 MB，所以切成了四块。

四块下载到同一个文件夹，在那个文件夹里打开命令提示符（cmd），运行：

```
copy /b MycoTrans-Full.exe.0+MycoTrans-Full.exe.1+MycoTrans-Full.exe.2+MycoTrans-Full.exe.3 MycoTrans-Full.exe
certutil -hashfile MycoTrans-Full.exe SHA256
```

第二行显示的校验值要和 `SHA256SUMS` 里的一致。

## 4.3.1 有什么变化

- 修复：划词弹窗里“又译”后面会出现一个方框。
- 快捷键可以自定义：在“设置 → 快捷键”点“更改”，直接按下想用的组合键。被其他程序占用、和系统或常用快捷键冲突时，会当场说明。
- 首页的孢子印会像菌丝一样缓缓流动，切到别的窗口就停下。
- 翻译和 4.3 完全相同。
