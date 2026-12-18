# 应用图标

原创几何 M 字母图标，深色背景与薄荷绿沿用工作台主题。

- `mini-marmoset.svg`：可编辑源图。
- `mini-marmoset.png`：256 × 256 的透明背景窗口图标，通过 Qt 资源加载。
- `mini-marmoset.ico`：包含 16、20、24、32、48、64、128、256 像素尺寸，用于 Windows 可执行文件。
- `app.rc`：CMake 的 Windows 图标资源入口；qmake 通过 `RC_ICONS` 引用同一 ICO。

修改图案时同步更新 SVG、PNG 和 ICO。构建不依赖图像生成工具。
