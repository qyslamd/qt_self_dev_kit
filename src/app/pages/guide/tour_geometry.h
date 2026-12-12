#ifndef QWIDGET_NEW_UI_TOUR_GEOMETRY_H_
#define QWIDGET_NEW_UI_TOUR_GEOMETRY_H_

#include <QPoint>
#include <QRect>
#include <QSize>

// 引导页的两个纯几何函数：只算矩形，不碰控件，便于逐分支单元测试。

enum class BubbleSide {
    kLeft,      // 气泡在目标左侧
    kRight,     // 右侧
    kTop,       // 上方
    kBottom,    // 下方
    kCentered,  // 没有目标可依托（空锚点）：画面居中
};

struct BubblePlacement {
    QPoint top_left;  // 气泡左上角（遮罩坐标系）
    BubbleSide side;
};

// 气泡离视口边留的缝；调用方要保证视口比气泡大出两个它
constexpr int kBubbleClampMargin = 20;

// anchor 为空 → 居中；否则按四向可用空间挑一侧，再钳进视口。
// gap 是气泡与目标之间留的缝，由调用方给（跟随布局边距）。
BubblePlacement PlaceBubble(const QRect& anchor, const QSize& bubble, const QSize& viewport, int gap);

// 遮罩铺到哪儿：宿主矩形与最小视口取大，再裁到屏幕可用区。
// 目的：宿主太小时（弹窗），气泡四个方向都放不下，需要更大的遮罩。
QRect PlaceMask(const QRect& host, const QSize& minimum, const QRect& screen_available);

#endif  // QWIDGET_NEW_UI_TOUR_GEOMETRY_H_
