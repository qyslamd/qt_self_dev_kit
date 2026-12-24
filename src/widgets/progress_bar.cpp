#include "widgets/progress_bar.h"

#include "theme/design_tokens.h"
#include "theme/theme_style.h"

#include <QEasingCurve>
#include <QEvent>
#include <QHideEvent>
#include <QPainter>
#include <QPropertyAnimation>
#include <QShowEvent>
#include <QVariantAnimation>
#include <QtMath>
#include <cmath>

namespace {

QColor DefaultTrackColor(const theme_style::ThemePalette& palette) {
    // MD3 进度指示器轨道：surface-container-highest，活动段用 primary
    return palette.md3.surface_container_highest;
}

bool IsPaletteEvent(const QEvent* event) {
    const QEvent::Type type = event->type();
    return type == QEvent::PaletteChange || type == QEvent::ApplicationPaletteChange || type == QEvent::StyleChange;
}

}  // namespace

// ============================ ProgressBar ============================

ProgressBar::ProgressBar(QWidget* parent, bool use_animation) : QProgressBar(parent), use_animation_(use_animation) {
    setTextVisible(false);
    setFixedHeight(4);
    value_animation_ = new QPropertyAnimation(this, "animatedValue", this);
    connect(this, QOverload<int>::of(&QProgressBar::valueChanged), this, [this](int value) {
        if (!use_animation_) {
            SetAnimatedValue(value);
            return;
        }
        value_animation_->stop();
        value_animation_->setStartValue(animated_value_);
        value_animation_->setEndValue(static_cast<qreal>(value));
        value_animation_->setDuration(150);
        value_animation_->setEasingCurve(QEasingCurve::OutCubic);
        value_animation_->start();
    });
}

qreal ProgressBar::AnimatedValue() const {
    return animated_value_;
}

void ProgressBar::SetAnimatedValue(qreal value) {
    animated_value_ = value;
    update();
}

bool ProgressBar::UseAnimation() const {
    return use_animation_;
}

void ProgressBar::SetUseAnimation(bool use_animation) {
    use_animation_ = use_animation;
    if (!use_animation_) {
        value_animation_->stop();
        SetAnimatedValue(value());
    }
}

bool ProgressBar::IsPaused() const {
    return paused_;
}

void ProgressBar::SetPaused(bool paused) {
    paused_ = paused;
    update();
}

bool ProgressBar::IsError() const {
    return error_;
}

void ProgressBar::SetError(bool error) {
    error_ = error;
    if (error_) {
        paused_ = false;
    }
    update();
}

QColor ProgressBar::BarColor() const {
    return bar_color_;
}

void ProgressBar::SetBarColor(const QColor& color) {
    bar_color_ = color;
    update();
}

QColor ProgressBar::TrackColor() const {
    return track_color_;
}

void ProgressBar::SetTrackColor(const QColor& color) {
    track_color_ = color;
    update();
}

QColor ProgressBar::ResolvedBarColor() const {
    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    if (error_) {
        return md3.error;
    }
    if (paused_) {
        return md3.warning;
    }
    if (bar_color_.isValid()) {
        return bar_color_;
    }
    return md3.primary;
}

QSize ProgressBar::sizeHint() const {
    return QSize(160, 4);
}

void ProgressBar::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing);

    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    const QColor track = track_color_.isValid() ? track_color_ : DefaultTrackColor(palette);
    const qreal radius = height() / 2.0;
    painter.setPen(Qt::NoPen);
    painter.setBrush(track);
    painter.drawRoundedRect(QRectF(rect()), radius, radius);
    if (minimum() >= maximum()) {
        return;
    }

    const qreal ratio = qBound<qreal>(0.0, (animated_value_ - minimum()) / (maximum() - minimum()), 1.0);
    const qreal progress_width = ratio * width();
    if (progress_width <= 0.01) {
        return;
    }
    painter.setBrush(ResolvedBarColor());
    painter.drawRoundedRect(QRectF(0, 0, progress_width, height()), radius, radius);
}

void ProgressBar::changeEvent(QEvent* event) {
    if (IsPaletteEvent(event)) {
        update();
    }
    QProgressBar::changeEvent(event);
}

// ============================ IndeterminateProgressBar ============================

