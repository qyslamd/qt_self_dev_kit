#ifndef QWIDGET_NEW_UI_TOUR_TOUR_GEOMETRY_H_
#define QWIDGET_NEW_UI_TOUR_TOUR_GEOMETRY_H_

#include "qt_self_dev_kit_export.h"

#include <QPoint>
#include <QRect>
#include <QSize>

// 引导演示层的纯几何：气泡摆位 + 遮罩铺放。无控件依赖，可逐分支单测
// （tests/unit/tour_geometry_test.cpp）。
//
// 坐标一律是遮罩那一套（左上为原点）：调用方负责把全局矩形映射进来，再把
// 结果换算到气泡自己的坐标（见 TourBubbleView::followAnchor）

// ---------------------------------------------------------------------------
// 气泡摆位
// ---------------------------------------------------------------------------

enum class BubbleSide {
    kLeft,     // 气泡在目标左侧
    kRight,    // 右侧
    kTop,      // 上方
    kBottom,   // 下方
    kCentred,  // 没有目标可依托（空锚点）：画面居中，**不改箭头方向**
};

struct BubblePlacement {
    QPoint top_left;  // 气泡左上角（遮罩坐标系）
    BubbleSide side;
};

// 钳位时离视口边留的缝。**调用方要保证视口比气泡大出两个它**，否则四向都放
// 不下、只能退回"挑最大的一侧 + 钳位"，气泡就被按到目标上了（见 PlaceMask：
// 遮罩撑到多大才够）
constexpr int kBubbleClampMargin = 20;

// anchor 为空 → 居中；否则按四向可用空间挑一侧，再钳进视口。
//
// `gap` 是气泡与目标之间留的缝，**由调用方给**：它跟着布局边距走，写死在这里
// 就会与布局脱钩。判定缝是这一处自己的口径，见 .cpp
QT_SELF_DEV_KIT_API BubblePlacement PlaceBubble(const QRect& anchor, const QSize& bubble, const QSize& viewport,
                                                int gap);

// ---------------------------------------------------------------------------
// 遮罩铺放
// ---------------------------------------------------------------------------

// 遮罩铺到哪儿：**宿主矩形与"最小视口"取大，再裁到屏幕可用区**。纯几何，无控件。
//
// 两个需求在打架：语义上遮罩要贴着宿主（挖洞、虚线框、点空白退出都在宿主那套
// 坐标里），而它同时又是气泡的坐标系原点——气泡的"视口"就是遮罩的尺寸。宿主
// 比气泡还小时（登录框 460×370，气泡最小 300×200），四个方向都放不下，气泡
// 只能压着目标、或者挤在角落。
//
// 宿主本来就比 minimum 大时，结果就是宿主本身——普通窗口（主窗口 1024×900）
// 的遮罩一点没变。放大的那部分会盖住宿主周围一圈桌面，"点空白 = 退出"的空间
// 含义随之变大：那正是"点引导区之外就是我不看了"
QT_SELF_DEV_KIT_API QRect PlaceMask(const QRect& host, const QSize& minimum, const QRect& screen_available);

#endif  // QWIDGET_NEW_UI_TOUR_TOUR_GEOMETRY_H_
