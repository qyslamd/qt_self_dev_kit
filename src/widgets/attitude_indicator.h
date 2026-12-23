#ifndef QWIDGET_NEW_UI_SHARED_ATTITUDE_INDICATOR_H_
#define QWIDGET_NEW_UI_SHARED_ATTITUDE_INDICATOR_H_

#include "qt_self_dev_kit_export.h"

#include <QColor>
#include <QWidget>

class QPainter;

// 姿态仪（地平仪）：圆盘内为蓝/棕球体（随姿态旋转/平移），
// 外壳上的坡度刻度和中央小飞机符号固定不动。
// 数据驱动、无内部动画：由外部按需 SetPitch / SetRoll。
// 默认主题色跟随主题色；天空与地面保持航空仪表语义色，可显式覆盖。
class QT_SELF_DEV_KIT_API AttitudeIndicator : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal pitch READ Pitch WRITE SetPitch)
    Q_PROPERTY(qreal roll READ Roll WRITE SetRoll)
public:
    explicit AttitudeIndicator(QWidget* parent = nullptr);

    qreal Pitch() const { return pitch_; }
    qreal Roll() const { return roll_; }

    void SetSkyColors(const QColor& top, const QColor& bottom);
    QColor SkyTopColor() const;
    QColor SkyBottomColor() const;
    void SetGroundColors(const QColor& top, const QColor& bottom);
    QColor GroundTopColor() const;
    QColor GroundBottomColor() const;
    void SetAccentColor(const QColor& color);
    QColor AccentColor() const;

    void SetPitch(qreal degrees);
    void SetRoll(qreal degrees);
    void SetAttitude(qreal pitch_degrees, qreal roll_degrees);

protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

private:
    void DrawCase(QPainter& painter, const QRectF& rect);
    void DrawSphere(QPainter& painter, qreal radius);
    void DrawGlass(QPainter& painter, const QPointF& center, qreal radius);
    void DrawBankScale(QPainter& painter, const QPointF& center, qreal radius, const QColor& accent);
    void DrawSkyPointer(QPainter& painter, const QPointF& center, qreal radius, const QColor& accent);
    void DrawAircraftSymbol(QPainter& painter, const QPointF& center, qreal radius, const QColor& accent);

    qreal pitch_ = 0.0;
    qreal roll_ = 0.0;

    // 无效颜色表示使用默认航空仪表语义色 / 当前主题色
    QColor sky_top_;
    QColor sky_bottom_;
    QColor ground_top_;
    QColor ground_bottom_;
    QColor accent_;
    QColor horizon_ = QColor(0xFF, 0xFF, 0xFF);
};

#endif  // QWIDGET_NEW_UI_SHARED_ATTITUDE_INDICATOR_H_
