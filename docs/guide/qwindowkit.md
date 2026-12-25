# QWindowKit 无边框窗口接入

## 结论

主窗口已改为无边框窗口：标题栏自绘（标题 + 业务控件扩展区 + 置顶/最小化/
最大化/关闭），没有菜单栏。拖动、双击最大化、边缘缩放、Win11 贴靠布局都由
QWindowKit 的原生窗口代理处理，没有自写 `WM_NCHITTEST` 逻辑。

SARibbon 第二种窗口壳也复用同一份 `QWindowKit::Widgets` 静态库，但无边框代理由
`SARibbonMainWindow` 自己安装和管理，`RibbonMainWindowBase` 不再安装第二个 agent；
窗口材质通过 SARibbon 补丁暴露的 `framelessWindowAgent()` 复用该代理，详见
[ribbon-shell.md](ribbon-shell.md)。

验证过的内容：

- x64 / x86 Debug 均编译链接通过（QWindowKit 编成静态库，无 DLL 需要分发）
- 窗口截图确认没有系统标题栏，自绘标题栏在窗口顶边
- `IsZoomed` 确认最大化/还原生效；物理点击最小化按钮后 `IsIconic` 为真
- 在扩展区临时放一个按钮，真实鼠标点击能触发（`WM_NCHITTEST` 返回 `HTCLIENT`）

## 依赖来源与入库方式

| 文件 | 用途 |
| --- | --- |
| `3rdparty/qwindowkit-1.5.0.tar.gz` | 无边框窗口库（Apache-2.0） |
| `3rdparty/qmsetup-4a3ff82.tar.gz` | QWindowKit 的构建期依赖（不随源码包提供） |
| `3rdparty/patches/QWindowKit/0001-qmsetup-source-dir.patch` | 把 QWindowKit 里写死的 `qmsetup/` 子模块路径指向 `3rdparty/qmsetup-4a3ff82` |

归档解压产物（`3rdparty/qwindowkit-1.5.0/`、`3rdparty/qmsetup-4a3ff82/`）不入库，
`.gitignore` 已有规则；删除目录后重新 configure 会自动再解压，补丁靠
`.patch_applied_*` 标记保持幂等。

## 怎么接的

1. `cmake/extract_dependencies.cmake`：在 `DEPENDENCY_ARCHIVES` 里登记两个归档。
2. `cmake/patch_dependencies.cmake`：在 `PATCH_TARGETS` 里登记
   `"QWindowKit=qwindowkit-1.5.0"`。
3. 顶层 `CMakeLists.txt`：解压/打补丁之后 `add_subdirectory(3rdparty/qwindowkit-1.5.0)`，
   只开 widgets、静态库、不编示例/文档。
4. `app`：链接 `QWindowKit::Widgets`；`MainWindow` 里创建
   `QWK::WidgetWindowAgent` 并 `setup(this)`。系统按钮用自己的 `SystemButton`
   （`src/shell/systembutton.*`，`QToolButton` 加三套图标状态；图标在
   `TitleBar::CreateButton` 里按 `CurrentAccentPalette().text` 重染，和标题
   文字同色）；
   标题栏是自写的 `TitleBar`——示例的 `WindowBar` 菜单槽只接受 `QMenuBar`，
   不方便塞任意控件，所以没有沿用。
5. 双击标题栏最大化不需要额外代码：QWindowKit 的命中测试把标题栏空白区
   交给系统当 caption 处理，双击走的是 Windows 原生行为。

## 往标题栏加控件

用 `MainWindow::AddTitleBarWidget()`，不要自己往布局里插：

```cpp
auto* button = new QPushButton(QStringLiteral("设置"), this);
AddTitleBarWidget(button);  // 加进扩展区并放行鼠标事件
```

它内部做两件事：把控件追加到 `TitleBar` 的扩展区布局；调用
`window_agent_->setHitTestVisible(widget, true)`。少了第二步，控件会被标题栏的
拖动区域吞掉——点击变成拖窗口。

## 坑与对策

1. **必须先设 `set(QT_VERSION_MAJOR 5)` 再 `add_subdirectory`。** qmsetup 的
   `qm_find_qt` 在 `QT_VERSION_MAJOR` 未定义时会做「版本无关查找」，那个查找认
   `QT_DIR`，与本仓 local.cmake 只给 `Qt5_DIR` 的写法容易对不上。
