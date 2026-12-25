# SARibbon 第二种窗口壳设计

日期：2026-12-23　状态：阶段 A–D 已实施（2026-12-25 升级到 SARibbon 2.11.0）
目标仓库：`qt_self_dev_kit`
目标平台：当前项目正式支持的平台（Windows + MSVC + Qt 5.15.2）
参考资料：`eph2805-new`（SARibbon 2.5.7 静态接入、补丁集与 Ribbon 主题实现）、
`qt-cmake-base-env`（更早的 SARibbon 接入经验）。

## 1. 背景与目标

`qt_self_dev_kit` 已将通用控件、主题和现有窗口框架封装进共享库。现有
`MainWindowBase` 基于 `QMainWindow` 与 QWindowKit，提供标题栏、标签页、侧栏和横幅。

本规格要求将 SARibbon 集成到同一个共享库，作为第二种可供应用选择的顶层窗口壳。
由 `app/` 下的具体程序决定使用哪种壳以及如何组织自己的窗口内容。两种壳共用主题
事实来源和通用控件，但不要求拥有相同的导航结构或窗口功能。

## 2. 设计决策

1. `qt_self_dev_kit` 同时编译和提供现有壳与 SARibbon 壳。
2. 应用层负责选择壳。库不根据配置自动替应用选择窗口布局。
3. 现有 `MainWindowBase` 的接口和行为保持不变。
4. SARibbon 壳是独立的窗口基类，不继承现有 `MainWindowBase`，也不伪装成其
   标签页/侧栏实现。
5. 两种壳都可以在同一进程中使用，但每个顶层窗口只能有一个窗口代理。
6. SARibbon 配色必须来自库现有 `ThemePalette`/MD3 主题系统，不新增平行的调色板。
7. 本工作不要求支持运行时在同一个窗口实例中切换两种壳。若应用需要运行时选择，
   应分别实现两种窗口，再由应用层决定创建哪一种。

### 2.1 已确认的实施决策（2026-12-23）

- **公开头策略**：应用允许直接 include SARibbon 公共头并调用其分类、面板、动作 API，
  不要求库把 SARibbon 类型完全封装隐藏；库只提供窗口基类、主题适配和导出保障。
- **导出策略**：静态构建的 SARibbon 通过补丁以 `SA_RIBBON_BAR_MAKE_LIB` /
  `SA_COLOR_WIDGETS_MAKE_LIB` 编译进 `qt_self_dev_kit`，符号由 DLL 导出；
  消费者不定义 `NO_EXPORT`，默认按 `Q_DECL_IMPORT` 导入。应用仍只链接
  `qt_self_dev_kit`。
- **自定义主题路径**：在 SARibbon 侧补一个最小 API（自定义样式表入口），
  保留 `setRibbonTheme()` 的标签间距/分类高亮/标签基线等行为，但不让内建
  QSS 覆盖 kit 主题；代码绘制颜色再由 `RibbonMainWindowBase` 按
  `ThemePalette` 显式设置。
- **QSS 级联**：参考 `etest-demo` 的做法，在应用级样式表之后让 Ribbon 主题
  重新生效（窗口级/功能区级样式表优先于 `qApp` 样式表），并明确覆盖会级联的
  `QMenuBar`、`QTabBar`、`QToolBar`、`QToolButton`、`QListView` 等规则。
- 补丁节奏：先移植早期接入的 0001–0004（Qt5 锁定、CMake 最低版本、
  QWindowKit in-tree target、去掉 install EXPORT），再补导出、自定义主题、
  静态构建资源/翻译等；2.11.0 已吸收旧边框色与窗口材质逻辑，并改用系统按钮
  自绘 glyph。2026-12-25 升级后合并保留 `0001`–`0002`，见
  `docs/guide/ribbon-shell.md`。
- **应用落点**：新建独立示例 `app/ribbon_gallery`，不改 `app/qsdk_gallery` 的
  默认壳与既有行为。
- **翻译**：引入上游 `SARibbon_zh_CN.ts`，在构建期编译为 `.qm` 并嵌入资源，
  由 Ribbon 示例或库层装载。

## 3. 目标结构

