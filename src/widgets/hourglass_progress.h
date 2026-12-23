#ifndef QWIDGET_NEW_UI_SHARED_HOURGLASS_PROGRESS_H_
#define QWIDGET_NEW_UI_SHARED_HOURGLASS_PROGRESS_H_

#include "qt_self_dev_kit_export.h"
#include "widgets/progress_base.h"

#include <QColor>

// 沙漏进度条：上半部分沙子随进度减少，下半部分随进度增多。
// 忙碌态走"漏空 -> 翻转 180 度 -> 反向漏空 -> 翻回"的循环。
class QT_SELF_DEV_KIT_API HourglassProgress : public ProgressBase {
    Q_OBJECT
    Q_PROPERTY(QColor frameColor READ FrameColor WRITE SetFrameColor)
    Q_PROPERTY(QColor sandColor READ SandColor WRITE SetSandColor)
    Q_PROPERTY(int frameWidth READ FrameWidth WRITE SetFrameWidth)
public:
    explicit HourglassProgress(QWidget* parent = nullptr);

    QColor FrameColor() const;
    QColor SandColor() const;
    int FrameWidth() const { return frame_width_; }

    void SetFrameColor(const QColor& color);
    void SetSandColor(const QColor& color);
    void SetFrameWidth(int width);

    bool IsAnimated() const override { return IsBusy(); }
    void Tick() override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    qreal phase_ = 0.0;
    QColor frame_color_;
    QColor sand_color_;
    int frame_width_ = 6;
};

#endif  // QWIDGET_NEW_UI_SHARED_HOURGLASS_PROGRESS_H_
