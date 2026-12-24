#ifndef QWIDGET_NEW_UI_WIDGETS_MD3_ICON_BUTTON_H_
#define QWIDGET_NEW_UI_WIDGETS_MD3_ICON_BUTTON_H_

#include "qt_self_dev_kit_export.h"

#include <QAbstractButton>
#include <QIcon>

class QEvent;
class QFocusEvent;
class QPixmap;
class QVariantAnimation;

// Material Design 3 图标按钮：Standard / Filled / FilledTonal / Outlined 四种变体。
// 图标按内容色重新着色，hover/focus/pressed 用圆形状态层表达；默认 40×40，可设更小尺寸。
class QT_SELF_DEV_KIT_API Md3IconButton : public QAbstractButton {
    Q_OBJECT
public:
    enum class Variant {
        Standard,
        Filled,
        FilledTonal,
        Outlined,
    };
    Q_ENUM(Variant)

    explicit Md3IconButton(QWidget* parent = nullptr);
    explicit Md3IconButton(const QIcon& icon, QWidget* parent = nullptr);

    void SetVariant(Variant variant);
    Variant GetVariant() const { return variant_; }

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
    QPixmap TintedPixmap(const QColor& color, int pixel_size) const;

    Variant variant_ = Variant::Standard;
    QVariantAnimation* state_animation_ = nullptr;
    qreal state_opacity_ = 0.0;
    qreal state_target_ = 0.0;
    bool hovered_ = false;
    Qt::FocusReason last_focus_reason_ = Qt::OtherFocusReason;
};

#endif  // QWIDGET_NEW_UI_WIDGETS_MD3_ICON_BUTTON_H_