```mermaid
flowchart TB
    App["app/ 应用：选择顶层窗口壳并组织业务内容"]
    Theme["theme_style：ThemePalette / MD3 / QSS token"]
    Existing["MainWindowBase：QWK 标题栏、标签、侧栏、横幅"]
    Ribbon["RibbonMainWindowBase：SARibbon 功能区与中央内容"]
    QWK["QWindowKit：无边框窗口代理"]
    SARibbon["SARibbon：功能区控件与 Ribbon 窗口"]

    App --> Existing
    App --> Ribbon
    Existing --> Theme
    Ribbon --> Theme
    Existing --> QWK
    Ribbon --> SARibbon
    SARibbon --> QWK
```

SARibbon 壳可以使用 SARibbon 已支持的 QWindowKit 无边框集成。它应由 SARibbon
负责安装和管理该窗口的代理；不得再由 `RibbonMainWindowBase` 或应用重复安装
`QWK::WidgetWindowAgent`。

## 4. 共享库职责与 API 边界

### 4.1 现有壳

- 保持 `src/shell/mainwindow_base.h/.cpp` 的现有职责、公开 API 和运行行为。
- 不为了支持 Ribbon 而删减或重命名 `AddPage`、标签、侧栏、横幅等接口。
- 现有 gallery 默认继续使用该壳，除非应用代码明确改为 Ribbon 壳。

### 4.2 新增 Ribbon 壳

- 在 `src/shell/` 增加独立的导出基类，建议命名为
  `RibbonMainWindowBase`；命名可按项目现有约定调整。
- 基类以 `SARibbonMainWindow` 为窗口基础，提供库内需要的主题适配和通用窗口行为。
- 通过 `QT_SELF_DEV_KIT_API` 导出，遵循复杂状态使用 PIMPL/d-pointer 的项目约定。
- 不强制提供 `AddPage`、标签关闭、侧栏抽屉等现有壳专属 API。
- Ribbon 分类、面板、动作和中央内容的具体布局由应用层建立。
- 对应用公开的 SARibbon 访问方式应足以让应用添加分类、面板和动作；不要让应用
  依赖 SARibbon 未经封装的私有实现。

### 4.3 应用层选择

应用层可以在自己的窗口类中直接选择基类：

```cpp
class MainWindow : public RibbonMainWindowBase {
    // 由应用创建 Ribbon 分类、面板和中央内容
};
```

如果应用要保留两种布局，可分别实现两个顶层窗口类，再由应用层工厂或启动逻辑
选择实例。库不负责读取应用配置来决定窗口类型。

不得通过让一个派生类同时继承 `MainWindowBase` 与 `SARibbonMainWindow` 来复用壳；
两者都是顶层窗口结构，不应形成多重 QWidget 继承。

## 5. 主题适配要求

### 5.1 单一配色来源

- 主题颜色、明暗模式和主题色继续由 `theme_style::ThemePalette`、
  `ResolveThemePalette()` 和 `ApplyStyleTokens()` 统一解析。
- 新增的 Ribbon 样式应使用现有 MD3/语义 token，并加入库的主题刷新流程。
- 不在 SARibbon adapter、gallery 或业务页面中另行计算主色、深浅色或状态色。
- 主题切换、主题色切换后，Ribbon 壳的样式与自绘颜色必须同步刷新。

### 5.2 SARibbon 内建主题

SARibbon 的 `setRibbonTheme()` 不仅设置颜色样式，还会更新标签间距、分类高亮色和
标签基线等行为。其内建样式表可能覆盖应用级 QSS。因此不得只在应用层追加一份
QSS 并假设它一定能覆盖内建主题。

SARibbon 补丁必须提供可维护的自定义主题路径，使库能够：

- 禁止内建颜色样式覆盖 kit 的主题样式；
- 保留 Ribbon 必要的布局/尺寸行为，或由 adapter 明确设置相应行为；
- 将分类高亮、标签基线等由代码绘制或显式赋值的颜色也接到 `ThemePalette`；
- 在主题刷新时替换 Ribbon 样式并触发必要的重绘。

实现可以使用 SARibbon 的自定义样式 API，或为其增加最小的补丁 API。具体 API
名称由实现者确定，但不能把 SARibbon 内建主题颜色硬编码进 kit 的 MD3 主题系统。

### 5.3 QSS 资源与级联

- Ribbon 专属样式应与现有样式资源分层，建议单独放置 Ribbon QSS 文件。
- 通过现有 token 展开机制生成最终 QSS。
- 选择器应尽量限定在 SARibbon 控件或 Ribbon 壳专属 objectName，避免改变普通
  `QMenuBar`、`QListView`、`QScrollBar` 等应用控件。
