#include "tour_bubble_placer.h"
#include "tour_mask_geometry.h"

#include <gtest/gtest.h>

namespace {

constexpr int kGap = 11;
const QSize kBubble(200, 100);

}  // namespace

TEST(TourGeometry, EmptyAnchorIsCentred) {
    const BubblePlacement placed = PlaceBubble(QRect(), kBubble, QSize(1000, 800), kGap);
    EXPECT_EQ(QPoint(400, 350), placed.top_left);
    EXPECT_EQ(BubbleSide::kCentred, placed.side);
}

TEST(TourGeometry, CenteringUsesIntegerDivision) {
    // 1001-200=801，整数除法向下取整 → 400，不是 400.5
    const BubblePlacement placed = PlaceBubble(QRect(), kBubble, QSize(1001, 801), kGap);
    EXPECT_EQ(QPoint(400, 350), placed.top_left);
}

TEST(TourGeometry, RightSidePreferredWhenSpaceIsLarger) {
    // 锚点 100..299，右边空间 1000-299-1-11=689，大于左边 100-11=89。
    // 注意 QRect::center() 是 (x1+x2)/2 向下取整：纵向 300..399 的中心是 349
    const QRect anchor(100, 300, 200, 100);
    const BubblePlacement placed = PlaceBubble(anchor, kBubble, QSize(1000, 800), kGap);
    EXPECT_EQ(BubbleSide::kRight, placed.side);
    EXPECT_EQ(QPoint(310, 299), placed.top_left);
}

TEST(TourGeometry, FallsBackToLeftWhenRightDoesNotFit) {
    // 锚点 800..949，右边只剩 1000-949-1-11=39，放不下 200 宽；左边 789 放得下
    const QRect anchor(800, 300, 150, 100);
    const BubblePlacement placed = PlaceBubble(anchor, kBubble, QSize(1000, 800), kGap);
    EXPECT_EQ(BubbleSide::kLeft, placed.side);
    EXPECT_EQ(QPoint(589, 299), placed.top_left);
}

TEST(TourGeometry, ClampsWhenNoSideFits) {
    // 视口 400x300，四向空间都是 89，均不足；落回右侧，x 钳到
    // [20, 400-20-200]=180，y=center(100..199)-50=99 本来就在范围内
    const QRect anchor(100, 100, 200, 100);
    const BubblePlacement placed = PlaceBubble(anchor, kBubble, QSize(400, 300), kGap);
    EXPECT_EQ(QPoint(180, 99), placed.top_left);
}

TEST(TourGeometry, MaskKeepsHostWhenHostIsLargeEnough) {
    const QRect host(100, 100, 1024, 900);
    const QRect mask = PlaceMask(host, QSize(760, 520), QRect(0, 0, 1920, 1080));
    EXPECT_EQ(host, mask);
}

TEST(TourGeometry, MaskGrowsForSmallHost) {
    // 460x370 的宿主按 760x520 居中放大；center() 向下取整，x=729-380=349，
    // y=584-260=324
    const QRect host(500, 400, 460, 370);
    const QRect mask = PlaceMask(host, QSize(760, 520), QRect(0, 0, 1920, 1080));
    EXPECT_EQ(QRect(349, 324, 760, 520), mask);
}

TEST(TourGeometry, MaskIsClippedToScreen) {
    const QRect host(1800, 900, 400, 300);
    const QRect mask = PlaceMask(host, QSize(760, 520), QRect(0, 0, 1920, 1080));
    EXPECT_EQ(QRect(1619, 789, 301, 291), mask);
}
