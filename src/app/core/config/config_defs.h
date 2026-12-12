#ifndef QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_DEFS_H_
#define QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_DEFS_H_

// 配置版本号
constexpr int kConfigVersion = 1;

// ===== 外观 =====
// light / dark；QSS 位于 exe 旁的 qss/app，重启生效
constexpr const char* kConfigAppearanceTheme = "appearance/theme";
constexpr const char* kAppearanceThemeLight = "light";
constexpr const char* kAppearanceThemeDark = "dark";
constexpr const char* kConfigAppearanceThemeDefault = kAppearanceThemeLight;

// 强调色：存预设的 hex，设置页只允许选内置预设
constexpr const char* kConfigAppearanceAccent = "appearance/accent";
constexpr const char* kConfigAppearanceAccentDefault = "#0F766E";

// 标签条位置：top（顶部 Chrome 风格）/ left（左侧竖排），重启生效
constexpr const char* kConfigTabPosition = "appearance/tab_position";
constexpr const char* kAppearanceTabPositionTop = "top";
constexpr const char* kAppearanceTabPositionLeft = "left";
constexpr const char* kConfigTabPositionDefault = kAppearanceTabPositionTop;

// ===== 内嵌 funq 调试服务 =====
// 开启后 main 在 QApplication 之后启动服务端，只监听 127.0.0.1，重启生效
constexpr const char* kConfigFunqEnabled = "dev/funq_enabled";
constexpr bool kConfigFunqDefaultEnabled = false;
constexpr const char* kConfigFunqPort = "dev/funq_port";
constexpr int kConfigFunqDefaultPort = 9001;

// 改动后需要重启才生效的键：主窗口据此弹底部的重启提示条。
// 标签位置不在此列——它由主窗口即时重建布局。
constexpr const char* kConfigRestartRequiredKeys[] = {
    kConfigAppearanceTheme,
    kConfigAppearanceAccent,
    kConfigFunqEnabled,
    kConfigFunqPort,
};

#endif  // QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_DEFS_H_
