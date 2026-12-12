#include "tour_geometry.h"

#include <algorithm>

namespace {

int ClampToRange(int value, int low, int high) {
    if (high < low) {
        return low;
    }
    return std::clamp(value, low, high);
}

QPoint ClampIntoViewport(const QPoint& top_left, const QSize& bubble, const QSize& viewport) {
    const int max_x = viewport.width() - kBubbleClampMargin - bubble.width();
    const int max_y = viewport.height() - kBubbleClampMargin - bubble.height();
    return QPoint(ClampToRange(top_left.x(), kBubbleClampMargin, max_x),
                  ClampToRange(top_left.y(), kBubbleClampMargin, max_y));
}

}  // namespace

BubblePlacement PlaceBubble(const QRect& anchor, const QSize& bubble, const QSize& viewport, int gap) {
    if (anchor.isNull()) {
        return BubblePlacement{
            QPoint((viewport.width() - bubble.width()) / 2, (viewport.height() - bubble.height()) / 2),
            BubbleSide::kCentered};
    }

    // 四向各剩多少空间（不含缝）
    const int space_left = anchor.left() - gap;
    const int space_right = viewport.width() - anchor.right() - 1 - gap;
    const int space_top = anchor.top() - gap;
    const int space_bottom = viewport.height() - anchor.bottom() - 1 - gap;

    // 放得下的方向里挑空间最大的；同等空间按 右、左、下、上 的顺序
    BubbleSide side = BubbleSide::kCentered;
    int best = -1;
    const struct {
        BubbleSide side;
        int space;
    } candidates[] = {
        {BubbleSide::kRight, space_right},
        {BubbleSide::kLeft, space_left},
        {BubbleSide::kBottom, space_bottom},
        {BubbleSide::kTop, space_top},
    };
    for (const auto& candidate : candidates) {
        const bool horizontal = candidate.side == BubbleSide::kLeft || candidate.side == BubbleSide::kRight;
        const int need = horizontal ? bubble.width() : bubble.height();
        if (candidate.space >= need && candidate.space > best) {
            best = candidate.space;
            side = candidate.side;
        }
    }

    QPoint top_left;
    switch (side) {
    case BubbleSide::kRight:
        top_left = QPoint(anchor.right() + 1 + gap, anchor.center().y() - bubble.height() / 2);
        break;
    case BubbleSide::kLeft:
        top_left = QPoint(anchor.left() - gap - bubble.width(), anchor.center().y() - bubble.height() / 2);
        break;
    case BubbleSide::kBottom:
        top_left = QPoint(anchor.center().x() - bubble.width() / 2, anchor.bottom() + 1 + gap);
        break;
    case BubbleSide::kTop:
        top_left = QPoint(anchor.center().x() - bubble.width() / 2, anchor.top() - gap - bubble.height());
        break;
    case BubbleSide::kCentered:
        // 四向都放不下：挑空间最大的一侧，再靠钳位压回视口内
        side = space_right >= space_left ? BubbleSide::kRight : BubbleSide::kLeft;
        top_left = side == BubbleSide::kRight
                       ? QPoint(anchor.right() + 1 + gap, anchor.center().y() - bubble.height() / 2)
                       : QPoint(anchor.left() - gap - bubble.width(), anchor.center().y() - bubble.height() / 2);
        break;
    }

    return BubblePlacement{ClampIntoViewport(top_left, bubble, viewport), side};
}

QRect PlaceMask(const QRect& host, const QSize& minimum, const QRect& screen_available) {
    const QRect minimum_rect(host.center().x() - minimum.width() / 2, host.center().y() - minimum.height() / 2,
                             minimum.width(), minimum.height());
    QRect mask = host.united(minimum_rect);
    if (screen_available.isValid()) {
        mask = mask.intersected(screen_available);
    }
    return mask;
}
