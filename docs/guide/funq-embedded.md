# 内嵌 funq 的 UI 测试

## 结论

funq 的服务端直接编进 `qsdk_gallery.exe`，测试通过 TCP 连上后用 QTest 模拟
点击/输入。整个过程不注入 DLL、不动真实鼠标和前台窗口，可以和人工操作同时进行。
这里的测试对象是本应用界面，funq 只作为操作和观测的驱动工具。

验证过的内容：

- x64 Debug 编译通过；`ctest` 的 funq_smoke 通过
- `python tests/ui/funq_app.py --probe tests/ui/probe_smoke.py`
  能连上、切标签页、拖动标签重排并校验页面跟随，全程不碰真实鼠标

## 依赖与接入

| 文件 | 用途 |
| --- | --- |
| `3rdparty/funq-master.tar.gz` | funq 源码（client 是纯 Python，server 是 C++） |
| `3rdparty/python-3.8.8-embed-amd64.zip` | 随仓库带的 64 位 embed Python，跑客户端用，免装系统 Python |
| `3rdparty/python-3.8.8-embed-win32.zip` | 同上，32 位。32 位 Windows 只能跑 32 位程序，所以两种都带 |
| `3rdparty/patches/funq/*.patch` | 6 个补丁（按功能合并）：CMake/Qt5 集成、Qt5/MSVC 兼容、Python 脚本、拾取日志、拖拽修复、宿主钩子 |
| `3rdparty/googletest-1.17.0.tar.gz` | 单元测试库 |

接法：

0. 解释器优先用 3rdparty 自带的 embed Python，按目标架构选：x64 构建配
   `python-3.8.8-embed-amd64`，x86 构建配 `python-3.8.8-embed-win32`
   （`cmake/funq_tests.cmake` 的 `funq_tests_resolve_python`
   按 `CMAKE_SIZEOF_VOID_P` 判断），都没有才退回系统 Python。
   TCP 客户端本身不挑位数，选同位数是为了兼容 32 位 Windows：Qt5.15.2 仍支持
   Win7，而 32 位 Win7 跑不了 64 位解释器。
1. `cmake/extract_dependencies.cmake` 登记归档；
   `cmake/patch_dependencies.cmake` 登记 `"funq=funq-master"`。
2. `src/funq_embed` 的源码直接编入共享库 `qt_self_dev_kit`（不再产出独立静态库），
   链接 Qt Core/Gui/Widgets/Network/Test；
   对外的 `funq_embed::Server` 是 QObject，提供 `Start(port)`、`Port()` 和
   `ServerStarted` / `ClientCountChanged` 信号，不读配置、不碰界面。
3. 主程序链 `qt_self_dev_kit`，`main.cpp` 在 `QApplication` 之后按环境变量启动：
   `funq_embed::Server::Instance().Start(port)`；环境变量 `QSDK_FUNQ=1`、
   `QSDK_FUNQ_PORT=<port>` 由应用自己解析（兼容旧名 `QWIDGET_FUNQ` /
   `QWIDGET_FUNQ_PORT`），只监听 127.0.0.1，默认关闭。
4. 通用测试基础设施：
   - `src/funq_embed`：内嵌服务端；
   - `app/qsdk_gallery/funq_demo`：应用内一键演示用的 `Runner` 与 `Hud`（命名空间 `funq_demo`）；
   - `tests/ui/funq_kit`：Python 通用辅助包（连接、`wait_for`、
     `scroll_into_view`、下拉选择）与通用 launcher（`launcher.py`）；
   - `cmake/funq_tests.cmake`：构建期集成（`funq_tests_add_probe` 注册 ctest、
     `funq_tests_resolve_python` 选解释器、`funq_tests_copy_runtime` 拷贝运行期
     文件）。
   应用侧只留薄配置：`tests/ui/funq_app.py` 传 `AppConfig`，
   `funq_common.py` 只补本仓页面导航和别名表，探针脚本原样保留。

## 怎么用

