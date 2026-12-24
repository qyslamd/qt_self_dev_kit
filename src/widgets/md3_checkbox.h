#ifndef QWIDGET_NEW_UI_WIDGETS_MD3_CHECKBOX_H_
#define QWIDGET_NEW_UI_WIDGETS_MD3_CHECKBOX_H_

#include "qt_self_dev_kit_export.h"

#include <QCheckBox>

class QEvent;
class QFocusEvent;
class QVariantAnimation;

// Material Design 3 复选框：18px 圆角方框 + 2px 描边，选中 primary/on-primary，
// 支持半选态；hover/focus/pressed 用 40px 圆形状态层表达。
class QT_SELF_DEV_KIT_API Md3CheckBox : public QCheckBox {
    Q_OBJECT
public:
    explicit Md3CheckBox(QWidget* parent = nullptr);
    explicit Md3CheckBox(const QString& text, QWidget* parent = nullptr);
    ~Md3CheckBox() override;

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

#endif  // QWIDGET_NEW_UI_WIDGETS_MD3_CHECKBOX_H_
