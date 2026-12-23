#ifndef QWIDGET_NEW_UI_SHARED_WATER_PROGRESS_H_
#define QWIDGET_NEW_UI_SHARED_WATER_PROGRESS_H_

#include "qt_self_dev_kit_export.h"
#include "widgets/progress_base.h"

#include <QColor>

// 水波进度条：圆形水球，水位随进度上升，水面用双正弦波模拟。
// 它是本族里唯一常态动画的一个（波浪一直在晃），忙碌态下水位固定在中位。
class QT_SELF_DEV_KIT_API WaterProgress : public ProgressBase {
    Q_OBJECT
    Q_PROPERTY(QColor waterColor READ WaterColor WRITE SetWaterColor)
    Q_PROPERTY(QColor borderColor READ BorderColor WRITE SetBorderColor)
    Q_PROPERTY(int borderWidth READ BorderWidth WRITE SetBorderWidth)
    Q_PROPERTY(qreal waveHeight READ WaveHeight WRITE SetWaveHeight)
public:
    explicit WaterProgress(QWidget* parent = nullptr);

    QColor WaterColor() const;
    QColor BorderColor() const;
    int BorderWidth() const { return border_width_; }
    qreal WaveHeight() const { return wave_height_; }

    void SetWaterColor(const QColor& color);
    void SetBorderColor(const QColor& color);
    void SetBorderWidth(int width);
    void SetWaveHeight(qreal height);

    bool IsAnimated() const override { return true; }
    void Tick() override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QColor water_color_;
    QColor border_color_;
    int border_width_ = 3;
    qreal wave_height_ = 6.0;
    qreal phase_ = 0.0;
};

#endif  // QWIDGET_NEW_UI_SHARED_WATER_PROGRESS_H_