ctest 里已注册（找到 Python 时）：funq_smoke / funq_click_pacing / funq_fullscreen /
funq_banner / funq_pages / funq_guide / funq_guide_bridge /
funq_toolbox / funq_toast / funq_ring / funq_tilegrid / funq_settings / funq_controls /
funq_logs / funq_gauges / funq_docs / funq_stylesheet / funq_visual / funq_tooltip /
funq_shell / funq_home / funq_demo / funq_close / funq_ribbon /
funq_alias / funq_md3。
`funq_tetris` / `funq_donut` / `funq_donut_capability` 耗时较长，带 `slow` 标签：
PR CI 用 `-LE slow` 跳过，nightly/手动工作流或 `ctest -L slow` 时运行。

各探针覆盖的能力：

| 探针 | 覆盖内容 |
| --- | --- |
| `probe_smoke.py` | 打开所有页面、标签条切页与拖拽重排、设置页基础控件可访问 |
| `probe_click_pacing.py` | 服务端前置点击反馈：点击返回时实心圆已显示完并清理 |
| `probe_settings.py` | 设置分类翻页、主题与主题色联动（含自定义 hex）、标签外观即时重绘、标签点击涟漪开关、自定义指针开关与尺寸、窗口大小预设、界面缩放重启提示条、调试开关环境变量接管、外部控制提示与客户端计数 |
| `probe_tooltip.py` | 自绘提示气泡拦截真实 ToolTip 事件、点击收起、关闭配置后回退 Qt 默认 |
| `probe_shell.py` | 标题栏置顶、最小化与恢复、左侧栏固定/收起/悬停抽屉 |
| `probe_home.py` | 首页「添加所有页面」「测试添加50个页面」及重复添加警告 Toast |
| `probe_funq_demo.py` | 设置页一键演示拉起 `probe_demo.py`，HUD 显示进度、通过并恢复外观 |
| `probe_close.py` | 标题栏关闭按钮退出应用并释放 funq 端口 |
| `probe_pages.py` | 50 个标签、关闭按钮、标签溢出滚动箭头与自动滚到末尾 |
| `probe_toast.py` | 信息/成功/警告/错误四种 Toast 文案与自动消失 |
| `probe_tetris.py` | 固定种子自动对局：通过 funq 键盘事件读状态、消行与得分 |
| `probe_fullscreen.py` | F11 全屏在水平/垂直标签布局下的标题栏与系统按钮规则 |
| `probe_banner.py` | 横幅增删、锚点与增长方向 |
| `probe_guide.py` / `probe_guide_bridge.py` | 引导演示与外部高亮桥 |
| `probe_donut.py` / `probe_donut_capability.py` | 环形菜单属性面板与像素级自绘能力 |
| `probe_ring.py` | 环形导航页五个页签切换、RadialNavigator 属性面板、MultiRingMenu 与先后天八卦切换交互回显 |
| `probe_tilegrid.py` | 多尺寸磁贴网格：自动排列/自由布局、拖拽重排与回滚、调试覆盖层和落点样式 |
| `probe_controls.py` | 控件库：进度条族、日期/时间/日历选择器与弹层、图表切换、实时曲线与平滑滚动参数 |
| `probe_stylesheet.py` | 样式表外观：左侧 QListView 十三个分类与右侧 QStackedWidget 切换，逐页校验树/表格/列表/按钮/勾选/输入/容器/文本/菜单/进度/滚动条/选项卡/窗口展示页的内容与交互 |
| `probe_logs.py` / `probe_gauges.py` / `probe_docs.py` | 日志面板、仪表盘页、文档中心页的交互检查 |
| `probe_ribbon.py` | SARibbon 窗口壳（`ribbon_gallery`）页面/主题/横幅/设置页驱动 |
| `probe_visual.py` | 视觉回归：抓取 MD3 控件预览在亮/暗主题下的位图并与 `tests/ui/golden/visual/` 基准比较 |
| `probe_alias_health.py` | 别名表健康检查：语法/重复检查，打开所有页面后逐个验证 `funq_target.alias` 路径可解析（条件别名列入可选清单） |
| `probe_md3_interaction.py` | MD3 控件真实交互：点击按钮/复选/单选/开关、拖拽滑块、键盘输入、弹出菜单点选、分段按钮点击 |

