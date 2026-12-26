#include "widgets/md3_button.h"

#include "theme/theme_style.h"

#include <QEvent>
#include <QFocusEvent>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>
#include <cmath>

namespace {

constexpr int kHeight = design_tokens::kControlHeight;
constexpr int kPaddingH = design_tokens::kSpaceXl;
constexpr int kPaddingHText = design_tokens::kSpaceMd;
constexpr int kRippleDurationMs = 400;
constexpr int kIconSize = design_tokens::kIconSizeMd;
constexpr int kIconTextGap = design_tokens::kSpaceSm;

}  // namespace

Md3Button::Md3Button(const QString& text, QWidget* parent) : QAbstractButton(parent) {
    setText(text);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover, true);

    ripple_animation_ = new QVariantAnimation(this);
    ripple_animation_->setDuration(kRippleDurationMs);
    ripple_animation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(ripple_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        ripple_.progress = value.toReal();
        if (ripple_.progress >= 1.0) {
            ripple_active_ = false;
        }
        update();
    });
}

Md3Button::Md3Button(QWidget* parent) : Md3Button(QString(), parent) {}

void Md3Button::SetVariant(Variant variant) {
    variant_ = variant;
    ClearColorOverrides();
    updateGeometry();
    update();
}

void Md3Button::ClearColorOverrides() {
    container_color_ = QColor();
    content_color_ = QColor();
    state_layer_color_ = QColor();
    outline_color_ = QColor();
}

void Md3Button::SetCornerRadius(qreal radius) {
    corner_radius_ = radius;
    update();
}

void Md3Button::SetContainerColor(const QColor& color) {
    container_color_ = color;
    update();
}

void Md3Button::SetContentColor(const QColor& color) {
    content_color_ = color;
    update();
}

void Md3Button::SetStateLayerColor(const QColor& color) {
    state_layer_color_ = color;
    update();
}

void Md3Button::SetOutlineColor(const QColor& color) {
    outline_color_ = color;
    update();
}

Md3Button::Colors Md3Button::ResolveColors() const {
    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    Colors colors;
    switch (variant_) {
    case Variant::Filled:
        colors.container = md3.primary;
        colors.content = md3.on_primary;
        colors.state_layer = md3.on_primary;
        colors.outline = Qt::transparent;
        break;
    case Variant::FilledTonal:
        colors.container = md3.secondary_container;
        colors.content = md3.on_secondary_container;
        colors.state_layer = md3.on_secondary_container;
        colors.outline = Qt::transparent;
        break;
    case Variant::Elevated:
        colors.container = md3.surface_container_low;
        colors.content = md3.primary;
        colors.state_layer = md3.primary;
        colors.outline = Qt::transparent;
        break;
    case Variant::Outlined:
        colors.container = Qt::transparent;
        colors.content = md3.primary;
        colors.state_layer = md3.primary;
        colors.outline = md3.outline;
        break;
    case Variant::Text:
        colors.container = Qt::transparent;
        colors.content = md3.primary;
        colors.state_layer = md3.primary;
        colors.outline = Qt::transparent;
        break;
    }
    if (container_color_.isValid()) {
        colors.container = container_color_;
    }
    if (content_color_.isValid()) {
        colors.content = content_color_;
    }
    if (state_layer_color_.isValid()) {
        colors.state_layer = state_layer_color_;
    }
    if (outline_color_.isValid()) {
        colors.outline = outline_color_;
    }
    return colors;
}

qreal Md3Button::ResolvedRadius() const {
    if (corner_radius_ < 0.0) {
        return height() / 2.0;
    }
    return qBound(0.0, corner_radius_, height() / 2.0);
}

bool Md3Button::FocusVisible() const {
    return hasFocus() && isEnabled() && last_focus_reason_ != Qt::MouseFocusReason;
}

qreal Md3Button::CurrentStateOpacity() const {
    if (pressed_) {
        return design_tokens::kStateLayerPressed;
    }
    if (FocusVisible()) {
        return design_tokens::kStateLayerFocus;
    }
    if (hovered_) {
        return design_tokens::kStateLayerHover;
    }
    return 0.0;
}

void Md3Button::StartRipple(const QPointF& position) {
    ripple_.center = position;
    ripple_.progress = 0.0;

    const QPointF corners[4] = {QPointF(0, 0), QPointF(width(), 0), QPointF(0, height()), QPointF(width(), height())};
    qreal max_d2 = 0.0;
    for (const QPointF& corner : corners) {
        const QPointF delta = corner - position;
        max_d2 = qMax(max_d2, delta.x() * delta.x() + delta.y() * delta.y());
    }
    ripple_.max_radius = std::sqrt(max_d2);
    ripple_active_ = true;

    ripple_animation_->stop();
    ripple_animation_->setStartValue(0.0);
    ripple_animation_->setEndValue(1.0);
    ripple_animation_->start();
}

