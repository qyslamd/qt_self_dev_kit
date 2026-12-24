# 共享库导出与 PIMPL 清单

阶段 0 的盘点结果，配合 `01-核心能力封装成共享库设计.md` 使用。基线为 x86
relwithdebinfo 构建通过、ctest 34/34 通过。

## 导出宏标注范围

公开 API 统一使用 `QT_SELF_DEV_KIT_API`，库内构建定义 `QT_SELF_DEV_KIT_LIBRARY`。
按 app 和测试实际使用逐步补齐，不使用 `WINDOWS_EXPORT_ALL_SYMBOLS`。

### 配置

- `ConfigManager` 及 `<QVariant>` 模板特化
- 新增：`registerDefaults()`、`removeOverride()`、`isOverridden()`、默认配置路径 helper
- `config_defs.h` 中库侧配置键常量（app 专属键迁出）

### 主题

- `theme_style` 命名空间：`AccentPreset`、`AccentPalette`、`MaterialMode`、
  `ThemePalette`、`AccentPresets()`、`ResolveThemePalette()`、`CurrentThemePalette()`、
  `MakeAccentPalette()`、`ApplyStyleTokens()`、`ResolveThemeSetting()`、
  `ResolveThemeId()`、`ResolveAccentHex()`、`UiFontFamilies()`、`IsDarkTheme()`、
  `CurrentAccentHex()`、`CurrentAccentPalette()`、`ApplyStyleSheet()`、
  `RegisterStyleSheetProvider()`
- `theme_style::ResolveMd3Palette()` 与 `Md3Palette`
- `system_theme` 命名空间及 `Watcher`
- `svg_icon` 自由函数
- `tab_palette`、`theme_paint`、`theme_resolve` 头文件内联函数
- `ThemeManager`
- `CursorThemeManager`

### 控件

- 基础按钮与输入：`Md3Button`、`Md3IconButton`、`Md3Switch`、`Md3SegmentedButton`、
  `Md3ComboBox`、`Md3CheckBox`、`Md3RadioButton`、`Md3Slider`、`Md3LineEdit`
- 进度与仪表：`ProgressBase`、`ProgressBar`、`IndeterminateProgressBar`、
  `ProgressRing`、`IndeterminateProgressRing`、`GaugeBase`、`ArcGauge`、
  `RingGauge`、`HalfGauge`、`NeedleGauge`、`AttitudeIndicator`、`CircleProgress`、
  `DotCircleProgress`、`HourglassProgress`、`WaterProgress`、`Win10Progress`
- 选择器：`PickerColumn`、`PickerPanel`、`DatePicker`、`TimePicker`、
  `CalendarView`、`CalendarPicker`
- 图表：`ChartWidget`、`RealtimePlotWidget`
- 弹层与反馈：`ToastKind`、`ShowToast()`、`TooltipBubble`、`ClickFeedback`、
  `SmoothScrollDelegate`、`SmoothScrollMode`
- `Md3ColorDialog`

### 壳层

- `MainWindowBase`
- `TitleBar`、`Md3SegmentedButton`（控件侧已列出）
- `TabBarStyle`、`TabAppearance` 及创建函数
- `TabScrollFrame`
- `BannerKind`、`BannerGrowth`、`BannerAnchor`、`BannerAction`、`BannerSpec`、
  `BannerKindName()`、`BannerBar`、`BannerHost`
- `SystemButton`

### tour

- `TourBridge` 及 `TourHighlightPresenter`、`TourHighlightService`、
  `TourTargetResolver`
- `TourController`、`TourOverlay`、`TourOverlayMask`、`TourBubbleView`、
  `TourCountdown`、`TourMenu`、`TourHomePage`、`TourCard`
- `TourCatalog`、`TourStep`、`TourTopic`、`WidgetTarget`、`GlobalRect`、`SplashImage`
- `TourStyle`、`tour_colors` 接口、`tour_mask_geometry`、`tour_bubble_placer`
- `TourHighlightRequest` 及解析函数、`TourOverlayPresenter`、`TourWidgetResolver`
- 资源初始化 `Q_INIT_RESOURCE(tour_res)` 随 DLL 验证

### qt_markdown_view

- `QtMarkdownView` 及公开类型/枚举/诊断结构
- `markdown_types.h` 中的公开结构、枚举和辅助函数
- `markdown_theme.h`、`render_keys.h`、`render_cache.h`、`svg_rasterizer.h` 等
  被 app 或测试引用的辅助函数
- 运行期继续依赖 `qlitemd_mdhtml_c.dll` / RESVG DLL

### funq_embed

- `funq_embed::Server`、`funq_embed::PickMode`、`funq_embed::SetClickFeedbackHook`
- `ClickFeedbackHook` 类型

## PIMPL 优先清单

优先处理头文件里存在大块私有成员、容器、第三方类型或实现依赖的类；头文件本来
干净的简单控件不强制新增 `Private`。

1. `MainWindowBase`：Qt 控件指针、布局、QWindowKit 代理、状态字段多。
2. `TitleBar`、`TabScrollFrame`、`TabBarStyle`：包含动画、布局和样式状态。
3. `TooltipBubble`：动画、定时器、阴影/窗口状态。
4. `CursorThemeManager`：位图缓存和事件过滤器状态。
5. `Md3ColorDialog`：颜色选择子控件交互状态。
6. `TourController`、`TourOverlay`、`TourOverlayMask`、`TourBubbleView`：
   引导流程、几何、动画和主题状态复杂。
7. `QtMarkdownView`：渲染上下文、缓存、任务句柄、诊断状态多，且第三方类型多。
8. `funq_embed::Server`：服务端状态和 QtTest 内部依赖。
9. `ConfigManager`：`QSettings`、默认值表、override 表可收进 `Private`；模板
   `get/set` 只依赖导出的 `QVariant` 特化。

值类型结构 `Md3Palette`、`ThemePalette`、`AccentPalette`、`BannerSpec`、
`MarkdownRenderOptions`、`MarkdownDiagnostics` 等保留值语义，后续单独评审 ABI。

## 资源与运行期依赖检查项

- 通用图标、`window-bar/*.svg`、`styles/base/*.qss` 归属库资源目录；
  `app.qss`、页面图标、字体、文档、`app.rc` 归属 app。
- `tour` 的 `Q_INIT_RESOURCE(tour_res)` 必须在 DLL 场景下确认资源注册有效。
- `qlitemd_mdhtml_c.dll`、RESVG DLL 复制到 `bin/`，并在 app 与测试 PATH 可见。
- 测试目标需要把 `${CMAKE_BINARY_DIR}/bin` 加入 `PATH` 才能加载
  `qt_self_dev_kit.dll`。
