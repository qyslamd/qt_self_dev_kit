# QWindowKit 无边框窗口接入

## 结论

主窗口已改为无边框窗口：标题栏自绘（标题 + 业务控件扩展区 + 置顶/最小化/
最大化/关闭），没有菜单栏。拖动、双击最大化、边缘缩放、Win11 贴靠布局都由
QWindowKit 的原生窗口代理处理，没有自写 `WM_NCHITTEST` 逻辑。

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
4. `src/app`：链接 `QWindowKit::Widgets`；`MainWindow` 里创建
   `QWK::WidgetWindowAgent` 并 `setup(this)`。系统按钮用自己的 `SystemButton`
   （`src/app/shell/systembutton.*`，`QToolButton` 加三套图标状态；图标在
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

## 换图标/改主题

- 图标在 `src/app/resources/window-bar/`，登记在 `src/app/resources/app.qrc`；
- 主题样式在 `src/app/resources/styles/`（`app.qss` 与 `base/*.qss`），
  启动时由 `ApplyStyleSheet` 从 exe 旁的 `qss/` 读入并做令牌替换；
- 新增资源记得同步 qrc 清单，AUTORCC 会自动重新生成。
