#include "shared/window_size_tracker.h"

#include <gtest/gtest.h>

TEST(WindowSizeTracker, NormalResizeUpdatesSize) {
    WindowSizeTracker tracker;
    tracker.Set(QSize(1180, 760));
    tracker.OnResize(QSize(1400, 900), true);
    EXPECT_EQ(tracker.NormalSize(), QSize(1400, 900));
}

TEST(WindowSizeTracker, MaximizedFullscreenMinimizedResizeKeepsNormalSize) {
    WindowSizeTracker tracker;
    tracker.Set(QSize(1180, 760));
    tracker.OnResize(QSize(1920, 1080), false);
    EXPECT_EQ(tracker.NormalSize(), QSize(1180, 760));
    tracker.OnResize(QSize(0, 0), true);
    EXPECT_EQ(tracker.NormalSize(), QSize(1180, 760));
}
