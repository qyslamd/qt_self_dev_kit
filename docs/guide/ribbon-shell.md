# SARibbon 第二种窗口壳

## 结论

`qt_self_dev_kit` 共享库同时提供两种顶层窗口壳，由应用层自行选择：

- `MainWindowBase`：原有 QWindowKit 无边框壳（标题栏、标签条、侧栏、重启提示），
  `app/qsdk_gallery` 默认继续使用它。
- `RibbonMainWindowBase`（`src/shell/ribbon_mainwindow_base.h/.cpp`）：以
  `SARibbonMainWindow` 为基类，提供 SARibbon 资源/翻译初始化与主题适配；
  分类、面板、动作和中央内容由应用层建立。不继承 `MainWindowBase`，也不伪造
  标签页或侧栏。

应用层直接 include SARibbon 公共头并调用其 API（例如
`ribbonBar()->addCategoryPage(...)`、`panel->addLargeAction(...)`），库不把
SARibbon 类型封装隐藏。示例见 `app/ribbon_gallery/`。

## 应用侧用法

```cpp
#include "shell/ribbon_mainwindow_base.h"
#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonPanel.h"

class MyWindow : public RibbonMainWindowBase {
public:
    explicit MyWindow(QWidget* parent = nullptr) : RibbonMainWindowBase(parent) {
        auto* bar = ribbonBar();
        auto* category = bar->addCategoryPage(QStringLiteral("文件"));
        auto* panel = category->addPanel(QStringLiteral("常用"));
        auto* action = new QAction(QStringLiteral("打开"), this);
        panel->addLargeAction(action);
        setCentralWidget(new MyCentralWidget(this));
    }
};
```

应用只需要链接 `qt_self_dev_kit`：

```cmake
target_link_libraries(my_app PRIVATE qt_self_dev_kit)
```

库公开传递了 SARibbon 的头文件路径（`SARibbonBar`、`colorWidgets`）与
`SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=1` / `SARIBBON_ENABLE_SNAP_LAYOUT=1`
宏；应用不重复声明 SARibbon 依赖，也不另外链接一份 SARibbon 静态库。

## 依赖与补丁

| 项 | 位置 / 说明 |
| --- | --- |
| 归档 | `3rdparty/SARibbon-2.5.7.zip`（解压到 `3rdparty/SARibbon-2.5.7/`） |
| 补丁 | `3rdparty/patches/SARibbon/0001`–`0012`，由 `cmake/patch_dependencies.cmake` 按序应用 |
| CMake 顺序 | 顶层 `CMakeLists.txt` 在 `QWindowKit::Widgets` 创建之后 `add_subdirectory(SARibbon-2.5.7)` |
| 链接 | MSVC 下加 `/WHOLEARCHIVE:$<TARGET_FILE:SARibbonBar>`，保证所有带导出标记的 SARibbon 目标文件都进入 DLL |
| 构建配置 | `SARIBBON_BUILD_STATIC_LIBS=ON`、`SARIBBON_BUILD_EXAMPLES=OFF`、`SARIBBON_INSTALL_IN_CURRENT_DIR=OFF`、`SARIBBON_ENABLE_SNAPLAYOUT=ON`、`SARIBBON_USE_FRAMELESS_LIB=ON` |

补丁内容：

1. `0001-qt5-only.patch`：锁定 Qt5（避免版本无关查找选中 Qt6）。
2. `0002-bump-cmake-minimum-version.patch`：CMake 最低版本 3.5 → 3.15。
3. `0003-frameless-as-in-tree-target.patch`：把 `find_package(QWindowKit)` 改为
   检查仓库内已有的 `QWindowKit::Widgets` target。
4. `0004-drop-install-export.patch`：去掉 install EXPORT，避免 QWK 目标不在
   export set 里导致安装报错。
5. `0005-static-export-symbols.patch`：静态构建不再定义 `SA_RIBBON_BAR_NO_EXPORT`
   / `SA_COLOR_WIDGETS_NO_DLL`，改为按 `MAKE_LIB` 编译，使静态链接进
   `qt_self_dev_kit.dll` 后 SARibbon 实现符号由 DLL 导出；消费者不定义任何宏，
   默认按 `Q_DECL_IMPORT` 导入。