为方便外部断言，外壳与共享组件补了少量只读属性或带参槽：

- `MainWindowBase` 的只读属性：`darkTheme`、`chromeColor`、`alwaysOnTop`、
  `customCursorActive`、`customCursorSize`、`tabPosition`
- `MainWindow` 的只读属性 `automationClientCount` 与槽 `ApplyWindowSize`（按宽高恢复自定义尺寸）
- `MainWindowBase::HoverSidePanel`（funq 无法投递 Enter/Leave）与
  `MainWindowBase::RestoreWindow`（funq 的 `call_slot` 只能传一个 QVariant，调不了无参 `showNormal`）
- `TooltipBubble::TriggerFor`：向指定 objectName 的控件投递真实 ToolTip 事件

```bat
ctest --test-dir build/msvc2019-ninja-x86-relwithdebinfo --output-on-failure
ctest --test-dir build/msvc2019-ninja-x86-relwithdebinfo -R funq_smoke --output-on-failure

:: 快速探针集（与 Windows CI 一致，可并行）
ctest --test-dir build/msvc2019-ninja-x86-relwithdebinfo -L funq -LE slow -j 4 --output-on-failure

:: 手动起程序并跑冒烟探针（不抢鼠标；程序留在后台）
python tests/ui/funq_app.py --probe tests/ui/probe_smoke.py

:: 手动跑俄罗斯方块自动对局
python tests/ui/funq_app.py --probe tests/ui/probe_tetris.py

:: 换端口 / 先杀掉旧实例
python tests/ui/funq_app.py --port 9002 --kill

:: 更新视觉基准图（只改基准，不比较）
set FUNQ_UPDATE_GOLDEN=1 && set QT_SCALE_FACTOR=1
python tests/ui/funq_app.py --isolated-config --stop-after-probe --probe tests/ui/probe_visual.py
```

ctest 用例用 `--skip-if-running --stop-after-probe --isolated-config`：端口已被占用时以 77
退出记为 SKIP（按端口判断，不再因为别的端口有实例就跳过，因此 `ctest -j` 可以并行）；
测试结束按端口定位并停掉自己拉起的实例，不会误杀其它并行探针。`--isolated-config`
会让 launcher 在 `temp/funq-config/port-<端口>/qsdk_gallery.ini` 建一份空的临时配置，
通过 `--config` 传给被测程序，探针改写主题、主题色、窗口尺寸等都落在临时 INI，不再
碰用户的真实配置；测试结束后临时文件删除。手动跑 `funq_app.py --probe ...` 时也可以
加这个参数。

### 失败留证与视觉回归

- **失败留证**：探针抛异常/断言失败时，launcher 在停掉被测程序前会重新连接并保存现场到
  `temp/funq-failures/<探针名>-port<端口>/`：`error.txt`（异常堆栈）、`config.ini`、
  `app.log`（被测程序 stdout/stderr）、`widgets.json`（控件树与属性）、所有可见顶层
  窗口的截图（如 `MainWindow.png`）。被测程序运行期输出同时保存在
  `temp/funq-logs/<探针名>-port<端口>.log`。`actions/upload-artifact` 会在 CI 失败时
  上传这些目录，配合 `LastTest.log` 排查。
- **视觉回归**：`probe_visual.py` 用 `widget.grab()` 抓取 MD3 控件预览页，比较基准图
  `tests/ui/golden/visual/*.png`；固定窗口尺寸 `1180x760` 与 `QT_SCALE_FACTOR=1`。
  基准缺失时失败并提示用 `FUNQ_UPDATE_GOLDEN=1` 生成；差异超过阈值（默认通道容差 16、
  差异像素比例 2%，可用 `FUNQ_VISUAL_TOLERANCE` / `FUNQ_VISUAL_MAX_DIFF_RATIO` 调整）
  时把 `actual.png` / `expected.png` / `diff.png` 写到 `temp/funq-visual-failures/<name>/`。
- CI：`.github/workflows/windows-ci.yml` 跑快速集合并上传失败现场；
  `.github/workflows/funq-full.yml` 每天定时（及手动触发）跑含 slow 的全量探针；
  Linux CI 在 Xvfb 下跑快速集合，排除 `funq_visual`（Windows 视觉基准）以及
  `funq_click_pacing`、`funq_guide_bridge`（平台反馈节奏/顶层窗口时序敏感）。