- 验证应用级样式表与 SARibbon 窗口/控件级样式表的优先级；不可依赖偶然的加载顺序。
- 样式表中不得新增无法展开的 kit token；主题测试应能发现未替换 token。

## 6. SARibbon 依赖与补丁管理

- 将固定版本的 SARibbon 源码归档放入 `3rdparty/`，并登记到现有解压流程。
- 参考 `qt5-cmake-base-env` 的 SARibbon 2.5.7 接入经验和补丁集，包括 Qt 版本
  兼容、QWindowKit in-tree target 接入和不需要的安装导出规则；迁移前必须核对补丁
  适用的上游版本，不得盲目复制或覆盖上游源码。
- 在 `cmake/patch_dependencies.cmake` 中逐个应用补丁；补丁应最小、可重复应用，
  并保留上游版本和本地改动的对应关系。
- CMake 中先创建 `QWindowKit::Widgets` target，再配置和添加 SARibbon 子项目。
- 将 SARibbon 静态库及必要依赖链接进 `qt_self_dev_kit` 共享库，确保最终应用不需要
  另行链接一份 SARibbon 或 QWindowKit。
- 新增 SARibbon 公共头文件所需的 include 路径和 target 依赖必须通过库的公开接口
  正确传递。
- 必须解决 SARibbon API 经 `qt_self_dev_kit` 共享库供应用调用时的符号导出。SARibbon
  默认静态构建会定义 `SA_RIBBON_BAR_NO_EXPORT`；若不调整导出宏，应用层即使能包含
  SARibbon 头文件，也可能无法链接其分类、面板等 API。实施前先做最小消费者验证，
  再确定补丁如何让 SARibbon 实现符号由 `qt_self_dev_kit.dll` 导出、消费者从该 DLL
  导入。不得通过在应用中再静态链接一份 SARibbon 来掩盖导出问题。
- 保留 SARibbon 上游许可证、版权和必要的第三方声明。

## 7. 明确不在本次范围内

- 替换或重写现有 QWindowKit 壳。
- 让 Ribbon 壳复制现有标签页、侧栏抽屉或横幅的交互行为。
- 在同一个窗口实例中运行时切换基类或重建窗口壳。
- 改造主题系统或引入第二套独立配色配置。
- 将 `qt5-cmake-base-env` 中的认证、崩溃捕获、日志等应用基础设施一并迁入。
- 承诺新增 Linux、macOS 或 Qt 6 支持；本次以项目当前正式支持环境为准。

## 8. 实施阶段

### 阶段 A：依赖接入

1. 确认 SARibbon 版本、许可证和补丁基线。
2. 添加归档与补丁，调整解压、打补丁和顶层 CMake 顺序。
3. 构建 SARibbon 子项目，并确认它使用仓库已有的 QWindowKit target。
4. 验证 `qt_self_dev_kit` 能链接并产出共享库。

### 阶段 B：主题试验

1. 梳理 SARibbon 内建主题对样式表、分类颜色和标签基线的设置。
2. 实现自定义主题路径及 kit 侧的 Ribbon token 样式。
3. 用 gallery 验证浅色、深色、主题色变化和高 DPI 下的可读性。
4. 确认切换主题时没有应用级 QSS 与控件级 QSS 互相覆盖的问题。

### 阶段 C：库 API 与应用样板

1. 增加并导出 Ribbon 窗口基类。
2. 在 gallery 中增加一份 Ribbon 窗口实现，展示分类、面板、动作和中央页面。
3. 保持现有 gallery 主窗口或现有壳的默认选择不变；应用代码应能明确选择另一种。
4. 验证 QWindowKit 代理只有 SARibbon 集成负责安装，没有重复初始化。

### 阶段 D：回归与文档

1. 运行现有构建、单元测试和 UI 探针，确认旧壳无回归。
2. 对 Ribbon 壳增加主题更新与 UI 冒烟覆盖。
3. 更新 README、构建/依赖说明及窗口壳指南，说明库内两种壳及应用层选择方式。
4. 确认公开头、运行时依赖、许可证声明和发布产物一致。

## 9. 验收标准

- `qt_self_dev_kit` 共享库在项目正式支持的构建配置下编译成功，且 SARibbon 已由库
  集成，不要求应用重复声明 SARibbon 依赖。
- gallery 可以使用 `RibbonMainWindowBase` 创建可操作的功能区窗口，并由应用代码
  布局自己的分类、面板、动作和中央页面。
