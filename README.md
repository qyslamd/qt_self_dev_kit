# qwidget_new_ui

[![Windows CI](https://github.com/qyslamd/qwidget-new-ui/actions/workflows/windows-ci.yml/badge.svg?branch=main)](https://github.com/qyslamd/qwidget-new-ui/actions/workflows/windows-ci.yml)

最小可 configure 的 Qt 5 项目骨架（Windows + MSVC + Ninja，主要在 MSVC2019 / Qt 5.15.2 上验证）。

## 构建

```bat
build.bat                :: x64 debug
build.bat x64 release
build.bat x86 debug -j 4
build.bat -h
```

产物在 `build/msvc2019-ninja-<arch>-<type>/`，可执行文件 `bin/`，静态库 `lib/`。

## 依赖

- Visual Studio 2019 或 2022（C++ 桌面开发；`build.bat` 优先 VS2019，找不到时回退 VS2022 及更新版本）
- Qt 5.15.2（msvc2019 x64 / x86）
- CMake >= 3.21
- Ninja（PATH 中；没有时脚本会退到 VS 自带的那份）

Qt 安装路径写在 `local.cmake`（不入库，按机器各写各的）。文件缺失时首次
configure 会按 `cmake/template/local.cmake.in` 生成一份并停下，确认路径后重跑。
`.vscode/settings.json` 里的 `qtcmake.qtDir*` 与之保持一致。

## 持续集成与平台支持

GitHub Actions 工作流 `.github/workflows/windows-ci.yml` 在 `windows-2022` 上执行：
安装 Qt 5.15.2（msvc2019_64）、生成 `local.cmake`、执行
`build.bat -a x64 -t relwithdebinfo -j 4`，然后运行全部单元测试
（`ctest -R "_test$"`）和 UI 冒烟测试（`funq_smoke`）。

当前正式支持范围只有 Windows + MSVC + Qt 5.15.2；Linux / macOS 未接入构建和 CI，
不作为可运行平台承诺。代码里保留了部分 Linux 分支（如 `qlitemd` SDK 平台选择与
QWK 主题兜底），不代表已完成适配。

无边框主窗口由随仓库提供的 QWindowKit 1.5.0 实现（静态库，依赖 qmsetup；
归档在 `3rdparty/`，configure 时自动解压并打补丁）。接入方式与踩坑见
`docs/guide/qwindowkit.md`。

主窗口分两层：`MainWindowBase` 管窗口框架（标题栏、标签条、侧栏、重启提示），
`MainWindow` 只登记本应用的页面。做业务时派生基类、用 `AddPage` 换页面即可，
见 `docs/guide/mainwindow-base.md`。

首页是一排卡片：点卡片按需创建对应页面，标签上的叉可以把页面关掉（首页常驻，
不可关闭）。

`样式墙` 页把底座样式表覆盖到的控件按类别摆了一遍，右侧同步显示对应 QSS 原文，
见 `docs/guide/style-gallery.md`。源码面板是只读 `QTextEdit`，配一个轻量的
`QSyntaxHighlighter` 做 CSS 高亮，不引入第三方编辑器。exe 的图标、版本信息与清单由生成的
`app.rc` 携带，见 `docs/guide/windows-rc-icon.md`。

## 测试

```bat
:: 单元测试 + 内嵌 funq 的 UI 测试（funq_smoke / funq_guide / funq_toolbox / funq_toast 等）
ctest --test-dir build/msvc2019-ninja-x86-debug --output-on-failure

:: 只跑 UI 冒烟
ctest --test-dir build/msvc2019-ninja-x86-debug -R funq_smoke --output-on-failure

:: 手动起程序 + 跑探针（调试用）
python tests/ui/funq_app.py --probe tests/ui/probe_smoke.py
```

funq 服务端固定编进程序，ctest 用例通过 TCP 连接、用 QTest 模拟操作，
不碰真实鼠标；已有实例在跑时该用例记为 SKIP。客户端解释器优先用 3rdparty 自带的
embed Python（x64 用 `python-3.8.8-embed-amd64`，x86 用
`python-3.8.8-embed-win32`），不用另装 Python。

funq 的接入与踩坑见 `docs/guide/funq-embedded.md`。

funq 的目标别名表在 `tests/ui/funq_target.alias`，探针用 `client.widget(alias="...")` 定位控件。

### 手动看一次演示（含点击涟漪）

程序打开设置页 → 调试服务 →「运行自动化演示」最省事。想在控制台自己驱动，开两个
PowerShell 窗口，第一条起程序、等窗口出来之后第二条跑探针：

```powershell
$env:QWIDGET_FUNQ="1"; $env:QWIDGET_FUNQ_PORT="9001"; & "D:\trae_workspace\qwidget-new-ui\build\msvc2019-ninja-x86-debug\bin\run_qwidget_new_ui.bat"
```

```powershell
$env:QWIDGET_FUNQ_PORT="9001"; python "D:\trae_workspace\qwidget-new-ui\tests\ui\probe_demo.py" --port 9001 --delay-action 0.9
```

`--delay-action` 是动作之间的停顿（默认 0.9 秒，约等于一次点击涟漪），调小就快进。窗口别被挡住，涟漪和标签
切换都在程序窗口里；控制台会逐步打印走到第几步，最后一行 `DEMO OK`。

单元测试统一用 `cmake/test_helpers.cmake` 的 `add_unit_test(NAME ... SOURCES ...)` 注册：产物进 `build/tests`，自动链接 gtest 并注入 Qt 运行环境，`ENV "KEY=VALUE"` 可追加环境变量。

## 目录

| 路径 | 用途 |
| --- | --- |
| `3rdparty/` | 三方库归档、补丁；解压产物不入库 |
| `cmake/` | CMake 模块与模板 |
| `src/` | 源码（app / tests） |
| `docs/` | 文档：guide / lesson / plan / spec |
| `temp/` | 临时文件，不入库 |
| `dist/` | 打包产物，不入库 |