写自己的探针：

```python
import funq_common

client = funq_common.connect()
paths = funq_common.flatten(client.widgets_list())
# 标签条按 objectName 找（顶部/左侧/右侧位置不同，树里的路径也不同，用后缀匹配）
path = next(p for p in paths if p.endswith("main-tabs"))
tabs = client.widget(path=path)
tabs.set_current_tab("设置")          # 按文字切页
print(tabs.tab_texts())                # 所有标签文字
```

单元测试：

```bat
ctest --test-dir build/msvc2019-ninja-x64-debug --output-on-failure
```

## 目标别名表

`tests/ui/funq_target.alias` 是随源码维护的别名表，格式 `友好名 = 控件路径`，
UTF-8、`#` 开头为注释。`funq_common.connect()` 默认加载它，探针里可以直接写：

```python
board = client.widget(alias="tetris_board")
client.widget(alias="tetris_start_button").click()
```

路径为什么稳定：`MainWindowBase` 给中央区与内容容器固定了 objectName
（`central-area` / `content-area`），页面栈叫 `content-stack`，各页面与设置页
控件也都有 objectName，所以顶部标签与左/右侧标签布局下路径完全一致。

标签条本身会搬家（标题栏 / 左侧面板），别名表留了 `tabs_top`、`tabs_left`
两条；需要位置无关时仍按 `main-tabs` 后缀扫描。新增页面或控件时顺手补一条，
探针就不用再拼长路径。

## 坑与对策

1. **`widgets_list()` 会把隐藏页也列出来。** 判断"切页成功"不能看某个控件在不在
   树里，要读属性：`QStackedWidget.currentIndex`、按钮的 `checked` / `visible`。
2. **标签条按 objectName 定位，tab 按文字操作。** 只有一个 `QTabBar`（名字
   `main-tabs`），位置由配置 `appearance/tab_position` 决定（顶部 / 左侧 / 右侧），
   形状不同但对象名不变。用 funq 的 `TabBar` 模型：`tab_texts()` 列标签、
   `set_current_tab("设置")` 切页，再读页面栈的 `currentIndex` 断言。
3. **端口被占用时服务端起不来，但程序照常运行。** 先 `--kill` 或换端口；
   `funq_app.py` 会先检查端口再启动。
4. **funq 自带的拖拽模拟不会设置 `buttons()`。** `QTabBar` 的拖动重排靠
   `event->buttons()` 判断左键是否按住，默认永远不触发。本仓的
   `patches/funq/0005-drag-fixes.patch` 把按下/移动事件的 buttons
   补成 `LeftButton` 后，探针才能用 `drag_n_drop` 覆盖标签重排。改标签移动
   逻辑时记得连带跑这条用例（探针末尾会拖第一个标签到末位并检查页面跟随）。
5. **拖拽的中间移动事件按窗口堆叠找控件，窗口被挡就全丢。** funq 用
   `qApp->widgetAt(全局坐标)` 决定移动事件发给谁。被测窗口不在最前时
   （比如测试机前台开着别的窗口），返回的是别的程序的控件，`QTabBar` 收不到
   移动事件，顺序永远不变，而切页、点按钮这些直接投递给控件的操作都正常。
   症状很迷惑：同一条用例时过时不过。
   对策：`patches/funq/0005-drag-fixes.patch` 让同一窗口内的拖动改走
   `源控件所在窗口->childAt()`，不再依赖窗口堆叠；跨窗口拖动仍走 `widgetAt`。
   验证方法：`start notepad` 让记事本盖住被测窗口，再手动跑 `probe_smoke.py`，
   打补丁前卡在「拖动标签没有改变顺序」，打补丁后输出 `SMOKE OK`。
6. **探针失败也要收尾。** `funq_app.py` 的 `--stop-after-probe` 放在
   `try/finally` 里执行；否则探针抛异常会留下后台实例，后续运行全卡在
   「端口已被占用」，看起来像另一个 bug。
