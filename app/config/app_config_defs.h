#ifndef QSDK_GALLERY_APP_CONFIG_DEFS_H_
#define QSDK_GALLERY_APP_CONFIG_DEFS_H_

#include "core/config/config_defs.h"

// ===== 文档阅读外观（应用页面专属） =====
constexpr const char* kConfigDocsFontSize = "docs/reader/font_size";
constexpr const char* kConfigDocsLineHeight = "docs/reader/line_height";
constexpr const char* kConfigDocsMeasure = "docs/reader/measure";
constexpr int kConfigDocsDefaultFontSize = 15;
constexpr int kConfigDocsDefaultLineHeight = 175;
constexpr int kConfigDocsDefaultMeasure = 860;

// ===== 界面缩放（应用启动策略） =====
// 0 跟随系统，1..4 依次 125%/150%/175%/200%；QT_SCALE_FACTOR 在 main 里
// 早于 QApplication 注入，所以重启生效
constexpr const char* kConfigUiScaleIndex = "ui/scale_index";
constexpr int kConfigUiScaleIndexMax = 4;
constexpr int kConfigUiScaleIndexDefault = 0;

// 改动后需要重启才生效的键：主窗口据此弹底部的重启提示条。
// 外观各项都不在此列——主题与主题色重套样式表，标签位置重建布局；
// 只剩界面缩放与 funq 服务端这类进程启动期才能确定的东西
constexpr const char* kConfigRestartRequiredKeys[] = {
    kConfigUiScaleIndex,
    kConfigFunqEnabled,
    kConfigFunqPort,
};

#endif  // QSDK_GALLERY_APP_CONFIG_DEFS_H_