IndeterminateProgressBar::IndeterminateProgressBar(QWidget* parent, bool start) : QProgressBar(parent) {
    setFixedHeight(4);
    setRange(0, 0);
    setTextVisible(false);

    animation_ = new QVariantAnimation(this);
    animation_->setStartValue(0.0);
    animation_->setEndValue(1.0);
    animation_->setDuration(1600);
    animation_->setLoopCount(-1);
    animation_->setEasingCurve(QEasingCurve::Linear);
    connect(animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        phase_ = value.toReal();
        update();
    });
    if (start) {
        Start();
    }
}

bool IndeterminateProgressBar::IsRunning() const {
    return suspended_ || animation_->state() == QAbstractAnimation::Running;
}

void IndeterminateProgressBar::SetRunning(bool running) {
    if (running) {
        Start();
    } else {
        Stop();
    }
}

void IndeterminateProgressBar::Start() {
    suspended_ = false;
    phase_ = 0.0;
    animation_->start();
    if (!isVisible()) {
        animation_->pause();
        suspended_ = true;
    }
    update();
}

void IndeterminateProgressBar::Stop() {
    suspended_ = false;
    animation_->stop();
    phase_ = 0.0;
    update();
}

QColor IndeterminateProgressBar::BarColor() const {
    return bar_color_;
}

void IndeterminateProgressBar::SetBarColor(const QColor& color) {
    bar_color_ = color;
    update();
}

QSize IndeterminateProgressBar::sizeHint() const {
    return QSize(160, 4);
}

void IndeterminateProgressBar::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    const QColor color = bar_color_.isValid() ? bar_color_ : palette.md3.primary;
    const qreal radius = height() / 2.0;

    // MD3 不确定进度：surface-container-highest 轨道 + 两段 primary 活动指示器
    painter.setBrush(DefaultTrackColor(palette));
    painter.drawRoundedRect(QRectF(rect()), radius, radius);
    painter.setBrush(color);

    const qreal short_x = (phase_ * 1.45 - 0.4) * width();
    const qreal long_x = (phase_ * 1.75 - 0.6) * width();
    const qreal short_w = 0.4 * width();
    const qreal long_w = 0.6 * width();
    if (long_x + long_w > 0 && long_x < width()) {
        painter.setOpacity(0.55);
        painter.drawRoundedRect(QRectF(long_x, 0, long_w, height()), radius, radius);
    }
    painter.setOpacity(1.0);
    if (short_x + short_w > 0 && short_x < width()) {
        painter.drawRoundedRect(QRectF(short_x, 0, short_w, height()), radius, radius);
    }
}

void IndeterminateProgressBar::showEvent(QShowEvent* event) {
    QProgressBar::showEvent(event);
    if (suspended_) {
        suspended_ = false;
        animation_->resume();
    }
}

void IndeterminateProgressBar::hideEvent(QHideEvent* event) {
    if (animation_->state() == QAbstractAnimation::Running) {
        animation_->pause();
        suspended_ = true;
    }
    QProgressBar::hideEvent(event);
}

void IndeterminateProgressBar::changeEvent(QEvent* event) {
    if (IsPaletteEvent(event)) {
        update();
    }
    QProgressBar::changeEvent(event);
}

// ============================ ProgressRing ============================

ProgressRing::ProgressRing(QWidget* parent, bool use_animation) : ProgressBar(parent, use_animation) {
    setTextVisible(false);
    setMinimumSize(64, 64);
}

int ProgressRing::StrokeWidth() const {
    return stroke_width_;
}

void ProgressRing::SetStrokeWidth(int width) {
    const int bounded = qMax(1, width);
    if (stroke_width_ == bounded) {
        return;
    }
    stroke_width_ = bounded;
    update();
}

bool ProgressRing::ShowText() const {
    return show_text_;
}

void ProgressRing::SetShowText(bool show) {
    if (show_text_ == show) {
        return;
    }
    show_text_ = show;
    update();
}

QSize ProgressRing::sizeHint() const {
    return QSize(100, 100);
}

