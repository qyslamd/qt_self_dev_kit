#ifndef QWIDGET_NEW_UI_TOUR_TOUR_COLORS_H_
#define QWIDGET_NEW_UI_TOUR_TOUR_COLORS_H_

#include "qt_self_dev_kit_export.h"

#include <QColor>
#include <functional>

// 引导自绘层的颜色：遮罩底、气泡底、accent（高亮虚线框与倒计时条）。
// 宿主可以通过 SetTourColorProvider 注入主题取色；不注入时退回浅色默认值，
// 保证库单独拷走也能显示。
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

#endif  // QWIDGET_NEW_UI_TOUR_TOUR_COLORS_H_