7. **`funq_embed::Server::Instance().Start(port)` 必须在 `QApplication`
   构造之后、GUI 线程调用。** 服务端自己要跑 Qt 事件循环和 QTest。
8. 内嵌模式不需要 Python 位数与被测程序一致——那是注入模式的要求；这里只是
   TCP + JSON。
9. **`funq_app.py` 不带 `--build` 时按最近构建时间挑 run_*.bat。** 多个构建
   目录共存时仍建议显式传
   `--build build/msvc2019-ninja-x86-relwithdebinfo`（相对当前目录，在仓库根目录
   执行即可），避免误跑到旧的调试二进制。

## 一键演示（应用内）

设置页 → 调试服务卡片里有个「运行自动化演示」按钮。点下去之后：

1. 服务端没在跑就地开一个（端口 9040），不用先改配置再重启
2. 用 `QProcess` 拉起 `bin/funq/probe_demo.py --port <端口> --delay-action 0.9`
3. 探针反过来用 funq 驱动应用：切页、点开关、点按钮、看 Toast、读棋盘状态
4. 每一步通过 `reportStatus` 打到浮层，右下角的进度列表跟着往下走
5. 探针的 stdout/stderr 实时汇进同一个框，结束时再看退出码写「通过/失败」

这条链路演示的就是「没有 tour 时外部脚本也能驱动应用」：应用自己不动，
全靠外面的 Python 客户端指挥。

**进度为什么是浮层而不是页面内的一块**：演示一开始探针就会切到别的页面，
放在设置页里的进度必然被藏起来。浮层是独立顶层窗口（`Qt::Tool` + 无边框），
钉在主窗口右下角，切到哪一页都看得见；它同时兼任 funq 的回传口。
用 `Qt::Tool` 而不是 `WindowStaysOnTopHint`：前者只压在所属主窗口之上，
后者在 Alt+Tab 切走之后还挂在所有窗口前面。

四个部件：

| 部件 | 位置 | 职责 |
| --- | --- | --- |
| `funq_embed::Server` | `src/funq_embed` | 内嵌服务端与连接信号 |
| `funq_demo::Runner` | `app/qsdk_gallery/funq_demo/demo_runner.*` | 演示脚本进程：启动、流式输出、超时收尾 |
| `funq_demo::Hud` | `app/qsdk_gallery/funq_demo/demo_hud.*` | 顶层浮层：进度、输出、状态，暴露 `reportStatus` 槽 |
| `FunqDemoPanel` | `app/qsdk_gallery/pages/settings/funq_demo_panel.*` | 应用薄配置：拼 `Spec`（解释器、脚本、端口、节奏）并调用 `Hud::Run` |

两个约束值得知道：

- **解释器路径是构建期写死的**（`cmake/funq_tests.cmake` 的 `funq_tests_resolve_python`
  统一挑：优先 3rdparty 自带的 embed 版），应用用编译宏 `APP_FUNQ_PYTHON` 接住；
  运行期可用 `QSDK_FUNQ_PYTHON` 覆盖
- **演示脚本随 exe 走**：`funq_tests_copy_runtime` 在 POST_BUILD 把
  `tests/ui/`（含 `funq_kit` 和别名表）和 funq 客户端包一起
  拷到 `bin/funq/`，运行期只认这个目录，不再依赖源码树

演示通过设置页控件切换主题、主题色与标签位置，会写当前配置文件，结束时在
`finally` 里恢复原值；ctest 下走临时配置隔离，不会动用户真实 INI。界面上用来
观察的别名是 `funq_demo_hud`（顶层窗口，路径就是 `funq-demo-hud`）与
`funq_demo_start_button`。

## 手动跑一遍演示

不开浮层、纯控制台驱动（效果一样，进度只打在控制台）。以下命令在仓库根目录执行：

```powershell
$env:QSDK_FUNQ="1"; $env:QSDK_FUNQ_PORT="9001"; & ".\build\msvc2019-ninja-x86-debug\bin\run_qsdk_gallery.bat"
```

```powershell
$env:QSDK_FUNQ_PORT="9001"; python tests\ui\probe_demo.py --port 9001 --delay-action 0.9
```