2. **qmsetup 是在 configure 阶段编译安装的**（`qm_install_package`）。第一次
   configure 会多花几十秒，之后走缓存；换构建目录会再花一次。
3. **`AA_DontCreateNativeWidgetSiblings` 必须设在 `QApplication` 构造之前**，
   否则无边框窗口的兄弟控件会各自创建原生句柄，标题栏拖动/命中测试会异常。
4. **标题栏区域默认只负责拖动**，里面的业务控件默认收不到鼠标事件。扩展控件
   必须走 `MainWindow::AddTitleBarWidget()`（内部 `setHitTestVisible`）；系统按钮
   由 `setSystemButton` 注册后自动可点，不用额外处理。
5. **图标亮度跟着主色走**：系统按钮的图标是白色线稿，在代码里按
   `CurrentAccentPalette().text` 重染（和标题文字、侧栏固定按钮同一套规则），
   深色主色用白图标、浅色主色用深图标，不再各备一套深浅资源。
6. **样式表的标题栏选择器是 `#title-bar`**（`TitleBar` 的 objectName）。若换回
   示例的 `QWK::WindowBar`，命名空间类要写 `QWK--WindowBar`，`QWK::WindowBar`
   匹配不到。
7. **不要用 `WS_CAPTION` 样式位判断有没有无边框。** QWindowKit 的做法是保留样式位、
   在 `WM_NCCALCSIZE` 里把客户区扩展到整个窗口，所以视觉上没有系统标题栏，但
   `GetWindowLong(GWL_STYLE)` 仍能看到 `WS_CAPTION`。判断以截图/实际表现为准。
8. 第一次编译若报找不到 `QWKWidgets/widgetwindowagent.h`，先确认
   `QWINDOWKIT_BUILD_WIDGETS` 是 ON 且 add_subdirectory 真的执行了。

## 窗口材质与样式分层

开启 `appearance/window_material` 后，主窗口带动态属性 `backdrop="true"`，
QWK 原生材质铺在窗口背后；样式表只要不画不透明底色，材质就能透出来。材质
模式通过令牌维度进入主题解析，而不是在样式表里到处写覆盖值：

1. `ThemeManager` 从全局配置 `appearance/window_material` 读取请求档位，传给
   `theme_style::ApplyStyleSheet()`；后者把档位写进 `qApp` 的动态属性
   `windowMaterial`，并解析出 `ThemePalette` 里的玻璃令牌。
   `CurrentThemePalette()` 读取同一个属性，自绘控件因此拿到和 QSS 一致的颜色。
2. `MainWindowBase::ApplyWindowMaterial()` 与 `RibbonMainWindowBase::ApplyWindowMaterial()`
   只负责本窗口的 QWK 原生材质：请求 `mica`/`acrylic-material`，失败或 Win10
   退回 `dwm-blur`，并维护 `backdropActive` / `backdropEffect` 与 `backdrop` 属性；
   窗口的实际回退状态不再传给全局主题。
3. 云母与亚克力切换时 `backdrop` 仍然为真，窗口记录上一次实际生效的档位
   `applied_material_`，档位变化时只刷新本窗口局部表现。

### 玻璃令牌

`MaterialMode` 有 `Off / Mica / Acrylic` 三档。`Off` 时所有玻璃令牌保持不透明，
与原实色等价；开启材质后按档位与深浅主题取不同 alpha：

| 令牌 | `ThemePalette` 字段 | 用途 | 云母（深 / 浅） | 亚克力（深 / 浅） |
| --- | --- | --- | --- | --- |
| `@glass-canvas` | `glass_canvas` | 页面滚动容器、舞台大底 | 150 / 174 | 182 / 202 |
| `@glass-card` | `glass_card` | QSS 卡片、磁贴、分区容器 | 56 / 72 | 84 / 100 |
| `@glass-soft` | `glass_soft` | 强调色染底玻璃（软色磁贴、提示卡） | 84 / 100 | 104 / 120 |
| `@glass-panel` | `glass_panel` | 页内浮起的自绘面板（图表、环形菜单面板等） | 196 / 212 | 222 / 236 |

