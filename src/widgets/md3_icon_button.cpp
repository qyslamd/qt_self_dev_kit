#include "widgets/md3_icon_button.h"

#include "theme/icon_tint.h"
#include "theme/theme_style.h"

#include <QEvent>
#include <QFocusEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QVariantAnimation>

namespace {

constexpr int kDefaultSize = design_tokens::kControlHeight;
constexpr int kDefaultIconSize = design_tokens::kIconSizeLg;
constexpr int kMinSize = 24;

QColor WithAlpha(QColor color, qreal alpha) {
    color.setAlphaF(alpha);
    return color;
}

}  // namespace

Md3IconButton::Md3IconButton(QWidget* parent) : QAbstractButton(parent) {
    setAttribute(Qt::WA_Hover, true);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);

    state_animation_ = new QVariantAnimation(this);
    state_animation_->setDuration(design_tokens::kDurationFast);
    state_animation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(state_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        state_opacity_ = value.toReal();
        update();
    });
    connect(this, &QAbstractButton::pressed, this, [this]() {
        UpdateStateLayer();
        update();
    });
    connect(this, &QAbstractButton::released, this, [this]() {
        UpdateStateLayer();
        update();
    });
}

Md3IconButton::Md3IconButton(const QIcon& icon, QWidget* parent) : Md3IconButton(parent) {
    setIcon(icon);
}

void Md3IconButton::SetVariant(Variant variant) {
    variant_ = variant;
    update();
}

void Md3IconButton::SetContentColor(const QColor& color) {
    content_color_ = color;
    update();
}

void Md3IconButton::SetStateLayerColor(const QColor& color) {
    state_layer_color_ = color;
    update();
}

QSize Md3IconButton::sizeHint() const {
    return QSize(kDefaultSize, kDefaultSize);
}

QSize Md3IconButton::minimumSizeHint() const {
    return QSize(kMinSize, kMinSize);
}

bool Md3IconButton::FocusVisible() const {
    return hasFocus() && isEnabled() && last_focus_reason_ != Qt::MouseFocusReason;
}

void Md3IconButton::UpdateStateLayer() {
    qreal target = 0.0;
    if (isEnabled()) {
        if (isDown()) {
            target = design_tokens::kStateLayerPressed;
        } else if (FocusVisible()) {
            target = design_tokens::kStateLayerFocus;
        } else if (hovered_) {
            target = design_tokens::kStateLayerHover;
        }
    }
    if (qFuzzyCompare(target + 1.0, state_target_ + 1.0)) {
        return;
    }
    state_target_ = target;
    state_animation_->stop();
    state_animation_->setStartValue(state_opacity_);
    state_animation_->setEndValue(target);
    state_animation_->start();
}

void Md3IconButton::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    if (!isEnabled()) {
        painter.setOpacity(design_tokens::kDisabledContentOpacity);
    }

    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    const QRectF bounds = QRectF(rect());
    const qreal radius = qMin(bounds.width(), bounds.height()) / 2.0;

    QColor container = Qt::transparent;
    QColor content = md3.on_surface_variant;
    QColor outline = Qt::transparent;
    switch (variant_) {
    case Variant::Standard:
        content = md3.on_surface_variant;
        break;
    case Variant::Filled:
        container = md3.primary;
        content = md3.on_primary;
        break;
    case Variant::FilledTonal:
        container = md3.secondary_container;
        content = md3.on_secondary_container;
        break;
    case Variant::Outlined:
        content = md3.on_surface_variant;
        outline = md3.outline;
        break;
    }
    if (content_color_.isValid()) {
        content = content_color_;
    }

    if (container.alpha() > 0) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(container);
        painter.drawRoundedRect(bounds, radius, radius);
    }
    if (outline.alpha() > 0) {
        const QRectF outline_rect = bounds.adjusted(0.5, 0.5, -0.5, -0.5);
        painter.setPen(QPen(outline, 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(outline_rect, radius, radius);
    }

    if (isEnabled() && state_opacity_ > 0.001) {
        QColor layer = variant_ == Variant::Standard || variant_ == Variant::Outlined ? md3.on_surface : content;
        if (state_layer_color_.isValid()) {
            layer = state_layer_color_;
        }
        layer.setAlphaF(state_opacity_);
        painter.setPen(Qt::NoPen);
        painter.setBrush(layer);
        painter.drawRoundedRect(bounds, radius, radius);
    }

    const QSize icon_extent = iconSize().isValid() ? iconSize() : QSize(kDefaultIconSize, kDefaultIconSize);
    const int pixel_size = qMax(1, qMin(icon_extent.width(), icon_extent.height()));
    const QPixmap pixmap = TintedIconPixmap(icon(), content, QSize(pixel_size, pixel_size), devicePixelRatioF());
    if (!pixmap.isNull()) {
        const qreal dpr = pixmap.devicePixelRatio();
        const QSizeF logical(pixmap.width() / dpr, pixmap.height() / dpr);
        const QPointF top_left(bounds.center().x() - logical.width() / 2.0,
                               bounds.center().y() - logical.height() / 2.0);
        painter.drawPixmap(top_left, pixmap);
    } else if (!text().isEmpty()) {
        QFont text_font = font();
        text_font.setPixelSize(design_tokens::kFontBody);
        text_font.setWeight(QFont::Medium);
        painter.setFont(text_font);
        painter.setPen(content);
        painter.drawText(bounds, Qt::AlignCenter, text());
    }
}

void Md3IconButton::enterEvent(QEvent* event) {
    QAbstractButton::enterEvent(event);
    if (!hovered_) {
        hovered_ = true;
        UpdateStateLayer();
        update();
    }
}

void Md3IconButton::leaveEvent(QEvent* event) {
    QAbstractButton::leaveEvent(event);
    if (hovered_) {
        hovered_ = false;
        UpdateStateLayer();
        update();
    }
}

void Md3IconButton::focusInEvent(QFocusEvent* event) {
    last_focus_reason_ = event->reason();
    QAbstractButton::focusInEvent(event);
    UpdateStateLayer();
    update();
}

void Md3IconButton::focusOutEvent(QFocusEvent* event) {
    QAbstractButton::focusOutEvent(event);
    UpdateStateLayer();
    update();
}

void Md3IconButton::changeEvent(QEvent* event) {
    QAbstractButton::changeEvent(event);
    switch (event->type()) {
    case QEvent::EnabledChange:
        if (!isEnabled()) {
            hovered_ = false;
        }
        UpdateStateLayer();
        update();
        break;
    case QEvent::PaletteChange:
    case QEvent::StyleChange:
    case QEvent::FontChange:
        update();
        break;
    default:
        break;
    }
}