浮层只有在应用里点过「运行自动化演示」才存在；控制台直接跑时探针找不到它会退回
纯文本输出，不影响驱动。

探针切页用的是**鼠标点标签**，不是改 `currentIndex`——演示要看得到"点在哪"。标签条
不对外暴露 `tabRect`，所以主窗口留了一个 `Q_INVOKABLE TabRect(index)` 给它，探针拿
到矩形后在中心做一次零距离拖拽（funq 没有按坐标点击的命令，按下+松开即等价）。

## 被控制时的提示条

提示条是一条普通横幅（`#funq-notice`），由 `MainWindow` 订阅 funq 回调后调
`AddBanner` 加进来；壳层不认识 funq。两种状态：

| 时机 | 文案 | 配色 |
| --- | --- | --- |
| 服务端已监听、还没人连 | 调试服务已开启：127.0.0.1:<端口>，外部工具可以连接并操作本应用 | 浅琥珀 |
| 外部客户端连上 | 您的应用正在被外部自动化工具控制 | 深琥珀 |

字体居中，靠 `QLabel` 的 palette/QSS 上色，切主题即时生效。用户不该在不知情的情况下
被脚本操作，所以这条提示没有开关，服务端一开就会出来；所有客户端断开后退回上一句。

横幅容器跨布局重建存活，切标签位置不会把提示丢掉；文案由回调更新，服务端关掉
时用 `RemoveBanner` 摘掉。

funq 自己不发连接事件，这个信号是补出来的：
`3rdparty/patches/funq/0006-host-hooks.patch` 给 `Funq` 加了
`instance()` 和 `clientsChanged(int count)`——连上和断开都发，带着当前客户端数。
`funq_embed::Server` 把它转成 `ClientCountChanged` / `ServerStarted` 信号，界面
用 `connect` 订阅。

计数而不是"连过没有"是踩过才知道的：第一版用了个粘住的布尔值，客户端断开后
横幅一直挂着"正在被控制"，回不到"调试服务已开启"。

版面结构上有个约束：横幅组挂在 `content-area` 的一头，页面栈仍是它的直接子控件，
父链保持 `content-area::content-stack`，funq 的稳定路径不会变。提示条的路径是
`content-area::banner-host::funq-notice`。

竖标签时侧栏是浮层，内容列用一个左内边距（`UpdateContentInset`）把横幅和页面栈
一起推开。早期这里是一个只给页面栈占位的空控件，横幅没在它后面，左半边就压在
侧栏下面——从界面上看是提示文字被切掉了开头。

## 控件拾取模式（PICK）

设置页 → 调试服务卡片里的「控件拾取模式（PICK）」开关控制这个功能，配置键是
`dev/pick_enabled`，默认关闭，切换即时生效，重启后会按配置恢复。

开启后按住 **Ctrl+Shift** 并左键点击任意界面控件，`PickFormatter` 会把控件
路径与 Qt 元对象属性打印到控制台，并在 `QGraphicsView` 场景里附带图形项信息：

```text
WIDGET: `MainWindow::central-area::...::settings-custom-tooltip` (pos: 12, 18)
    objectName: settings-custom-tooltip
    enabled: true
    ...
```

输出同时写入 `stdout` 和 `qInfo()`。Windows 下 `app/qsdk_gallery/CMakeLists.txt` 的
`qsdk_gallery` 不再使用 `WIN32` 子系统，而是控制台程序，启动后会带一个
命令行窗口，拾取结果可以直接在窗口里看到；关闭主窗口时命令行一起退出。

实现上，`funq_embed::PickMode` 把上游 funq 自带的 `Pick` + `PickFormatter`
挂到 `QApplication` 的全局事件过滤器上：只观察 Shift+Ctrl 左键按下，不消费
事件，因此拾取不会改变控件的正常点击行为。它不占用 funq 的 TCP 服务端端口，
可以和内嵌测试服务端同时开启；不需要像服务端那样重启，设置页开关直接调用
`Start()` / `Stop()`。

