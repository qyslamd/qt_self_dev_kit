#ifndef QWIDGET_NEW_UI_WIDGETS_MD3_RADIO_BUTTON_H_
#define QWIDGET_NEW_UI_WIDGETS_MD3_RADIO_BUTTON_H_

#include "qt_self_dev_kit_export.h"

#include <QRadioButton>

class QEvent;
class QFocusEvent;
class QVariantAnimation;

// Material Design 3 单选框：20px 圆环 + 2px 描边，选中 primary 圆环 + 10px 内点；
// hover/focus/pressed 用 40px 圆形状态层表达。
class QT_SELF_DEV_KIT_API Md3RadioButton : public QRadioButton {
    Q_OBJECT
public:
    explicit Md3RadioButton(QWidget* parent = nullptr);
    explicit Md3RadioButton(const QString& text, QWidget* parent = nullptr);
    ~Md3RadioButton() override;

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
    void UpdateStateLayer();
    bool FocusVisible() const;

    QVariantAnimation* state_animation_ = nullptr;
    qreal state_opacity_ = 0.0;
    qreal state_target_ = 0.0;
    bool hovered_ = false;
    Qt::FocusReason last_focus_reason_ = Qt::OtherFocusReason;
};

#endif  // QWIDGET_NEW_UI_WIDGETS_MD3_RADIO_BUTTON_H_
