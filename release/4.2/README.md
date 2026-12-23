# 菌译 4.2 成品

- `MycoTrans.exe`：标准版，下载就能用。
- `MycoTrans-Full.exe.0` 到 `.3`：完整版（约 338 MB）。GitHub 单个文件不能超过 100 MB，所以切成了四块。

四块下载到同一个文件夹，在那个文件夹里打开命令提示符（cmd），运行：

```
copy /b MycoTrans-Full.exe.0+MycoTrans-Full.exe.1+MycoTrans-Full.exe.2+MycoTrans-Full.exe.3 MycoTrans-Full.exe
certutil -hashfile MycoTrans-Full.exe SHA256
```

第二行显示的校验值要和 `SHA256SUMS` 里的一致。
