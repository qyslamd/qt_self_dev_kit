#ifndef QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_DEFS_H_
#define QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_DEFS_H_

// 配置版本号
constexpr int kConfigVersion = 1;

// ===== 外观 =====
// system：沿用系统调色板与系统深浅色，配色方案/强调色不生效；
// light / dark：手动指定并启用配色方案/强调色。QSS 位于 exe 旁的 qss/app.qss 与 qss/base/，改完即时重套样式表
constexpr const char* kConfigAppearanceTheme = "appearance/theme";
constexpr const char* kAppearanceThemeSystem = "system";
constexpr const char* kAppearanceThemeLight = "light";
constexpr const char* kAppearanceThemeDark = "dark";
constexpr const char* kConfigAppearanceThemeDefault = kAppearanceThemeSystem;

// 强调色：存预设的 hex，设置页只允许选内置预设
constexpr const char* kConfigAppearanceAccent = "appearance/accent";
constexpr const char* kConfigAppearanceAccentDefault = "#0078D4";

// 配色方案：auto = 跟随主题与强调色；其余是内置方案的 id（只能选，不能配）。
// 方案自带画布/表面/文字与强调色，改完即时生效
constexpr const char* kConfigColorScheme = "appearance/color_scheme";
constexpr const char* kConfigColorSchemeAuto = "auto";
constexpr const char* kConfigColorSchemeDefault = kConfigColorSchemeAuto;

// 标签条位置：top（顶部 Chrome 风格）/ left（左侧竖排），改完即时重建
constexpr const char* kConfigTabPosition = "appearance/tab_position";
constexpr const char* kAppearanceTabPositionTop = "top";
constexpr const char* kAppearanceTabPositionLeft = "left";
constexpr const char* kConfigTabPositionDefault = kAppearanceTabPositionTop;

// 标签外观：chrome（圆角胶囊）/ puzzle（拼图块），改完即时重绘
constexpr const char* kConfigTabAppearance = "appearance/tab_appearance";
constexpr const char* kAppearanceTabChrome = "chrome";
constexpr const char* kAppearanceTabPuzzle = "puzzle";
constexpr const char* kConfigTabAppearanceDefault = kAppearanceTabChrome;

// 标签点击涟漪：点标签时从落点向外扩散一圈主题色波纹；关掉只有选中态变化，即时生效
constexpr const char* kConfigTabRipple = "appearance/tab_ripple";
constexpr bool kConfigTabRippleDefault = false;

// 窗口材质：off（关闭）/ mica（Win11 云母，Win10 退到 dwm-blur）/ acrylic（Win11 亚克力，失败退到 dwm-blur），即时生效
constexpr const char* kConfigWindowMaterial = "appearance/window_material";
constexpr const char* kAppearanceWindowMaterialOff = "off";
constexpr const char* kAppearanceWindowMaterialMica = "mica";
constexpr const char* kAppearanceWindowMaterialAcrylic = "acrylic";
constexpr const char* kConfigWindowMaterialDefault = kAppearanceWindowMaterialOff;

// 自绘提示气泡：关掉回退到 Qt 默认的 QToolTip，即时生效
constexpr const char* kConfigCustomTooltip = "appearance/custom_tooltip";
constexpr bool kConfigCustomTooltipDefault = true;

// 界面字体：default 不启用随包字体，回退系统默认；其余只注册选中的随包字体
constexpr const char* kConfigUiFont = "appearance/ui_font";
constexpr const char* kUiFontDefault = "default";
constexpr const char* kUiFontMiSans = "misans";
constexpr const char* kUiFontInter = "inter";
constexpr const char* kUiFontSourceHanSans = "source-han-sans";
constexpr const char* kConfigUiFontDefault = kUiFontMiSans;

