#include "quick_switch.h"

#include "shared/design_tokens.h"

#include <QPainter>
#include <QPalette>
#include <QVariantAnimation>

namespace {

constexpr int kSwitchWidth = 44;
constexpr int kSwitchHeight = 24;
constexpr int kKnobMargin = 3;

QColor MixColor(const QColor& from, const QColor& to, qreal t) {
    return QColor::fromRgbF(from.redF() + (to.redF() - from.redF()) * t,
                            from.greenF() + (to.greenF() - from.greenF()) * t,
                            from.blueF() + (to.blueF() - from.blueF()) * t);
}

}  // namespace

QuickSwitch::QuickSwitch(QWidget* parent) : QAbstractButton(parent) {
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover, true);
    setFixedSize(kSwitchWidth, kSwitchHeight);

    knob_animation_ = new QVariantAnimation(this);
    knob_animation_->setDuration(design_tokens::kDurationNormal);
    knob_animation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(knob_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        knob_position_ = value.toReal();
        update();
    });

    hover_animation_ = new QVariantAnimation(this);
    hover_animation_->setDuration(design_tokens::kDurationFast);
    connect(hover_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        hover_position_ = value.toReal();
        update();
    });

    connect(this, &QAbstractButton::toggled, this, &QuickSwitch::AnimateKnob);
}

QSize QuickSwitch::sizeHint() const {
    return QSize(kSwitchWidth, kSwitchHeight);
}

QSize QuickSwitch::minimumSizeHint() const {
    return sizeHint();
}

void QuickSwitch::AnimateKnob(bool checked) {
    knob_animation_->stop();
    knob_animation_->setStartValue(knob_position_);
    knob_animation_->setEndValue(checked ? 1.0 : 0.0);
    knob_animation_->start();
}

void QuickSwitch::SetHovered(bool hovered) {
    hovered_ = hovered;
    hover_animation_->stop();
    hover_animation_->setStartValue(hover_position_);
    hover_animation_->setEndValue(hovered ? 1.0 : 0.0);
    hover_animation_->start();
}

void QuickSwitch::enterEvent(QEvent* event) {
    QAbstractButton::enterEvent(event);
    SetHovered(true);
}

void QuickSwitch::leaveEvent(QEvent* event) {
    QAbstractButton::leaveEvent(event);
    SetHovered(false);
}

void QuickSwitch::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF track = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QColor off_color = palette().color(QPalette::Mid);
    if (!off_color.isValid() || off_color.alpha() == 0) {
        off_color = QColor(0x9C, 0xA3, 0xAF);
    }
    QColor on_color = palette().color(QPalette::Highlight);
    if (!on_color.isValid()) {
        on_color = QColor(0x0F, 0x76, 0x6E);
    }
    QColor track_color = MixColor(off_color, on_color, knob_position_);
    if (hovered_) {
        track_color = track_color.lighter(108);
    }
    if (!isEnabled()) {
        track_color.setAlpha(110);
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(track_color);
    painter.drawRoundedRect(track, height() / 2.0, height() / 2.0);

    const qreal knob_size = height() - 2.0 * kKnobMargin;
    const qreal knob_x = kKnobMargin + knob_position_ * (width() - knob_size - 2.0 * kKnobMargin);
    QColor knob_color(0xFF, 0xFF, 0xFF);
    if (!isEnabled()) {
        knob_color.setAlpha(180);
    }
    painter.setBrush(knob_color);
    painter.drawEllipse(QRectF(knob_x, kKnobMargin, knob_size, knob_size));

    if (hasFocus()) {
        QColor ring = palette().color(QPalette::Highlight);
        ring.setAlpha(160);
        painter.setPen(QPen(ring, 1.5, Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), height() / 2.0, height() / 2.0);
    }
}
