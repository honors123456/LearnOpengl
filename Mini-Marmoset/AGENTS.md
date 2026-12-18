# Mini-Marmoset

## 定位与边界

Qt 5.12 / C++17 / OpenGL 学习合集。单个应用目标包含六个实验类模块，共用 Qt Quick 工作台；具体渲染算法由各项目实现。未接入的数据与渲染结果必须明确标记，不能展示模拟性能值。

## 目录与入口

- `ui/workbench.qrc`：QML 资源入口，由根 `.pro` 和 CMakeLists.txt 直接引用。
- `Logging/Logging.pri`、`Geometry/Geometry.pri`：日志和几何工具的独立 qmake 模块入口；对应 CMakeLists.txt 管理各自构建配置。
- `Logging/Logger.h`：基于本地 `D:/spdlog` 的共享日志类，在创建应用后初始化，接管 Qt/QML 日志；构建路径用 `MARMOSET_SPDLOG_DIR` 覆盖。
- `main.cpp`：应用启动、日志初始化、命令行解析和 QML 加载；QML 类型在引擎加载前注册。
- `ui/`：主题、工作台、参数编辑和视口接入契约。
- `Geometry/`：仅头文件的 CPU 网格、数值材质与 OBJ 读取；用法和支持范围见 `docs/GEOMETRY.md`。
- `{Pbr_lab,Deferred_lab,Ssao_lab,Gpu_lab,Shadow_lab,Profile_lab}/`：各自的实验类、模块定义及渲染扩展位置。
- `assets/`：共用模型、材质与环境资源的放置约定。
- `Mini-Marmoset.pro`：唯一 qmake 入口，生成一个工作台程序，在界面中切换六个模块。
- 每个 lab 的同名 `.pri` 管理该模块的 qmake 源码、头文件和依赖，由根 `.pro` 引用。应用入口为根 `main.cpp`，主界面为 `ui/main.qml`；各 lab 使用同名类，不包含程序入口。
- `docs/ARCHITECTURE.md`：模块接入、线程边界和构建导航。
- `docs/PRODUCT.md`：用途与范围；`docs/DESIGN.md`：已实现 UI 规范；`docs/ROADMAP.md`：状态与验证记录。

## 工程约束

项目 `.h/.cpp` 全部使用 GB2312，其他文本文件使用 UTF-8。MSVC 使用系统代码页 936 读取无 BOM 的 GB2312 源码，并通过 `/execution-charset:utf-8` 设置执行字符集；不要传 `/source-charset:gb2312`（Clang 代码分析不支持）或用 `/utf-8` 覆盖源码字符集。其他机器构建前须确认系统非 Unicode 代码页为 936。写入中文注释时须显式指定编码，不能依赖编辑器自动检测。模块特有算法放在模块内部，出现真实复用后再提取公共能力。QML 不直接访问 OpenGL 资源；六个 lab 类继承 `QQuickFramebufferObject`，由 `main.cpp` 注册到 `Marmoset.Labs 1.0`，通过各模块 QML 的 `viewportComponent` 接入；参数与实验索引经 `Renderer::synchronize()` 同步。

## 验证入口

以 README 的 CMake 命令构建 Mini-Marmoset 目标；运行程序检查模块切换、实验选择、参数编辑/重置和窄窗口布局。`qmllint` 只提供静态证据，界面结论须依据运行截图。可执行文件和运行日志统一放入根 `bin/`，构建中间文件统一放入根 `build/`；临时脚本与截图放入 `.tmp/<task>/`。

几何工具通过 `BUILD_GEOMETRY_TESTS=ON` 开启 CPU 回归，运行 `ctest --test-dir <build-dir> -C Debug --output-on-failure`。工具使用现有 GLM，不依赖 Qt 或 GL 上下文；不要在其中添加 GPU 资源所有权。