6. `0006-custom-ribbon-theme.patch`：给 `SARibbonMainWindow` 增加
   `setRibbonThemeStyleSheet(const QString&)`。设置自定义 QSS 后，
   `setRibbonTheme()` 仍更新标签间距、分类高亮、标签基线等布局行为，但不再
   加载内建颜色样式表；传空串恢复内建主题。
7. `0007-static-no-version-rc.patch`：静态构建不再给静态库加 Windows 版本资源，
   否则 `/WHOLEARCHIVE` 整库链接进 `qt_self_dev_kit.dll` 时会触发 LNK1241。
8. `0008-skip-upstream-translation.patch`：静态构建跳过上游自带的
   `lupdate`/`lrelease`，避免构建时回写解压目录里的 `.ts`；翻译改由本库的
   `src/resources/translations` 维护。
9. `0009-close-hover-white-icon.patch`：`SARibbonSystemToolButton` 在关闭键上
   通过 enter/leave 切换图标（QSS 的 `background-image` 在 `:hover` 换不掉），
   图标路径存到 `normalIconPath`/`hoverIconPath` 属性由宿主主题替换。
10. `0010-enable-snap-layout.patch`：默认开启 `SARIBBON_ENABLE_SNAPLAYOUT`，
    Windows 11 系统按钮的 snap layout 走 QWK 原生路径。
11. `0011-expose-window-agent.patch`：在 `SARIBBON_USE_3RDPARTY_FRAMELESSHELPER`
    分支暴露 `framelessWindowAgent()`，让 `RibbonMainWindowBase` 复用 SARibbon 已安装的
    QWK 代理设置 Mica/Acrylic 与 dark-mode，不重复创建代理。
12. `0012-custom-theme-bundle.patch`：新增 `SARibbonCustomTheme` 与
    `setRibbonCustomTheme()`，一次传入展开后的 QSS、分类颜色、标签基线色与明暗标志；
    SARibbon 内部统一处理窗口/系统按钮条样式表、标签间距、代码绘制颜色与关闭键图标，
    不再由宿主多次 `setStyleSheet` 或按 objectName 查子控件。无自定义主题时仍走内建主题。

## 主题适配

- 配色事实来源仍是 `theme_style::ThemePalette` / MD3；不新增平行调色板。
- 功能区专属样式在库资源 `src/resources/styles/ribbon.qss`（通过
  `theme_style::ApplyStyleTokens` 展开），未新增无法展开的 token；
  窗口按钮图标使用按深浅色解析的 `@icon-titlebar-*` 令牌。
- `RibbonMainWindowBase::ApplyRibbonAppearance()` 的顺序：
  1. 重套应用级样式表 `theme_style::ApplyStyleSheet(...)`；
  2. 从 `ThemePalette` 组装 `SARibbonCustomTheme`：展开后的 `ribbon.qss`、
     分类颜色、标签基线色与明暗标志；
  3. 单次调用 `setRibbonCustomTheme()`，由 SARibbon 统一套窗口与系统按钮条样式、
     标签间距、分类高亮/标题颜色、标签基线与关闭键两态图标；
  4. `update()` 触发重绘。
- `ribbon.qss` 用 SARibbon 类型选择器限定范围，并显式覆盖会级联进功能区
  标准控件子类的底座规则（`QMenuBar`、`QTabBar`、`QToolButton`、`QListView`
  等）；普通页面控件仍由 `qss/base/*.qss` 与 `app.qss` 控制。
- 功能区层级参考 `eph2805-new` 的覆盖样式：栏/分类用 `@md-surface-container`，
  面板用 `@md-surface-container-high` + 1px 描边 + `@radius-sm` 圆角卡片，
  面板内按钮组用 `@md-surface-container-highest` + `@radius-sm`，组内按钮和
  功能按钮用 `@radius-xs`（4px），悬停/按下用 `@md-surface-bright-hover/pressed`；
  页签只保留顶部圆角，面板间距 6px。
