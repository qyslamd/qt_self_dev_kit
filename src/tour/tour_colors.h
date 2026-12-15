#ifndef QWIDGET_NEW_UI_TOUR_TOUR_COLORS_H_
#define QWIDGET_NEW_UI_TOUR_TOUR_COLORS_H_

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

void SetTourColorProvider(TourColorProvider provider);

QColor TourMaskColor();
QColor TourBubbleColor();
QColor TourAccentColor();

#endif  // QWIDGET_NEW_UI_TOUR_TOUR_COLORS_H_
