#ifndef QWIDGET_NEW_UI_TOUR_TOUR_STYLE_H_
#define QWIDGET_NEW_UI_TOUR_TOUR_STYLE_H_

#include "qt_self_dev_kit_export.h"

#include <QColor>
#include <QString>
#include <functional>

// 引导外观接入点：QSS 样式表模板与自绘层颜色（遮罩底、气泡底、accent）。
// 宿主可通过 SetTourColorProvider 注入自己的主题取色；不注入时退回内置默认值。

// 引导自绘层的颜色角色
enum class TourColorRole {
    kMask,
    kBubble,
    kAccent,
};

using TourColorProvider = std::function<QColor(TourColorRole)>;

QT_SELF_DEV_KIT_API void SetTourColorProvider(TourColorProvider provider);

QT_SELF_DEV_KIT_API QColor TourMaskColor();
QT_SELF_DEV_KIT_API QColor TourBubbleColor();
QT_SELF_DEV_KIT_API QColor TourAccentColor();

// 引导样式表入口。
// 样式是应用级共享的：实操模式下气泡会被 reparent 到顶层，挂在页面上的样式
// 盖不到它。宿主应把 styleSheet() 返回的原始模板并入应用样式表，由自己的
// 主题流水线统一替换 @md-* 令牌。
class QT_SELF_DEV_KIT_API TourStyle {
public:
    // 读取库内置的原始 QSS 模板（仍含 @md-* 等令牌）
    static QString styleSheet();
};

// 本仓约定：把 tour 接到 theme_style——注册样式表 provider（TourStyle::styleSheet）
// 并注入自绘颜色取色。应用启动时在 ThemeManager::Install() 之前调用一次。
// 实现依赖 theme_style，放在 tour_style.cpp；tour_style.h 本身不引入 theme_style。
QT_SELF_DEV_KIT_API void InstallTourTheme();

#endif  // QWIDGET_NEW_UI_TOUR_TOUR_STYLE_H_