// 横幅位置：贴在内容列顶部还是底部；改完即时重排
constexpr const char* kConfigBannerAnchor = "appearance/banner_anchor";
constexpr const char* kAppearanceBannerAnchorTop = "top";
constexpr const char* kAppearanceBannerAnchorBottom = "bottom";
constexpr const char* kConfigBannerAnchorDefault = kAppearanceBannerAnchorTop;

// 横幅增长方向：新横幅加在组的下方还是上方
constexpr const char* kConfigBannerGrowth = "appearance/banner_growth";
constexpr const char* kAppearanceBannerGrowthDown = "down";
constexpr const char* kAppearanceBannerGrowthUp = "up";
constexpr const char* kConfigBannerGrowthDefault = kAppearanceBannerGrowthDown;

// ===== 窗口尺寸 =====
// 启动时读回来 resize；设置页的「窗口大小」预设与手动拖拽都会写回去
constexpr const char* kConfigWindowWidth = "window/width";
constexpr const char* kConfigWindowHeight = "window/height";
constexpr int kConfigWindowDefaultWidth = 1180;
constexpr int kConfigWindowDefaultHeight = 760;

// ===== 自定义鼠标指针 =====
// Naiwa 点阵指针：开关与位图尺寸都即时生效（CursorThemeManager 监听 configChanged），
// 不需要重启
constexpr const char* kConfigCursorEnabled = "ui/custom_cursor_enabled";
constexpr const char* kConfigCursorSize = "ui/custom_cursor_size";
constexpr bool kConfigCursorDefaultEnabled = true;
constexpr int kConfigCursorDefaultSize = 48;
constexpr int kConfigCursorMinSize = 24;
constexpr int kConfigCursorMaxSize = 128;

// ===== 文档阅读外观 =====
constexpr const char* kConfigDocsFontSize = "docs/reader/font_size";
constexpr const char* kConfigDocsLineHeight = "docs/reader/line_height";
constexpr const char* kConfigDocsMeasure = "docs/reader/measure";
constexpr int kConfigDocsDefaultFontSize = 15;
constexpr int kConfigDocsDefaultLineHeight = 175;
constexpr int kConfigDocsDefaultMeasure = 860;

// ===== 界面缩放 =====
// 0 跟随系统，1..4 依次 125%/150%/175%/200%；QT_SCALE_FACTOR 在 main 里
// 早于 QApplication 注入，所以重启生效
constexpr const char* kConfigUiScaleIndex = "ui/scale_index";
constexpr int kConfigUiScaleIndexMax = 4;
constexpr int kConfigUiScaleIndexDefault = 0;

// ===== 内嵌 funq 调试服务 =====
// 外部驱动的点击反馈：funq 点控件时在落点闪一个黄色实心圆，改完即时生效
constexpr const char* kConfigClickFeedback = "dev/click_feedback";
constexpr bool kConfigClickFeedbackDefault = true;

// 开启后 main 在 QApplication 之后启动服务端，只监听 127.0.0.1，重启生效
constexpr const char* kConfigFunqEnabled = "dev/funq_enabled";
constexpr bool kConfigFunqDefaultEnabled = false;
constexpr const char* kConfigFunqPort = "dev/funq_port";
constexpr int kConfigFunqDefaultPort = 9001;

// 控件拾取模式（PICK）：开启后按住 Ctrl+Shift 左键点击控件，把控件路径与属性
// 打印到控制台；运行中即时开关，也可和服务端同时开启
constexpr const char* kConfigPickEnabled = "dev/pick_enabled";
constexpr bool kConfigPickDefaultEnabled = false;

// 改动后需要重启才生效的键：主窗口据此弹底部的重启提示条。
// 外观各项都不在此列——主题与强调色重套样式表，标签位置重建布局；
// 只剩界面缩放与 funq 服务端这类进程启动期才能确定的东西
constexpr const char* kConfigRestartRequiredKeys[] = {
    kConfigUiScaleIndex,
    kConfigFunqEnabled,
    kConfigFunqPort,
};

#endif  // QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_DEFS_H_