测试方面，`pick_mode_test` 直接向控件发送带不同修饰键的鼠标事件，断言只有
Shift+Ctrl 会触发拾取输出、输出里包含完整控件路径和属性、`Stop()` 后不再输出；
`funq_settings` 探针会切换设置页开关并检查 `MainWindow.pickModeActive` 与
运行时状态一致。

## 点击反馈节奏

外部驱动的点击反馈是一个独立的静态实心圆圈，不再使用扩散涟漪动画。整体链路分成“服务端前置反馈”和“客户端兼容等待”两层：

- `funq_embed::Server::Start()` 自动安装 `ClickFeedback`；应用端暴露只读属性 `feedbackEnabled`、`activeCount` 和 `preClickWait`，funq 别名是 `click_feedback`
- 外部点击反馈默认固定启用；仅 `QSDK_CLICK_FEEDBACK=0/false/off` 可关闭（给追求测试速度的开发者用），不再通过配置/设置页开关
- `cmake/funq_tests.cmake` 给所有 ctest 探针默认注入 `QSDK_CLICK_FEEDBACK=0`（仅 `funq_click_pacing` 用 `KEEP_CLICK_FEEDBACK` 设回 1）；GUI 设置页的「运行自动化演示」不传该变量，保持默认开启
- `funq_kit.session.connect(..., pace=True)` 会检查 `preClickWait`：为 true 说明被测程序已经在服务端等完反馈，客户端不再重复等待；老程序没有该属性时仍走 `activeCount` 轮询兼容路径

### 点击前反馈钩子

反馈触发在 funq 服务端投递鼠标事件之前（补丁 `0014-click-feedback-hook.patch`）：

- `Funq` 暴露 `ClickFeedbackHook`，`mouse_click()`（覆盖 `widget_click`、列表项/表头/图形项点击）和 `DragNDropResponse` 按下前调用 `Funq::notifyClickFeedback(target, globalPos)`
- `funq_embed::Server::Start()` 把 `ClickFeedback::Show(widget, globalPos)` 接到该钩子，应用 `main.cpp` 不再显式安装/注册
- `ClickFeedback::Show` 在目标顶层窗口添加实心圆后进入本地 `QEventLoop`，首帧绘制完成（`firstFramePainted`）后保持约 90ms 再隐藏并返回；首帧迟迟不出现时 250ms 超时兜底
- 目标顶层窗口未激活或已最小化时直接跳过，不显示实心圆也不等待：用户切到其它程序后，浮层不会盖到别的窗口上
- 钩子返回后 funq 才投递 Press/Release，因此控件动作发生在实心圆消失之后，单次点击延迟约 100ms
- `ClickFeedback` 的 `eventFilter` 不再从 `MouseButtonPress` 反推反馈，只观察宿主窗口的显隐、移动、销毁与激活变化；宿主失去激活时立即清掉正在显示的反馈

### 反馈浮层的窗口形态

`ClickFeedback` 是不依附主窗口的独立无边框顶层窗口（`Qt::Tool | FramelessWindowHint | WindowTransparentForInput | WindowDoesNotAcceptFocus`，半透明、`WA_TransparentForMouseEvents`、`WA_ShowWithoutActivating`）：

- 点击事件落在哪个顶层窗口（主窗口、模态/非模态对话框），浮层就换到那个窗口的 `frameGeometry()` 并 `raise()` 盖住它；旧窗口的反馈圆清掉
- 应用级事件过滤器同时观察当前宿主的 `Move/Resize/Show/Hide/Close/WindowStateChange/WindowActivate/WindowDeactivate/Destroy`，随宿主显隐、最小化隐藏、失去激活和收尾
- 命中换算用 `globalPos - host->frameGeometry().topLeft()`，不要用浮层自己的 `mapFromGlobal`：顶层窗口隐藏期间 `setGeometry` 还没同步到原生窗口位置，连续换宿主时会算偏
- `click_feedback_test` 用 Windows `GW_HWNDPREV` 断言浮层在宿主/对话框之上，用 `WindowFromPoint` 断言点击穿透；并验证 `Show()` 会等实心圆显示结束才返回
- 构造时 `winId()` 预建原生窗口，`AddFeedback()` 主动 `update()`；`paintEvent` 只画静态实心圆，不做周期重绘
