#ifndef QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_DEFS_H_
#define QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_DEFS_H_

// 配置版本号
constexpr int kConfigVersion = 1;

// ===== 日志 =====
// 级别存字符串，默认 info；非法值由 Qt 桥回落 info
constexpr const char* kConfigLogLevel = "log/level";
constexpr const char* kConfigLogLevelDebug = "debug";
constexpr const char* kConfigLogLevelInfo = "info";
constexpr const char* kConfigLogLevelWarn = "warn";
constexpr const char* kConfigLogLevelError = "error";
constexpr const char* kConfigLogLevelFatal = "fatal";
constexpr const char* kConfigLogLevelDefault = kConfigLogLevelInfo;

// 日志目录：空表示 AppLocalDataLocation/logs；相对路径以 AppLocalDataLocation 为基准
constexpr const char* kConfigLogDir = "log/dir";
constexpr const char* kConfigLogDirDefault = "";

// 轮转与保留策略（修改后重启生效）
constexpr const char* kConfigLogMaxFileSize = "log/max_file_size";
constexpr const char* kConfigLogMaxFileCount = "log/max_file_count";
constexpr const char* kConfigLogKeepDays = "log/keep_days";
constexpr int kConfigLogDefaultMaxFileSize = 10 * 1024 * 1024;  // 10 MB
constexpr int kConfigLogDefaultMaxFileCount = 20;
constexpr int kConfigLogDefaultKeepDays = 7;

// 格式开关（每项独立控制 pattern 中一段，即时生效）
constexpr const char* kConfigLogFmtPrefix = "log/format/";
constexpr const char* kConfigLogFmtTime = "log/format/time";
constexpr const char* kConfigLogFmtLevel = "log/format/level";
constexpr const char* kConfigLogFmtThread = "log/format/thread";
constexpr const char* kConfigLogFmtModule = "log/format/module";
constexpr const char* kConfigLogFmtSource = "log/format/source";
constexpr const char* kConfigLogFmtFunc = "log/format/func";
constexpr const char* kConfigLogFmtMessage = "log/format/message";
constexpr bool kConfigLogFmtDefaultTime = true;
constexpr bool kConfigLogFmtDefaultLevel = true;
constexpr bool kConfigLogFmtDefaultThread = false;
constexpr bool kConfigLogFmtDefaultModule = true;
constexpr bool kConfigLogFmtDefaultSource = false;
constexpr bool kConfigLogFmtDefaultFunc = false;
constexpr bool kConfigLogFmtDefaultMessage = true;

// 敏感信息脱敏：默认开启，仅配置/--set 可关，设置页不提供关闭入口
constexpr const char* kConfigLogRedact = "log/redact";
constexpr bool kConfigLogRedactDefault = true;

// ===== 外观 =====
// system：沿用系统调色板与系统深浅色，主题色不生效；
// light / dark：手动指定并启用主题色。QSS 位于 exe 旁的 qss/app.qss 与 qss/base/，改完即时重套样式表
constexpr const char* kConfigAppearanceTheme = "appearance/theme";
constexpr const char* kAppearanceThemeSystem = "system";
constexpr const char* kAppearanceThemeLight = "light";
constexpr const char* kAppearanceThemeDark = "dark";
constexpr const char* kConfigAppearanceThemeDefault = kAppearanceThemeSystem;

// 主题色：存 hex（内置预设或自定义颜色），作为 MD3 source color 生成整套颜色角色
constexpr const char* kConfigAppearanceAccent = "appearance/accent";
constexpr const char* kConfigAppearanceAccentDefault = "#0078D4";

// 标签条位置：top（顶部 Chrome 风格）/ left（左侧竖排）/ right（右侧竖排），改完即时重建
constexpr const char* kConfigTabPosition = "appearance/tab_position";
constexpr const char* kAppearanceTabPositionTop = "top";
constexpr const char* kAppearanceTabPositionLeft = "left";
constexpr const char* kAppearanceTabPositionRight = "right";
constexpr const char* kConfigTabPositionDefault = kAppearanceTabPositionTop;

// 标签外观：chrome（圆角胶囊）/ puzzle（拼图块）/ bookmark（书签）/ firefox（独立圆角按钮），改完即时重绘
constexpr const char* kConfigTabAppearance = "appearance/tab_appearance";
constexpr const char* kAppearanceTabChrome = "chrome";
constexpr const char* kAppearanceTabPuzzle = "puzzle";
constexpr const char* kAppearanceTabBookmark = "bookmark";
constexpr const char* kAppearanceTabFirefox = "firefox";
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

// 界面字体：default 不启用随包字体，回退系统默认；其余只注册选中的随包字体组合
constexpr const char* kConfigUiFont = "appearance/ui_font";
constexpr const char* kUiFontDefault = "default";
constexpr const char* kUiFontMiSans = "misans";
constexpr const char* kUiFontInterSourceHan = "inter-source-han";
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

#endif  // QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_DEFS_H_
