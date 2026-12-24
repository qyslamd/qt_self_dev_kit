#ifndef QWIDGET_NEW_UI_WIDGETS_MD3_SWITCH_H_
#define QWIDGET_NEW_UI_WIDGETS_MD3_SWITCH_H_

#include "qt_self_dev_kit_export.h"

#include <QAbstractButton>

class QEvent;
class QFocusEvent;
class QVariantAnimation;

// Material Design 3 开关：52x32 轨道 + 16/24 随选中态变化的圆形手柄。
// 轨内不画边框以外的装饰；悬停/键盘焦点/按下用 40px 状态层表达，
// 手机关闭态与开启态分别取 MD3 的 outline/surface-container-highest 与
// primary/on-primary。手势位移与手柄尺寸变化用 QVariantAnimation 过渡。
class QT_SELF_DEV_KIT_API Md3Switch : public QAbstractButton {
    Q_OBJECT
public:
    explicit Md3Switch(QWidget* parent = nullptr);
    ~Md3Switch() override;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void AnimateKnob(bool checked);
    void UpdateStateLayer();
    bool FocusVisible() const;

    QVariantAnimation* knob_animation_ = nullptr;
    QVariantAnimation* state_animation_ = nullptr;
    qreal knob_position_ = 0.0;    // 0 = 关，1 = 开
    qreal state_opacity_ = 0.0;    // 当前状态层不透明度
    qreal state_target_ = 0.0;
    bool hovered_ = false;
    Qt::FocusReason last_focus_reason_ = Qt::OtherFocusReason;
};

#endif  // QWIDGET_NEW_UI_WIDGETS_MD3_SWITCH_H_
