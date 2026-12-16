#ifndef QWIDGET_NEW_UI_SHARED_WINDOW_SIZE_TRACKER_H_
#define QWIDGET_NEW_UI_SHARED_WINDOW_SIZE_TRACKER_H_

#include <QSize>

// 记录窗口最近一次普通状态下的尺寸：最大化/全屏/最小化时的 resize 不覆盖它，
// 退出时按这份尺寸落盘，下次启动不会变成屏幕大小
class WindowSizeTracker {
public:
    void Set(const QSize& size) {
        if (size.isValid() && !size.isEmpty()) {
            normal_size_ = size;
        }
    }

    void OnResize(const QSize& size, bool normal_state) {
        if (normal_state) {
            Set(size);
        }
    }

    QSize NormalSize() const { return normal_size_; }

private:
    QSize normal_size_;
};

#endif  // QWIDGET_NEW_UI_SHARED_WINDOW_SIZE_TRACKER_H_
