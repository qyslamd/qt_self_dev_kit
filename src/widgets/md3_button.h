#ifndef QWIDGET_NEW_UI_SHARED_MD3_BUTTON_H_
#define QWIDGET_NEW_UI_SHARED_MD3_BUTTON_H_

#include "qt_self_dev_kit_export.h"

#include <QAbstractButton>
#include <QColor>
#include <QPointF>
#include <QString>

class QVariantAnimation;

// Material Design 3 按钮：Filled / FilledTonal / Elevated / Outlined / Text 五种变体。
// 状态层、点击水波纹与键盘焦点环自绘；默认配色取当前主题令牌，也可逐项覆盖。
class QT_SELF_DEV_KIT_API Md3Button : public QAbstractButton {
    Q_OBJECT
public:
    enum class Variant {
        Filled,
        FilledTonal,
        Elevated,
        Outlined,
        Text,
    };
    Q_ENUM(Variant)

    explicit Md3Button(const QString& text, QWidget* parent = nullptr);
    explicit Md3Button(QWidget* parent = nullptr);

    // 切换变体会清空颜色覆盖，回到主题默认；需要自定义时先定变体再设置颜色
    void SetVariant(Variant variant);
    Variant GetVariant() const { return variant_; }

    // 圆角：负值 = 自动全圆角（高度/2），正值 = 指定半径
    void SetCornerRadius(qreal radius);
    qreal GetCornerRadius() const { return corner_radius_; }

    // 不设置（或传无效颜色）时按变体取主题令牌
    void SetContainerColor(const QColor& color);
    void SetContentColor(const QColor& color);
    void SetStateLayerColor(const QColor& color);
    void SetOutlineColor(const QColor& color);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    bool event(QEvent* event) override;
    void changeEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;

private:
    struct Ripple {
        QPointF center;
        qreal max_radius = 0.0;
        qreal progress = 0.0;
    };

    struct Colors {
        QColor container;
        QColor content;
        QColor state_layer;
        QColor outline;
    };

    Colors ResolveColors() const;
    void ClearColorOverrides();
    void StartRipple(const QPointF& position);
    qreal ResolvedRadius() const;
    qreal CurrentStateOpacity() const;
    bool FocusVisible() const;

    Variant variant_ = Variant::Filled;
    qreal corner_radius_ = -1.0;

    QColor container_color_;
    QColor content_color_;
    QColor state_layer_color_;
    QColor outline_color_;

    bool hovered_ = false;
    bool pressed_ = false;

    Ripple ripple_;
    bool ripple_active_ = false;
    QVariantAnimation* ripple_animation_ = nullptr;

    Qt::FocusReason last_focus_reason_ = Qt::OtherFocusReason;
};

#endif  // QWIDGET_NEW_UI_SHARED_MD3_BUTTON_H_