- gallery 只链接 `qt_self_dev_kit`，即可包含所需 SARibbon 公共头并调用实际使用的
  Ribbon API；Windows 下通过导入库链接成功，且运行时不加载第二份 SARibbon。
- gallery 仍可使用原有 `MainWindowBase`；原有窗口功能及现有 UI 自动化行为不回归。
- 两种壳都能访问同一套主题事实来源；浅色/深色及主题色变化能更新 Ribbon QSS 和
  SARibbon 的代码绘制颜色。
- Ribbon 样式不意外改变普通页面控件样式；主题资源中不存在未展开的 kit token。
- 每个顶层窗口只有一个 QWindowKit window agent；窗口拖动、缩放、最大化和系统按钮
  行为符合所选壳的设计。
- 新增依赖的许可证、来源、版本及本地补丁均有记录。

## 9.1 实施记录（2026-12-25，SARibbon 2.11.0）

- 依赖与补丁：`3rdparty/SARibbon-2.11.0.tar.gz`；`3rdparty/patches/SARibbon/`
  `0001`–`0002`（构建/静态集成、自定义主题入口与 QWK 窗口代理暴露），
  解压与打补丁流程已登记；MSVC
  `/WHOLEARCHIVE` 保证 SARibbon 公共符号全部导出。2.11.0 已集成系统按钮
  自绘 glyph 与关闭键白叉，原关闭键 hover 图标补丁（0003）已删除。
- 库：`src/shell/ribbon_mainwindow_base.*`、`src/resources/styles/ribbon.qss`、
  `src/resources/translations/SARibbon_zh_CN.ts`（取自上游 2.11.0）；顶层 CMake
  在 QWindowKit 之后添加 SARibbon，并公开传递 include 与宏，应用只需链接
  `qt_self_dev_kit`。
- 主题：全局样式由 `ThemeManager` 统一应用；`RibbonMainWindowBase::ApplyRibbonAppearance()`
  按当前 `ThemePalette` 展开 `ribbon.qss`，先调用 `setRibbonTheme()`
  （`Dark` / `Office2013`），显式恢复标签边距、无指示器、分类颜色/高亮、
  标题文字色与基线色，最后调用 `setRibbonThemeStyleSheet()`（补丁 0002）
  覆盖窗口与系统按钮条。系统按钮由 `SARibbonSystemToolButton::paintEvent`
  自绘，QSS 使用 `qproperty-glyphColor: @chrome-text`，`@icon-titlebar-*`
  令牌已移除。窗口材质复用补丁 0002 暴露的 QWK 代理，支持
  off/mica/acrylic 与 `dwm-blur` 回退，`backdrop=true` 时切玻璃令牌；
  Qt 5.12 由 `SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=0` 回退 `SAFramelessHelper`。
- 示例与测试：`app/ribbon_gallery/` 与 `funq_ribbon` 探针沿用；`ribbon_shell_test`
  扩展为 5 项（展开主题、主题切换、多窗口、延迟主题不覆盖宿主 QSS、
  系统按钮 glyph 颜色随主题变化）。Qt 5.15.2 的完整构建与 `ribbon_shell_test`
  通过；Qt 5.12.12 x64 debug 配置、库与 `ribbon_shell_test` 目标构建及运行通过
  （该配置走 `SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=0` 的 `SAFramelessHelper` 回退）。
- 后续可选项：设置页界面缩放/字体等依赖额外启动或资源的能力。

## 10. 实施时优先核实的风险

1. SARibbon 的 `setRibbonTheme()` 同时影响样式和非颜色布局行为，不能简单移除后假设
   布局仍然正确。
2. SARibbon 的无边框支持是否实际启用取决于构建时宏和 target 顺序；配置日志及构建
   结果必须能确认走的是 QWindowKit 集成路径。
3. 若 Ribbon 基类公开 SARibbon 类型，消费者需要能解析其头文件；应用调用的
   SARibbon 实现符号还必须由 `qt_self_dev_kit` 正确导出。CMake include 接口、导出宏、
   导入库和 SDK 头文件分发必须配套。
4. 共享库中静态链接 SARibbon/QWindowKit 时，需验证 MSVC 下符号导出、资源注册、
   MOC 生成和最终应用运行时加载。
5. QSS 的全局规则会命中 SARibbon 的标准控件子类；主题样板应覆盖检查这类级联影响。