void ProgressRing::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    const qreal pen_width = stroke_width_;
    const qreal side = qMin(width(), height()) - pen_width;
    if (side <= 0) {
        return;
    }
    const QRectF ring_rect((width() - side) / 2.0, (height() - side) / 2.0, side, side);

    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    const QColor track = track_color_.isValid() ? track_color_ : DefaultTrackColor(palette);
    painter.setPen(QPen(track, pen_width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawArc(ring_rect, 0, 360 * 16);

    if (minimum() < maximum()) {
        const qreal ratio = qBound<qreal>(0.0, (animated_value_ - minimum()) / (maximum() - minimum()), 1.0);
        const int degrees = qRound(ratio * 360.0);
        if (degrees > 0) {
            painter.setPen(QPen(ResolvedBarColor(), pen_width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            const int start = (error_ || paused_) ? 90 * 16 : (90 - degrees) * 16;
            painter.drawArc(ring_rect, start, degrees * 16);
        }
    }

    if (show_text_) {
        painter.setPen(palette.ink);
        QFont text_font = font();
        text_font.setPixelSize(14);
        painter.setFont(text_font);
        const int total = maximum() - minimum();
        const int percent = total <= 0 ? 0 : qRound((animated_value_ - minimum()) * 100.0 / total);
        painter.drawText(rect(), Qt::AlignCenter, QStringLiteral("%1%").arg(percent));
    }
}

// ============================ IndeterminateProgressRing ============================

IndeterminateProgressRing::IndeterminateProgressRing(QWidget* parent, bool start) : QProgressBar(parent) {
    setTextVisible(false);
    setRange(0, 0);
    setMinimumSize(48, 48);

    animation_ = new QVariantAnimation(this);
    animation_->setStartValue(0.0);
    animation_->setEndValue(1.0);
    animation_->setDuration(1400);
    animation_->setLoopCount(-1);
    animation_->setEasingCurve(QEasingCurve::Linear);
    connect(animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        phase_ = value.toReal();
        update();
    });
    if (start) {
        Start();
    }
}

bool IndeterminateProgressRing::IsRunning() const {
    return suspended_ || animation_->state() == QAbstractAnimation::Running;
}

void IndeterminateProgressRing::SetRunning(bool running) {
    if (running) {
        Start();
    } else {
        Stop();
    }
}

void IndeterminateProgressRing::Start() {
    suspended_ = false;
    phase_ = 0.0;
    animation_->start();
    if (!isVisible()) {
        animation_->pause();
        suspended_ = true;
    }
    update();
}

void IndeterminateProgressRing::Stop() {
    suspended_ = false;
    animation_->stop();
    phase_ = 0.0;
    update();
}

int IndeterminateProgressRing::StrokeWidth() const {
    return stroke_width_;
}

void IndeterminateProgressRing::SetStrokeWidth(int width) {
    const int bounded = qMax(1, width);
    if (stroke_width_ == bounded) {
        return;
    }
    stroke_width_ = bounded;
    update();
}

QColor IndeterminateProgressRing::BarColor() const {
    return bar_color_;
}

void IndeterminateProgressRing::SetBarColor(const QColor& color) {
    bar_color_ = color;
    update();
}

QColor IndeterminateProgressRing::TrackColor() const {
    return track_color_;
}

void IndeterminateProgressRing::SetTrackColor(const QColor& color) {
    track_color_ = color;
    update();
}

QSize IndeterminateProgressRing::sizeHint() const {
    return QSize(80, 80);
}

void IndeterminateProgressRing::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing);

    const qreal pen_width = stroke_width_;
    const qreal side = qMin(width(), height()) - pen_width;
    if (side <= 0) {
        return;
    }
    const QRectF ring_rect((width() - side) / 2.0, (height() - side) / 2.0, side, side);
    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    const QColor track = track_color_.isValid() ? track_color_ : DefaultTrackColor(palette);
    const QColor bar = bar_color_.isValid() ? bar_color_ : palette.md3.primary;

    painter.setPen(QPen(track, pen_width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawArc(ring_rect, 0, 360 * 16);

    const int start_degrees = qRound(-phase_ * 720.0);
    const int span_degrees = qRound(90.0 + 75.0 * std::sin(2.0 * M_PI * phase_));
    painter.setPen(QPen(bar, pen_width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawArc(ring_rect, (start_degrees % 360) * 16, -span_degrees * 16);
}

void IndeterminateProgressRing::showEvent(QShowEvent* event) {
    QProgressBar::showEvent(event);
    if (suspended_) {
        suspended_ = false;
        animation_->resume();
    }
}

void IndeterminateProgressRing::hideEvent(QHideEvent* event) {
    if (animation_->state() == QAbstractAnimation::Running) {
        animation_->pause();
        suspended_ = true;
    }
    QProgressBar::hideEvent(event);
}

void IndeterminateProgressRing::changeEvent(QEvent* event) {
    if (IsPaletteEvent(event)) {
        update();
    }
    QProgressBar::changeEvent(event);
}
