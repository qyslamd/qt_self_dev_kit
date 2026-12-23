#ifndef QWIDGET_NEW_UI_SHARED_SMOOTH_SCROLL_DELEGATE_H_
#define QWIDGET_NEW_UI_SHARED_SMOOTH_SCROLL_DELEGATE_H_

#include "qt_self_dev_kit_export.h"

#include <QObject>
#include <QTimer>
#include <deque>

class QAbstractScrollArea;
class QEvent;
class QWheelEvent;

// 滚轮平滑曲线：关掉时完全交回 Qt 原生滚动
enum class SmoothScrollMode {
    kOff = 0,
    kConstant,
    kLinear,
    kQuadratic,
    kCosine,
};

// 挂在 QAbstractScrollArea 的 viewport 上，把整格滚轮拆成多帧小步长，
// 直接驱动原有的滚动条。不替换滚动条、不改 QSS，和现有滚动区样式天然兼容。
class QT_SELF_DEV_KIT_API SmoothScrollDelegate : public QObject {
    Q_OBJECT
    Q_PROPERTY(int mode READ ModeIndex WRITE SetModeIndex NOTIFY ModeChanged)
    Q_PROPERTY(int durationMs READ DurationMs WRITE SetDurationMs NOTIFY TuningChanged)
    Q_PROPERTY(int fps READ Fps WRITE SetFps NOTIFY TuningChanged)
    Q_PROPERTY(qreal stepRatio READ StepRatio WRITE SetStepRatio NOTIFY TuningChanged)
public:
    explicit SmoothScrollDelegate(QAbstractScrollArea* area, QObject* parent = nullptr);

    SmoothScrollMode Mode() const;
    void SetMode(SmoothScrollMode mode);
    int ModeIndex() const;
    void SetModeIndex(int index);

    int DurationMs() const;
    void SetDurationMs(int duration_ms);
    int Fps() const;
    void SetFps(int fps);
    qreal StepRatio() const;
    void SetStepRatio(qreal ratio);

    // 立刻停止正在排队的滚动，用于页面隐藏或切换
    void Stop();

signals:
    void ModeChanged();
    void TuningChanged();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct Impulse {
        qreal delta = 0.0;
        int total_steps = 0;
        int steps_left = 0;
        Qt::Orientation orientation = Qt::Vertical;
    };

    bool HandleWheel(QWheelEvent* event);
    void OnTick();
    qreal SubDelta(const Impulse& impulse) const;
    qreal WeightSum(SmoothScrollMode mode, int total_steps) const;
    void ApplyOrientation(Qt::Orientation orientation, qreal total_delta);

    QAbstractScrollArea* area_ = nullptr;
    SmoothScrollMode mode_ = SmoothScrollMode::kLinear;
    int duration_ms_ = 360;
    int fps_ = 60;
    qreal step_ratio_ = 1.0;
    std::deque<Impulse> impulses_;
    QTimer timer_;
};

#endif  // QWIDGET_NEW_UI_SHARED_SMOOTH_SCROLL_DELEGATE_H_
