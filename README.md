# qt-self-dev-kit

[![Windows CI](https://github.com/qyslamd/qt_self_dev_kit/actions/workflows/windows-ci.yml/badge.svg?branch=main)](https://github.com/qyslamd/qt_self_dev_kit/actions/workflows/windows-ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

Qt 5 Widgets 自研控件与桌面框架集合，共享库产物为 `qt_self_dev_kit`（`qt_self_dev_kit.dll`）。
当前应用示例有 `app/qsdk_gallery`（`qsdk_gallery.exe`，传统无边框窗口壳）与
`app/ribbon_gallery`（`ribbon_gallery.exe`，SARibbon 功能区窗口壳）。当前主要在
Windows + MSVC + Ninja + Qt 5.15.2 上验证。

## 目录

| 路径 | 用途 |
| --- | --- |
| `src/` | 共享库源码：`config`、`logging`、`theme`、`widgets`、`shell`、`tour`、`qt_markdown_view`、`funq_embed`、`resources` |
| `app/` | 多个 gallery 应用；`app/qsdk_gallery/`（传统壳）与 `app/ribbon_gallery/`（Ribbon 壳） |
| `tests/` | C++ 单元测试与 funq UI 探针 |
| `3rdparty/` | 三方库归档、补丁；解压产物不入库 |
| `cmake/` | CMake 模块与模板 |
| `docs/` | 文档：guide / lesson / plan / spec |
| `temp/` | 临时文件，不入库 |
| `dist/` | 打包产物，不入库 |

## 共享库

- CMake 目标：`qt_self_dev_kit`，别名 `qt_self_dev_kit::core`
- 产物：`bin/qt_self_dev_kit.dll` 与 `lib/qt_self_dev_kit.lib`
- 导出宏：`QT_SELF_DEV_KIT_API`（库内定义 `QT_SELF_DEV_KIT_LIBRARY`）
- 公开头沿用 `src/` 下前缀：`config/`、`logging/`、`theme/`、`widgets/`、`shell/`、`tour/`、
  `qt_markdown_view/`、`funq_embed/`
- `funq_embed`、`tour`、`qt_markdown_view` 都编入共享库，不再单独产出静态库
- 基础 QSS（`src/resources/styles/base`）、通用图标和 `window-bar` 资源由库提供；
  `app.qss`、页面图标、字体、文档和 `app.rc` 由应用提供

应用侧只需要：

```cmake
target_link_libraries(qsdk_gallery PRIVATE qt_self_dev_kit)
```

库内状态复杂类使用 PIMPL / d-pointer（`ConfigManager`、`MainWindowBase`、`TitleBar`、
`TooltipBubble`、`TourOverlay`、`QtMarkdownView` 等），头文件不暴露实现数据成员；
不承诺近期稳定二进制 ABI。

## 构建

```bat
build.bat                :: x64 debug
build.bat x64 release
build.bat x86 debug -j 4
build.bat -a x86 -t relwithdebinfo -j 8
build.bat -h
```

产物在 `build/msvc2019-ninja-<arch>-<type>/`，可执行文件在 `bin/`，导入库在 `lib/`。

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

共享库提供两种顶层窗口壳，由应用层选择：

- `MainWindowBase` 管窗口框架（标题栏、标签条、侧栏、重启提示），
  `MainWindow` 只登记本应用的页面；派生基类、用 `AddPage` 换页面即可，
  见 `docs/guide/mainwindow-base.md`。
- `RibbonMainWindowBase` 基于随仓库提供的 SARibbon 2.5.7（静态链接进共享库），
  应用直接 include SARibbon 公共头并建立分类/面板/动作与中央内容；主题、样式与
  中文翻译由库适配，见 `docs/guide/ribbon-shell.md`。

首页是一排卡片：点卡片按需创建对应页面，标签上的叉可以把页面关掉（首页常驻，
不可关闭）。

`样式墙` 页把底座样式表覆盖到的控件按类别摆了一遍，右侧同步显示对应 QSS 原文，
见 `docs/guide/style-gallery.md`。源码面板是只读 `QTextEdit`，配一个轻量的
`QSyntaxHighlighter` 做 CSS 高亮，不引入第三方编辑器。exe 的图标、版本信息与清单由生成的
`app.rc` 携带，见 `docs/guide/windows-rc-icon.md`。

## 配置与命令行

- 命令行：`--config <file>`、`--set key=value` / `--set=key=value`（应用层解析）
- 环境变量：`QSDK_FUNQ`、`QSDK_FUNQ_PORT`（兼容旧名 `QWIDGET_FUNQ`、`QWIDGET_FUNQ_PORT`）；
  库主题入口仍支持 `QWIDGET_THEME`、`QWIDGET_ACCENT`
- 应用名改为 `qsdk_gallery` 后，首次启动会把旧 `qwidget_new_ui` 的默认 INI 复制到新路径
- 日志：Qt-free 核心 + Qt 桥；`log/level`、`log/format/*`、`log/redact` 即时生效，
  `log/dir`、`log/max_file_size`、`log/max_file_count`、`log/keep_days` 重启生效；
  默认目录 `AppLocalDataLocation/logs`，设置页「日志」分类可改级别/格式与打开日志面板；
  敏感信息脱敏默认开启，详见 `docs/guide/logging.md`

详见 `docs/guide/config.md`。

## SARibbon 依赖

- 归档：`3rdparty/SARibbon-2.5.7.zip`，configure 时解压；
- 补丁：`3rdparty/patches/SARibbon/0001`–`0003`，按功能合并：
  - `0001-in-tree-build.patch`：Qt5 锁定、CMake 最低版本、QWindowKit in-tree
    target、去掉 install EXPORT、静态库符号导出、静态构建跳过版本资源与上游翻译、
    默认开启 Win11 snap layout；
  - `0002-custom-theme-and-window-agent.patch`：自定义主题入口、QWK 窗口代理暴露、
    `SARibbonCustomTheme` 聚合主题；
  - `0003-close-button-hover-icon.patch`：关闭键 hover 白叉与两态图标属性；
- 静态链接进 `qt_self_dev_kit.dll`，应用只链接 `qt_self_dev_kit` 即可使用 SARibbon
  公共 API；默认启用 QWindowKit 无边框集成与 Win11 snap layout；
- `BannerBar`/`BannerHost` 与 `ShowToast` 都在 `widgets/`，两种窗口壳和示例页共用；
- 功能区样式在库资源 `src/resources/styles/ribbon.qss`，中文翻译在
  `src/resources/translations/SARibbon_zh_CN.ts`。

接入细节与已知边界见 `docs/guide/ribbon-shell.md`。

## 测试

```bat
:: 单元测试 + 内嵌 funq 的 UI 测试（funq_smoke / funq_guide / funq_toolbox / funq_toast 等）
ctest --test-dir build/msvc2019-ninja-x86-relwithdebinfo --output-on-failure

:: Ribbon 窗口壳主题/资源测试与 funq 驱动的 ribbon_gallery 探针
ctest --test-dir build/msvc2019-ninja-x86-relwithdebinfo -R "ribbon_shell_test|funq_ribbon" --output-on-failure

:: 只跑 UI 冒烟
ctest --test-dir build/msvc2019-ninja-x86-relwithdebinfo -R funq_smoke --output-on-failure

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
PowerShell 窗口（都在仓库根目录执行），第一条起程序、等窗口出来之后第二条跑探针：

```powershell
$env:QSDK_FUNQ="1"; $env:QSDK_FUNQ_PORT="9001"; & ".\build\msvc2019-ninja-x86-debug\bin\run_qsdk_gallery.bat"
```

```powershell
$env:QSDK_FUNQ_PORT="9001"; python tests\ui\probe_demo.py --port 9001 --delay-action 0.9
```

`--delay-action` 是动作之间的停顿（默认 0.9 秒，约等于一次点击涟漪），调小就快进。窗口别被挡住，涟漪和标签
切换都在程序窗口里；控制台会逐步打印走到第几步，最后一行 `DEMO OK`。

单元测试统一用 `cmake/test_helpers.cmake` 的 `add_unit_test(NAME ... SOURCES ...)` 注册：产物进 `build/tests`，自动链接 gtest 并注入 Qt 运行环境，`ENV "KEY=VALUE"` 可追加环境变量；Windows 下测试 `PATH` 会自动包含 `bin/` 以加载 `qt_self_dev_kit.dll`。

## 许可证

本仓库自有代码使用 MIT 许可证，见 [LICENSE](LICENSE)。第三方组件沿用各自许可证，归档与补丁位于 `3rdparty/`。
