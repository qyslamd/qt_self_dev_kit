#ifndef QWIDGET_NEW_UI_WIDGETS_MD3_COMBOBOX_H_
#define QWIDGET_NEW_UI_WIDGETS_MD3_COMBOBOX_H_

#include "qt_self_dev_kit_export.h"

#include <QComboBox>

class QEvent;
class QFocusEvent;
class QMouseEvent;
class QPaintEvent;
class QVariantAnimation;

// Material Design 3 的 Outlined 下拉选择框。
// 继承 QComboBox 保留模型、键盘操作与原生弹出容器（funq 探针依赖其内部路径），
// 字段本体自绘：8/10% 状态层、状态描边、键盘可见焦点、箭头旋转；
// 弹出菜单项由内部 delegate 按 MD3 菜单绘制（48px 行高、选中 check、无描边）。
class QT_SELF_DEV_KIT_API Md3ComboBox : public QComboBox {
    Q_OBJECT
public:
    explicit Md3ComboBox(QWidget* parent = nullptr);
    ~Md3ComboBox() override;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

    void showPopup() override;
    void hidePopup() override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void changeEvent(QEvent* event) override;
    bool event(QEvent* event) override;

private:
    void ApplyPopupStyle();
    void SetHovered(bool hovered);
    void UpdateStateLayer();
    void UpdateArrow();
    bool FocusVisible() const;

    bool hovered_ = false;
    bool pressed_ = false;
    bool popup_open_ = false;
    Qt::FocusReason last_focus_reason_ = Qt::OtherFocusReason;
    QVariantAnimation* state_animation_ = nullptr;
    QVariantAnimation* arrow_animation_ = nullptr;
    qreal state_opacity_ = 0.0;
    qreal state_target_ = 0.0;
    qreal arrow_progress_ = 0.0;
    qreal arrow_target_ = 0.0;
};

#endif  // QWIDGET_NEW_UI_WIDGETS_MD3_COMBOBOX_H_
