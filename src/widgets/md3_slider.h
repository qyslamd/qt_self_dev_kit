#ifndef QWIDGET_NEW_UI_WIDGETS_MD3_SLIDER_H_
#define QWIDGET_NEW_UI_WIDGETS_MD3_SLIDER_H_

#include "qt_self_dev_kit_export.h"

#include <QSlider>

class QEvent;
class QFocusEvent;
class QMouseEvent;
class QVariantAnimation;

// Material Design 3 滑块（横向）：16px 轨道 + 20px 手柄，hover/focus/pressed 用 40px 状态层。
// 继承 QSlider 保留 valueChanged 与键盘/滚轮行为；横向拖动走自绘命中几何。
class QT_SELF_DEV_KIT_API Md3Slider : public QSlider {
    Q_OBJECT
public:
    explicit Md3Slider(QWidget* parent = nullptr);
    explicit Md3Slider(Qt::Orientation orientation, QWidget* parent = nullptr);
    ~Md3Slider() override;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void enterEvent(QEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    qreal TrackLeft() const;
    qreal TrackRight() const;
    void SetValueFromPos(const QPoint& pos);
    void UpdateStateLayer();
    bool FocusVisible() const;

    QVariantAnimation* state_animation_ = nullptr;
    qreal state_opacity_ = 0.0;
    qreal state_target_ = 0.0;
    bool hovered_ = false;
    bool dragging_ = false;
    Qt::FocusReason last_focus_reason_ = Qt::OtherFocusReason;
};

#endif  // QWIDGET_NEW_UI_WIDGETS_MD3_SLIDER_H_
