#include "widgets/md3_slider.h"

#include "theme/theme_style.h"

#include <QEvent>
#include <QFocusEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QVariantAnimation>

namespace {

constexpr int kWidgetHeight = design_tokens::kControlHeight;
constexpr qreal kTrackHeight = 16.0;
constexpr qreal kHandleRadius = 10.0;
constexpr qreal kStateRadius = design_tokens::kControlHeight / 2.0;

QColor WithAlpha(QColor color, qreal alpha) {
    color.setAlphaF(alpha);
    return color;
}

}  // namespace

Md3Slider::Md3Slider(QWidget* parent) : Md3Slider(Qt::Horizontal, parent) {}

Md3Slider::Md3Slider(Qt::Orientation orientation, QWidget* parent) : QSlider(orientation, parent) {
    setAttribute(Qt::WA_Hover, true);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumHeight(kWidgetHeight);

    state_animation_ = new QVariantAnimation(this);
    state_animation_->setDuration(design_tokens::kDurationFast);
    state_animation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(state_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        state_opacity_ = value.toReal();
        update();
    });
    connect(this, &QSlider::sliderPressed, this, [this]() {
        UpdateStateLayer();
        update();
    });
    connect(this, &QSlider::sliderReleased, this, [this]() {
        dragging_ = false;
        UpdateStateLayer();
        update();
    });
}

Md3Slider::~Md3Slider() = default;

QSize Md3Slider::sizeHint() const {
    return QSize(200, kWidgetHeight);
}

QSize Md3Slider::minimumSizeHint() const {
    return QSize(60, kWidgetHeight);
}

qreal Md3Slider::TrackLeft() const {
    return kHandleRadius;
}

qreal Md3Slider::TrackRight() const {
    return qMax(TrackLeft(), width() - kHandleRadius);
}

bool Md3Slider::FocusVisible() const {
    return hasFocus() && isEnabled() && last_focus_reason_ != Qt::MouseFocusReason;
}

void Md3Slider::UpdateStateLayer() {
    qreal target = 0.0;
    if (isEnabled()) {
        if (dragging_ || isSliderDown()) {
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

void Md3Slider::SetValueFromPos(const QPoint& pos) {
    const qreal left = TrackLeft();
    const qreal right = TrackRight();
    if (right <= left) {
        return;
    }
    qreal ratio = qBound<qreal>(0.0, (pos.x() - left) / (right - left), 1.0);
    if (invertedAppearance()) {
        ratio = 1.0 - ratio;
    }
    const int span = maximum() - minimum();
    setValue(minimum() + qRound(ratio * span));
}

void Md3Slider::paintEvent(QPaintEvent* event) {
    if (orientation() != Qt::Horizontal) {
        QSlider::paintEvent(event);
        return;
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    const bool enabled = isEnabled();
    const qreal left = TrackLeft();
    const qreal right = TrackRight();
    const int span = maximum() - minimum();
    qreal ratio = span <= 0 ? 0.0 : qBound<qreal>(0.0, qreal(value() - minimum()) / span, 1.0);
    if (invertedAppearance()) {
        ratio = 1.0 - ratio;
    }
    const qreal center_x = left + ratio * (right - left);
    const qreal center_y = height() / 2.0;

    QColor inactive = md3.surface_container_highest;
    QColor active = enabled ? md3.primary : WithAlpha(md3.on_surface, design_tokens::kDisabledContainerOpacity);
    QColor handle = enabled ? md3.primary : WithAlpha(md3.on_surface, design_tokens::kDisabledContentOpacity);
    if (!enabled) {
        inactive = WithAlpha(md3.on_surface, design_tokens::kDisabledContainerOpacity);
    }

    const QRectF track_rect(left, center_y - kTrackHeight / 2.0, right - left, kTrackHeight);
    const qreal track_radius = kTrackHeight / 2.0;
    painter.setPen(Qt::NoPen);
    painter.setBrush(inactive);
    painter.drawRoundedRect(track_rect, track_radius, track_radius);

    const qreal active_width = center_x - left;
    if (active_width > 0.01) {
        painter.setBrush(active);
        painter.drawRoundedRect(QRectF(left, track_rect.top(), active_width, kTrackHeight), track_radius, track_radius);
    }

    const QPointF handle_center(center_x, center_y);
    if (enabled && state_opacity_ > 0.001) {
        QColor layer = md3.primary;
        layer.setAlphaF(state_opacity_);
        painter.setPen(Qt::NoPen);
        painter.setBrush(layer);
        painter.drawEllipse(handle_center, kStateRadius, kStateRadius);
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(handle);
    painter.drawEllipse(handle_center, kHandleRadius, kHandleRadius);
}

void Md3Slider::mousePressEvent(QMouseEvent* event) {
    if (orientation() == Qt::Horizontal && event->button() == Qt::LeftButton && isEnabled()) {
        dragging_ = true;
        setSliderDown(true);
        SetValueFromPos(event->pos());
        UpdateStateLayer();
        update();
        event->accept();
        return;
    }
    QSlider::mousePressEvent(event);
}

void Md3Slider::mouseMoveEvent(QMouseEvent* event) {
    if (orientation() == Qt::Horizontal && dragging_ && (event->buttons() & Qt::LeftButton) && isEnabled()) {
        SetValueFromPos(event->pos());
        event->accept();
        return;
    }
    QSlider::mouseMoveEvent(event);
}

void Md3Slider::mouseReleaseEvent(QMouseEvent* event) {
    if (orientation() == Qt::Horizontal && event->button() == Qt::LeftButton && dragging_) {
        dragging_ = false;
        setSliderDown(false);
        UpdateStateLayer();
        update();
        event->accept();
        return;
    }
    QSlider::mouseReleaseEvent(event);
}

void Md3Slider::enterEvent(QEvent* event) {
    QSlider::enterEvent(event);
    if (!hovered_) {
        hovered_ = true;
        UpdateStateLayer();
        update();
    }
}

void Md3Slider::leaveEvent(QEvent* event) {
    QSlider::leaveEvent(event);
    if (hovered_) {
        hovered_ = false;
        UpdateStateLayer();
        update();
    }
}

void Md3Slider::focusInEvent(QFocusEvent* event) {
    last_focus_reason_ = event->reason();
    QSlider::focusInEvent(event);
    UpdateStateLayer();
    update();
}

void Md3Slider::focusOutEvent(QFocusEvent* event) {
    QSlider::focusOutEvent(event);
    UpdateStateLayer();
    update();
}

void Md3Slider::changeEvent(QEvent* event) {
    QSlider::changeEvent(event);
    switch (event->type()) {
    case QEvent::EnabledChange:
        if (!isEnabled()) {
            hovered_ = false;
            dragging_ = false;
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
