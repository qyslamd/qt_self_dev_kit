#include "widgets/md3_radio_button.h"

#include "theme/theme_style.h"

#include <QEvent>
#include <QFocusEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QVariantAnimation>

namespace {

constexpr int kControlHeight = design_tokens::kControlHeight;
constexpr int kIndicatorSize = 20;
constexpr int kIndicatorMargin = 10;  // 让 40px 状态层完整落在控件内
constexpr int kLabelSpacing = design_tokens::kSpaceSm;
constexpr int kTextMarginRight = design_tokens::kSpaceXs;
constexpr qreal kStateRadius = design_tokens::kControlHeight / 2.0;
constexpr qreal kDotRadius = 5.0;

QColor WithAlpha(QColor color, qreal alpha) {
    color.setAlphaF(alpha);
    return color;
}

}  // namespace

Md3RadioButton::Md3RadioButton(QWidget* parent) : QRadioButton(parent) {
    setAttribute(Qt::WA_Hover, true);
    setFocusPolicy(Qt::StrongFocus);
    setFixedHeight(kControlHeight);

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
    connect(this, &QAbstractButton::toggled, this, [this](bool) { update(); });
}

Md3RadioButton::Md3RadioButton(const QString& text, QWidget* parent) : Md3RadioButton(parent) {
    setText(text);
}

Md3RadioButton::~Md3RadioButton() = default;

QSize Md3RadioButton::sizeHint() const {
    const QFontMetrics metrics(font());
    const int text_width = text().isEmpty() ? 0 : metrics.horizontalAdvance(text()) + kLabelSpacing;
    const int width = kIndicatorMargin + kIndicatorSize + text_width + kTextMarginRight;
    return QSize(qMax(40, width), kControlHeight);
}

QSize Md3RadioButton::minimumSizeHint() const {
    return QSize(40, kControlHeight);
}

bool Md3RadioButton::FocusVisible() const {
    return hasFocus() && isEnabled() && last_focus_reason_ != Qt::MouseFocusReason;
}

void Md3RadioButton::UpdateStateLayer() {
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

void Md3RadioButton::enterEvent(QEvent* event) {
    QRadioButton::enterEvent(event);
    if (!hovered_) {
        hovered_ = true;
        UpdateStateLayer();
        update();
    }
}

void Md3RadioButton::leaveEvent(QEvent* event) {
    QRadioButton::leaveEvent(event);
    if (hovered_) {
        hovered_ = false;
        UpdateStateLayer();
        update();
    }
}

void Md3RadioButton::focusInEvent(QFocusEvent* event) {
    last_focus_reason_ = event->reason();
    QRadioButton::focusInEvent(event);
    UpdateStateLayer();
    update();
}

void Md3RadioButton::focusOutEvent(QFocusEvent* event) {
    QRadioButton::focusOutEvent(event);
    UpdateStateLayer();
    update();
}

void Md3RadioButton::changeEvent(QEvent* event) {
    QRadioButton::changeEvent(event);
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

void Md3RadioButton::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    const bool enabled = isEnabled();
    const bool rtl = layoutDirection() == Qt::RightToLeft;
    const bool selected = isChecked();
    const qreal indicator_x = rtl ? width() - kIndicatorMargin - kIndicatorSize : kIndicatorMargin;
    const QRectF indicator(indicator_x, (height() - kIndicatorSize) / 2.0, kIndicatorSize, kIndicatorSize);
    const QPointF center = indicator.center();

    if (enabled && state_opacity_ > 0.001) {
        QColor layer = md3.primary;
        layer.setAlphaF(state_opacity_);
        painter.setPen(Qt::NoPen);
        painter.setBrush(layer);
        painter.drawEllipse(center, kStateRadius, kStateRadius);
    }

    QColor ring = selected ? md3.primary : md3.on_surface_variant;
    QColor dot = md3.primary;
    if (!enabled) {
        ring = WithAlpha(md3.on_surface, design_tokens::kDisabledContentOpacity);
        dot = WithAlpha(md3.on_surface, design_tokens::kDisabledContentOpacity);
    }
    painter.setPen(QPen(ring, 2.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(indicator.adjusted(1.0, 1.0, -1.0, -1.0));
    if (selected) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(dot);
        painter.drawEllipse(center, kDotRadius, kDotRadius);
    }

    const QFont text_font = font();
    painter.setFont(text_font);
    const QFontMetrics metrics(text_font);
    const int text_left = rtl ? kTextMarginRight : kIndicatorMargin + kIndicatorSize + kLabelSpacing;
    const int text_width = rtl ? width() - text_left - (kIndicatorMargin + kIndicatorSize + kLabelSpacing)
                               : width() - text_left - kTextMarginRight;
    const QRect text_rect(text_left, 0, qMax(0, text_width), height());
    QColor text_color = enabled ? md3.on_surface : WithAlpha(md3.on_surface, design_tokens::kDisabledContentOpacity);
    painter.setPen(text_color);
    const QString elided = metrics.elidedText(text(), Qt::ElideRight, text_rect.width());
    painter.drawText(text_rect, (rtl ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, elided);
}
