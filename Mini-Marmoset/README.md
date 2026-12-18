# Mini-Marmoset

PBR 视口支持按住鼠标左键拖动环绕、滚轮调整观察距离；俯仰范围为 ±65°，距离范围为 7～17。交互参数经 `synchronize()` 传入渲染线程，绘图继续使用显式 OpenGL 调用。

使用 Qt 5.12、QML 和 C++17 构建的 OpenGL 学习工作台。单个应用使用根 `main.cpp` 入口，六个实验分别由同名 C++ 类组织，共享实验导航、参数编辑、视口承载与诊断界面。

| 模块类 | 模块目录 | 实验 |
|---|---|---|
| `PbrLab` | `Pbr_lab/` | PBR / IBL |
| `DeferredLab` | `Deferred_lab/` | Deferred |
| `SsaoLab` | `Ssao_lab/` | SSAO |
| `GpuLab` | `Gpu_lab/` | GPU Simulation |
| `ShadowLab` | `Shadow_lab/` | Shadow |
| `ProfileLab` | `Profile_lab/` | Profiling |

工作台可以在顶部切换六个模块。各模块已接线独立的 `QQuickFramebufferObject` 视口，通过 `synchronize()` 接收参数和实验索引；当前只清屏，实验算法仍待接入，性能区不展示虚构数据。

## 构建与运行

参数滑条支持点击轨道定位或拖动手柄调整，交互区域高 40px；也可以使用同组数值输入框精确设置参数。

应用使用深色薄荷绿 M 字母图标，窗口图标通过 Qt 资源加载；qmake 和 CMake 均配置了 Windows 可执行文件图标。源图及多尺寸 ICO 位于 `assets/icons/`，维护说明见 [图标说明](assets/icons/README.md)。

环境：Windows、CMake 3.20+、Visual Studio C++ 工具链，以及 Qt 5.12+ 的 Quick、Qml、Gui、QuickControls2 组件。以下 Qt 路径对应当前开发机，其他机器替换 `CMAKE_PREFIX_PATH`。

```powershell
cmake -S . -B build/workbench -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=C:/Qt/Qt5.12.12/5.12.12/msvc2017_64
cmake --build build/workbench --config Debug --parallel 4
& ./bin/Mini-Marmoset.exe
```

用 Qt Creator 打开根 `CMakeLists.txt`，运行 `Mini-Marmoset` 目标。

### qmake

根 `.pro` 通过 `include()` 引用日志、几何工具和各 lab 的 `.pri`。日志由 `Logging/Logging.pri` 管理，几何工具由 `Geometry/Geometry.pri` 管理，根工程直接引用 `ui/workbench.qrc` 管理 QML 资源。模块新增源码、头文件和依赖写入对应 `.pri`；qmake 使用根 `main.cpp`，加载 `ui/main.qml`。CMake 同样构建单个 `Mini-Marmoset` 目标，各 lab 的类通过模块 CMakeLists.txt 加入应用。

用 Qt Creator 打开根 `Mini-Marmoset.pro`，构建单个 `Mini-Marmoset` 工作台。默认进入 PBR，可在界面切换六个模块。全部 QML 位于 `ui/`，各实验目录与 `.pro` 同级。

命令行请使用 MSVC 开发者环境，并确保相应 Qt Kit 的 qmake 位于 PATH：

```powershell
New-Item -ItemType Directory -Force build/qmake | Out-Null
Push-Location build/qmake
qmake ../../Mini-Marmoset.pro "CONFIG+=debug" "CONFIG-=debug_and_release"
nmake
Pop-Location
& ./bin/Mini-Marmoset.exe
```

可执行文件统一输出到项目根 `bin/`；对象文件、MOC、RCC、PDB 等中间文件位于 `build/`，qmake 按 debug/release 隔离。Qt Creator 的构建目录应设为项目内 `build/qmake`，CMake 构建目录使用 `build/workbench`。Debug 与 Release 使用同一个可执行文件路径，后构建的版本会覆盖前一个。GLM 路径可用 `MARMOSET_GLM_INCLUDE_DIR=<path>` 覆盖。

Qt 的 `bin` 应位于运行环境的 `PATH` 中；这不代表程序已经完成独立分发打包。当前工作台构建不需要 GLAD、GLM 或 OpenCV。

## 工作台操作