- 配置 `appearance/theme`、`appearance/accent`、`appearance/ui_font` 或系统
  深浅色变化时自动刷新；应用若在 `qApp` 上重新 `setStyleSheet()`，可以再调用
  `ApplyRibbonAppearance()` 让功能区样式重新生效。
- 窗口材质（`appearance/window_material`：off / mica / acrylic）由
  `RibbonMainWindowBase::ApplyWindowMaterial()` 复用 `framelessWindowAgent()`
  设置 QWK 背景属性与 `dark-mode`，失败时回退 `dwm-blur`；`backdropActive` /
  `backdropEffect` / `windowMaterial` 作为只读属性供 funq 断言。窗口属性
  `backdrop=true` 时 `ribbon.qss` 与示例 `app.qss` 切到 `@glass-*` 令牌。

## 资源与翻译

- SARibbon 的图标和内建 QSS 编在静态库里；`RibbonMainWindowBase` 通过
  `Q_INIT_RESOURCE(SARibbonResource)` 确保链接进 DLL 后资源仍被注册。
- 中文翻译源为 `src/resources/translations/SARibbon_zh_CN.ts`（拷自上游 2.5.7，
  可自行维护），构建期用 `qt5_add_translation` 生成 `.qm` 并嵌入库资源
  `:/translations/SARibbon_zh_CN.qm`；`RibbonMainWindowBase` 首次构造时安装
  `QTranslator`。

## 应用示例与 funq

`app/ribbon_gallery/` 提供可操作示例：

- 功能区建立外观/功能区/视图/示例分类，包含主题、主题色、功能区样式和页面切换；
- 中央内容用 `QStackedWidget` 在示例页与设置页间切换；设置页从 `qsdk_gallery`
  复制裁剪，保留主题、主题色、窗口材质、横幅位置/增长、自绘提示气泡、自定义
  鼠标指针与窗口大小（去掉标签条/缩放/字体/调试服务/日志等 Ribbon 壳不适用的项）；
- `BannerBar`/`BannerHost` 已移到 `src/widgets/banner.*`（默认样式在底座
  `container.qss`），Ribbon 示例把它放在中央内容里并支持横幅位置/增长配置；
- 点击、主题切换与横幅按钮通过 `widgets/toast.h` 的 `ShowToast()` 弹出提示。

`ribbon_gallery` 接入了内嵌 funq 服务端（同 `QSDK_FUNQ` / `QSDK_FUNQ_PORT`），
支持 `--config` 与 `--set`；`tests/ui/ribbon_funq_app.py` 负责拉起隔离配置的实例，
`tests/ui/probe_ribbon.py` 用 funq 验证功能区、横幅/Toast、设置页、主题主题色、
窗口材质与横幅锚点/增长。

## 验证

```bat
build.bat x86 relwithdebinfo -j 8
ctest --test-dir build\msvc2019-ninja-x86-relwithdebinfo -R "ribbon_shell_test|funq_ribbon" --output-on-failure
ctest --test-dir build\msvc2019-ninja-x86-relwithdebinfo --output-on-failure
```

- `ribbon_shell_test`：验证功能区存在、主题样式无未展开 token、深浅切换会刷新样式。
- `funq_ribbon`：通过内嵌 funq 驱动 `ribbon_gallery` 的示例页、Banner/Toast、
  设置页分类、主题/主题色、窗口材质（云母/亚克力/关闭）、横幅位置与增长方向。
- 现有 `qsdk_gallery` 与原功能测试保持通过（共 39 项）。

## 已知边界

- 不支持在同一个窗口实例里运行时切换两种壳；需要两种布局时由应用层分别实现
  窗口类并选择创建哪一个。
- 窗口材质复用 `SARibbonMainWindow` 自己安装的 QWK 代理（已通过补丁 0011
  暴露），库不再重复安装第二个 agent；不支持材质的系统会回退 `dwm-blur`。
- Ribbon 设置页暂不包含界面缩放、界面字体、调试服务与日志项；字号/字体仍可
  通过 `--set` 或配置文件调整。
