#ifndef QSDK_APP_COMMON_CURSOR_THEME_DEFS_H_
#define QSDK_APP_COMMON_CURSOR_THEME_DEFS_H_

// ===== 自定义鼠标指针（应用层共享配置） =====
// Naiwa 点阵指针：开关与位图尺寸都即时生效（CursorThemeManager 监听 configChanged），
// 不需要重启
constexpr const char* kConfigCursorEnabled = "ui/custom_cursor_enabled";
constexpr const char* kConfigCursorSize = "ui/custom_cursor_size";
constexpr bool kConfigCursorDefaultEnabled = true;
constexpr int kConfigCursorDefaultSize = 48;
constexpr int kConfigCursorMinSize = 24;
constexpr int kConfigCursorMaxSize = 128;

#endif  // QSDK_APP_COMMON_CURSOR_THEME_DEFS_H_