- 顶部切换模块，左侧或视口上方选择实验；`Ctrl+1..6` 快速切换。
- 参数显示允许范围，无效输入恢复原值并解释原因；连续参数支持滑块，随机种子使用整数输入，实例数量提供常用档位。切换模块保留本次会话参数。
- “实验列表”和“参数”切换侧栏；窄窗口默认收起实验列表。
- 底部查看渲染阶段、接入说明和性能状态；`Ctrl+D` 展开或收起。
- 拖动左右分隔条调整侧栏宽度，拖动诊断面板顶部调整高度；分隔条获得键盘焦点后可用方向键调整。紧凑窗口默认收起诊断区。
- 点击“专注视口”或按 `Ctrl+Shift+F` 临时隐藏侧栏和诊断区，按 `Esc` 返回原布局。
- 实验选择器下方显示实验目标；未接入算法时，视口明确说明参数尚不影响画面。
- 各模块视口只清屏；“辅助网格”状态供后续支持 `showGuides` 属性的视口组件读取，当前没有可显示的网格。

## 接入与验证

从各 lab 的同名 C++ 类和 `ui/{Pbr,Deferred,Ssao,Gpu,Shadow,Profile}Module.qml` 开始扩展，具体接入契约、线程边界和目录职责见 [架构文档](docs/ARCHITECTURE.md)。当前项目状态见 [docs/ROADMAP.md](docs/ROADMAP.md)，界面规范见 [docs/DESIGN.md](docs/DESIGN.md)。

CPU 几何工具位于 `Geometry/`：`MeshGenerator.h` 生成球、圆盘、立方体、圆环、平面、地形、圆柱和圆锥，并提供纯数值材质；`ObjLoader.h` 读取多边形 OBJ。两者仅头文件，使用项目已有 GLM；使用示例、支持边界和测试入口见 [几何工具文档](docs/GEOMETRY.md)。

UI 回归使用 Qt 自带 `qmltestrunner`，不需要新增测试依赖：

```powershell
qmltestrunner -input tests/ui
```

截图示例：先创建输出目录，再运行 `Mini-Marmoset.exe --capture <absolute-file.png>`；`--compact` 使用 1080 × 720 窗口，`--module 0..5` 指定初始模块。输出目录必须存在。


## 日志

`Logging/Logger.h` 使用本地 `D:/spdlog` 的头文件模式，不依赖预编译库。qmake 可用 `MARMOSET_SPDLOG_DIR=<path>`，CMake 可用 `-DMARMOSET_SPDLOG_DIR=<path>` 覆盖路径。

程序在创建应用并设置名称后初始化日志，Qt 的 `qDebug/qInfo/qWarning/qCritical` 和 QML 日志写入同一文件。默认位置为可执行文件旁的 `logs/Mini-Marmoset.log`，即项目 `bin/logs/Mini-Marmoset.log`。每个文件上限 5 MB，保留 3 个备份，记录时间、级别和线程 ID；info 及以上立即刷新。初始化失败时不替换 Qt 日志处理器。

```cpp
#include "Logger.h"

Logger::info(QStringLiteral("PBR module initialized"));
Logger::warning(QStringLiteral("Texture missing: %1").arg(path));
Logger::error(QStringLiteral("Framebuffer creation failed"));
```

`Logger::initialize(directory)` 支持显式指定目录，须在主线程、启动工作线程前调用；成功初始化后再次调用保持原配置。当前只提供日志记录，不代表渲染算法已接入。

## 文件编码

项目 `.h/.cpp` 使用 GB2312，其他文本使用 UTF-8。MSVC 默认按系统代码页 936 读取无 BOM 的 GB2312 源码，使用 `/execution-charset:utf-8` 保持运行字符串为 UTF-8。不要传入 Clang 不支持的 `/source-charset:gb2312`。此构建配置要求系统非 Unicode 代码页为 936，未验证 Clang 对磁盘 GB2312 文件的直接编译。编辑源码或中文注释时须按此规则保存。

OpenGL 函数统一通过 Qt 的 `QOpenGLFunctions`／`QOpenGLExtraFunctions` 获取，不加载 GLAD，也不依赖 GLFW。为保留 OpenGL 学习过程，PBR 显式调用 `glGen*`、`glBind*`、`glBufferData` 和 `glDelete*` 管理 VAO、VBO、EBO，不使用 Qt 的缓冲区对象封装。球体顶点属性位置为位置 0、法线 1、UV 2。`Shader` 的创建、使用、移动赋值和销毁须在所属或共享 OpenGL 上下文为当前上下文的渲染线程执行；VAO 的操作须使用创建它的上下文。
