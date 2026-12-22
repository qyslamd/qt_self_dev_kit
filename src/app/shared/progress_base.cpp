#include "shared/progress_base.h"

#include "shared/theme_paint.h"

#include <QHideEvent>
#include <QShowEvent>
#include <QTimer>

namespace {

// 动画帧间隔，约 33 fps；相位推进快慢由子类的 Tick() 决定
constexpr int kAnimationIntervalMs = 30;

constexpr int kPreferredSide = 120;
constexpr int kMinimumSide = 48;

}  // namespace

ProgressBase::ProgressBase(QWidget* parent) : QWidget(parent), timer_(new QTimer(this)) {
    timer_->setInterval(kAnimationIntervalMs);
    connect(timer_, &QTimer::timeout, this, [this]() {
        // IsAnimated() 可能被子类的状态变化改掉而没人通知基类，这里兜一道
        if (!IsAnimated()) {
            timer_->stop();
            return;
        }
        Tick();
        update();
    });
}

ProgressBase::~ProgressBase() {}

qreal ProgressBase::Ratio() const {
    if (maximum_ <= minimum_) {
        return 0.0;
    }
    const qreal ratio = qreal(value_ - minimum_) / qreal(maximum_ - minimum_);
    return qBound(0.0, ratio, 1.0);
}

QSize ProgressBase::sizeHint() const {
    return QSize(kPreferredSide, kPreferredSide);
}

QSize ProgressBase::minimumSizeHint() const {
    return QSize(kMinimumSide, kMinimumSide);
}

void ProgressBase::SetValue(int value) {
    value = qBound(minimum_, value, maximum_);
    if (value_ == value) {
        return;
    }
    value_ = value;
    update();
    Q_EMIT ValueChanged(value_);
}

void ProgressBase::SetMinimum(int minimum) {
    minimum_ = minimum;
    if (maximum_ < minimum_) {
        maximum_ = minimum_;
    }
    SetValue(value_);
    UpdateTimerState();
    update();
}

void ProgressBase::SetMaximum(int maximum) {
    maximum_ = maximum;
    if (minimum_ > maximum_) {
        minimum_ = maximum_;
    }
    SetValue(value_);
    UpdateTimerState();
    update();
}

void ProgressBase::SetRange(int minimum, int maximum) {
    minimum_ = minimum;
    maximum_ = qMax(minimum, maximum);
    SetValue(value_);
    UpdateTimerState();
    update();
}

void ProgressBase::SetTextVisible(bool visible) {
    if (text_visible_ == visible) {
        return;
    }
    text_visible_ = visible;
    update();
}

void ProgressBase::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    UpdateTimerState();
}

void ProgressBase::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    UpdateTimerState();
}

void ProgressBase::changeEvent(QEvent* event) {
    if (theme_paint::IsPaletteEvent(event)) {
        update();
    }
    QWidget::changeEvent(event);
}

void ProgressBase::UpdateTimerState() {
    if (isVisible() && IsAnimated()) {
        if (!timer_->isActive()) {
            timer_->start();
        }
    } else {
        timer_->stop();
    }
}