取值依据：云母取的是桌面壁纸，画面稳定，可以更透；亚克力会随窗口背后的内容
变化，读文字时背景一直在动，所以给更高的不透明度。浅色主题在深色壁纸上比
深色主题更容易发灰，浅色档统一比深色档更实一点。四档透明度按层级递增，卡片
叠在页面容器上、面板叠在卡片上，合成后的不透明度逐层提高，不会出现多层半透明
叠得比实色还闷的情况。

### 样式表分层

| 层级 | 样式做法 |
| --- | --- |
| 窗口壳 | 主窗口、标题栏、侧栏透明；侧栏悬停抽屉例外，仍用 `@md-surface` 实色，避免下面的文字透出来 |
| 页面容器 | `QScrollArea[pageScroll="true"]` 用 `@glass-canvas`，配 1px 描边 |
| 页面卡片 | `#settings-card`、`#about-card`、`#controls-catalog-panel`、`#controls-stage-panel`、`#controls-inspector-panel`、`#tetris-side-card`、`#donut-panel`、各 `*-stage` 等用 `@glass-card` + 1px 描边；`#guide-target-card` 用 `@glass-soft` |
| 控件与弹层 | 输入框、按钮、下拉列表、日期/时间/日历弹层、Toast、tooltip 保持实色；它们是独立顶层窗口或需要稳定对比度的操作件 |

实现要点：

- 覆盖规则统一挂在 `QMainWindow[backdrop="true"]` 后代选择器下；关闭材质时属性变
  `false`，规则自动失效，原有实色样式不受影响。
- 设置页内部还有一层分类滚动区，也带 `pageScroll="true"`。它在外层页面容器里，
  必须单独覆盖成透明，否则两层半透明叠加会把材质又盖回去。
- 顶层弹层（`Qt::Popup`、`ToolTip`）不是主窗口后代，既不会被这些规则命中，
  也不该透明：它们背后没有主窗口材质，透明后直接露出桌面。
- 材质下侧栏是透明底，`side-pin-button` 的 `:checked` 不能沿用 PRESSED 态的
  `@md-primary-pressed`：那是深色图标读不清的色值，换任何强调色都会发暗；
  统一改成与设置页选中项一致的 `@md-secondary-container`，悬停用 `@glass-card`。

### 接入的自绘控件

- `TileCard`：`Surface` 磁贴用 `glass_card`，`Soft` 磁贴用 `glass_soft`；
  `Accent` 磁贴保持强调色实底，作为主要入口不降对比度。
- `RealtimePlotWidget`：绘图区和数据点圆心改用 `glass_panel`。
- `BaguaWheel`：外层环带用 `glass_card`，八卦环带用 `glass_soft`，内圈仍用
  半透明 `surface_alt`。
- `MultiRingMenu`：环形菜单轨道底色用 `glass_panel`。
- `RadialNavigatorV1`：圆盘背景、按钮底色与中心开关用 `glass_panel`。
- `TetrisBoardWidget`：棋盘底用 `glass_panel`，网格和方块颜色不变。
- 这些控件都监听 `StyleChange` / `PaletteChange` 触发重绘，材质切换时即时
  更新；`Off` 模式仍走原来的实色分支，不改变无材质时的外观。
- 输入框、开关、按钮、日期/时间/日历等操作件和弹层不接玻璃令牌，保持实色。

验证方法：系统截图（`ImageGrab.grab`）抓不到 QWidget 背后的原生材质，必须用
`SetWindowPos(HWND_TOPMOST)` 把主窗口置顶后抓屏幕区域；在云母/亚克力与亮/暗
主题下各截一次设置页、控件库、首页磁贴、磁贴网格、俄罗斯方块和环形菜单
各标签，确认云母比亚克力更透、材质能从页面容器和卡片里透出、自绘磁贴与面板
跟着换肤色且文字控件仍清楚。`funq_settings`、`funq_controls`、`funq_toolbox`、
`funq_ring`、`funq_tilegrid`、`funq_pages`、`funq_shell`、`funq_home`、
`funq_smoke` 通过。

## 换图标/改主题

- 图标在 `src/resources/window-bar/`，登记在 `src/resources/core.qrc`；
- 主题样式在 `src/resources/styles/base/`（基础样式）与 `app/qsdk_gallery/resources/styles/app.qss`（产品样式），
  启动时由 `ThemeManager` 调用 `ApplyStyleSheet` 从 exe 旁的 `qss/` 读入并做令牌替换；
- 新增资源记得同步 qrc 清单，AUTORCC 会自动重新生成。