void Md3Button::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    if (!isEnabled()) {
        painter.setOpacity(design_tokens::kDisabledContentOpacity);
    }

    const QRectF rect = QRectF(this->rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const qreal radius = ResolvedRadius();
    const Colors colors = ResolveColors();
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const bool dark = theme.dark;

    // ① Elevated 的柔和阴影
    if (variant_ == Variant::Elevated && isEnabled()) {
        const qreal dy = pressed_ ? 1.0 : (hovered_ ? 2.0 : 1.5);
        for (int i = 4; i >= 1; --i) {
            QColor shadow = theme.md3.shadow;
            shadow.setAlpha(dark ? 28 : 12);
            painter.setPen(Qt::NoPen);
            painter.setBrush(shadow);
            const qreal expand = i * 0.8;
            painter.drawRoundedRect(rect.adjusted(expand * 0.3, expand * 0.3 + dy, -expand * 0.3, -expand * 0.3 + dy),
                                    radius, radius);
        }
    }

    // ② 容器
    if (colors.container.alpha() > 0) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(colors.container);
        painter.drawRoundedRect(rect, radius, radius);
    }

    // ③ 状态层
    const qreal state_opacity = CurrentStateOpacity();
    if (state_opacity > 0.0 && colors.state_layer.alpha() > 0) {
        QColor layer = colors.state_layer;
        layer.setAlphaF(state_opacity * colors.state_layer.alphaF());
        painter.setPen(Qt::NoPen);
        painter.setBrush(layer);
        painter.drawRoundedRect(rect, radius, radius);
    }

    // ④ 点击水波纹
    if (ripple_active_ && colors.state_layer.alpha() > 0) {
        painter.save();
        QPainterPath clip;
        clip.addRoundedRect(rect, radius, radius);
        painter.setClipPath(clip);
        QColor ripple = colors.state_layer;
        ripple.setAlphaF(0.28 * (1.0 - ripple_.progress) * colors.state_layer.alphaF());
        painter.setPen(Qt::NoPen);
        painter.setBrush(ripple);
        const qreal ripple_radius = ripple_.max_radius * ripple_.progress;
        painter.drawEllipse(ripple_.center, ripple_radius, ripple_radius);
        painter.restore();
    }

    // ⑤ Outlined 边框
    if (variant_ == Variant::Outlined && colors.outline.alpha() > 0) {
        painter.setPen(QPen(colors.outline, 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(rect, radius, radius);
    }

    // ⑥ 图标与文字：可选前置图标（如色块） + 文字，作为一组居中
    QFont font = this->font();
    font.setPixelSize(design_tokens::kFontBodyLarge);
    font.setWeight(QFont::Medium);
    painter.setFont(font);
    painter.setPen(colors.content);
    const int padding = (variant_ == Variant::Text) ? kPaddingHText : kPaddingH;
    const QFontMetrics metrics(font);
    const QPixmap icon_pixmap = icon().isNull() ? QPixmap() : icon().pixmap(kIconSize, kIconSize);
    const int icon_width = icon_pixmap.isNull() ? 0 : kIconSize;
    const int gap = (!icon_pixmap.isNull() && !text().isEmpty()) ? kIconTextGap : 0;
    const int text_available = qMax(0, width() - padding * 2 - icon_width - gap);
    const QString elided = metrics.elidedText(text(), Qt::ElideRight, text_available);
    const int text_width = metrics.horizontalAdvance(elided);
    const int content_width = icon_width + gap + text_width;
    const qreal content_left = (width() - content_width) / 2.0;
    if (!icon_pixmap.isNull()) {
        const qreal icon_y = (height() - kIconSize) / 2.0;
        painter.drawPixmap(QPointF(content_left, icon_y), icon_pixmap);
    }
    if (!elided.isEmpty()) {
        const QRectF text_rect(content_left + icon_width + gap, 0.0, text_width + 1.0, height());
        painter.drawText(text_rect, Qt::AlignLeft | Qt::AlignVCenter, elided);
    }

    // ⑦ 键盘焦点环：鼠标点击得到焦点时不显示
    if (FocusVisible()) {
        QColor ring = colors.content;
        ring.setAlphaF(0.6);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(ring, 1.0, Qt::DashLine));
        painter.drawRoundedRect(QRectF(this->rect()).adjusted(1.5, 1.5, -1.5, -1.5), qMax(0.0, radius - 1.0),
                                qMax(0.0, radius - 1.0));
    }
}

bool Md3Button::event(QEvent* event) {
    switch (event->type()) {
    case QEvent::HoverEnter:
        hovered_ = true;
        update();
        break;
    case QEvent::HoverLeave:
        hovered_ = false;
        update();
        break;
    default:
        break;
    }
    return QAbstractButton::event(event);
}

void Md3Button::changeEvent(QEvent* event) {
    QAbstractButton::changeEvent(event);
    switch (event->type()) {
    case QEvent::EnabledChange:
    case QEvent::PaletteChange:
    case QEvent::StyleChange:
    case QEvent::FontChange:
        update();
        break;
    default:
        break;
    }
}

void Md3Button::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && isEnabled()) {
        pressed_ = true;
        StartRipple(event->localPos());
        update();
    }
    QAbstractButton::mousePressEvent(event);
}

void Md3Button::mouseReleaseEvent(QMouseEvent* event) {
    pressed_ = false;
    update();
    QAbstractButton::mouseReleaseEvent(event);
}

void Md3Button::focusInEvent(QFocusEvent* event) {
    last_focus_reason_ = event->reason();
    QAbstractButton::focusInEvent(event);
    update();
}

void Md3Button::focusOutEvent(QFocusEvent* event) {
    QAbstractButton::focusOutEvent(event);
    update();
}

QSize Md3Button::sizeHint() const {
    QFont font = this->font();
    font.setPixelSize(design_tokens::kFontBodyLarge);
    font.setWeight(QFont::Medium);
    const QFontMetrics metrics(font);
    const int padding = (variant_ == Variant::Text) ? kPaddingHText : kPaddingH;
    const int icon_extra = icon().isNull() ? 0 : (kIconSize + (text().isEmpty() ? 0 : kIconTextGap));
    const int width = metrics.horizontalAdvance(text()) + padding * 2 + icon_extra;
    return QSize(qMax(width, 64), kHeight);
}

QSize Md3Button::minimumSizeHint() const {
    return QSize(48, kHeight);
}
