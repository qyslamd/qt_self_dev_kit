#ifndef QWIDGET_NEW_UI_SHARED_DOT_CIRCLE_PROGRESS_H_
#define QWIDGET_NEW_UI_SHARED_DOT_CIRCLE_PROGRESS_H_

#include "qt_self_dev_kit_export.h"
#include "widgets/progress_base.h"

#include <QColor>

// 圆点拖尾进度条：一个亮点沿圆周运动，身后带渐隐拖尾。
// 进度态下亮点位置只读 Ratio()；忙碌态下亮点以相位为位置持续绕圈。
class QT_SELF_DEV_KIT_API DotCircleProgress : public ProgressBase {
    Q_OBJECT
    Q_PROPERTY(QColor color READ Color WRITE SetColor)
    Q_PROPERTY(QColor trackColor READ TrackColor WRITE SetTrackColor)
    Q_PROPERTY(int dotRadius READ DotRadius WRITE SetDotRadius)
    Q_PROPERTY(int tailCount READ TailCount WRITE SetTailCount)
public:
    explicit DotCircleProgress(QWidget* parent = nullptr);

    QColor Color() const;
    QColor TrackColor() const;
    int DotRadius() const { return dot_radius_; }
    int TailCount() const { return tail_count_; }

    void SetColor(const QColor& color);
    void SetTrackColor(const QColor& color);
    void SetDotRadius(int radius);
    void SetTailCount(int count);

    bool IsAnimated() const override { return IsBusy(); }
    void Tick() override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    qreal phase_ = 0.0;
    QColor color_;
    QColor track_color_;
    int dot_radius_ = 9;
    int tail_count_ = 10;
    int track_width_ = 4;
    qreal tail_step_ = 0.015;  // 拖尾点之间的百分比间距
};

#endif  // QWIDGET_NEW_UI_SHARED_DOT_CIRCLE_PROGRESS_H_
