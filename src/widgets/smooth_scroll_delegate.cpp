#include "widgets/smooth_scroll_delegate.h"

#include <QAbstractScrollArea>
#include <QCoreApplication>
#include <QEvent>
#include <QScrollBar>
#include <QWheelEvent>
#include <QtMath>
#include <cmath>

SmoothScrollDelegate::SmoothScrollDelegate(QAbstractScrollArea* area, QObject* parent) : QObject(parent), area_(area) {
    if (area_ != nullptr && area_->viewport() != nullptr) {
        area_->viewport()->installEventFilter(this);
    }
    timer_.setInterval(qMax(1, 1000 / qMax(1, fps_)));
    connect(&timer_, &QTimer::timeout, this, &SmoothScrollDelegate::OnTick);
}

SmoothScrollMode SmoothScrollDelegate::Mode() const {
    return mode_;
}

void SmoothScrollDelegate::SetMode(SmoothScrollMode mode) {
    if (mode_ == mode) {
        return;
    }
    mode_ = mode;
    if (mode_ == SmoothScrollMode::kOff) {
        Stop();
    }
    emit ModeChanged();
}

int SmoothScrollDelegate::ModeIndex() const {
    return static_cast<int>(mode_);
}

void SmoothScrollDelegate::SetModeIndex(int index) {
    const int bounded =
        qBound(static_cast<int>(SmoothScrollMode::kOff), index, static_cast<int>(SmoothScrollMode::kCosine));
    SetMode(static_cast<SmoothScrollMode>(bounded));
}

int SmoothScrollDelegate::DurationMs() const {
    return duration_ms_;
}

void SmoothScrollDelegate::SetDurationMs(int duration_ms) {
    const int bounded = qBound(80, duration_ms, 2000);
    if (duration_ms_ == bounded) {
        return;
    }
    duration_ms_ = bounded;
    emit TuningChanged();
}

int SmoothScrollDelegate::Fps() const {
    return fps_;
}

void SmoothScrollDelegate::SetFps(int fps) {
    const int bounded = qBound(15, fps, 240);
    if (fps_ == bounded) {
        return;
    }
    fps_ = bounded;
    timer_.setInterval(qMax(1, 1000 / fps_));
    emit TuningChanged();
}

qreal SmoothScrollDelegate::StepRatio() const {
    return step_ratio_;
}

void SmoothScrollDelegate::SetStepRatio(qreal ratio) {
    const qreal bounded = qBound(0.25, ratio, 4.0);
    if (qFuzzyCompare(step_ratio_, bounded)) {
        return;
    }
    step_ratio_ = bounded;
    emit TuningChanged();
}

void SmoothScrollDelegate::Stop() {
    impulses_.clear();
    timer_.stop();
}

bool SmoothScrollDelegate::eventFilter(QObject* watched, QEvent* event) {
    if (area_ != nullptr && watched == area_->viewport() && event->type() == QEvent::Wheel) {
        auto* wheel = static_cast<QWheelEvent*>(event);
        // Ctrl+滚轮留给控件自身（例如文本缩放）
        if ((wheel->modifiers() & Qt::ControlModifier) != 0) {
            return false;
        }
        return HandleWheel(wheel);
    }
    return QObject::eventFilter(watched, event);
}

bool SmoothScrollDelegate::HandleWheel(QWheelEvent* event) {
    if (area_ == nullptr || event == nullptr || mode_ == SmoothScrollMode::kOff) {
        return false;
    }
    const QPoint angle = event->angleDelta();
    const int vertical_delta = angle.y();
    const int horizontal_delta = angle.x();
    if (vertical_delta == 0 && horizontal_delta == 0) {
        return false;
    }
    // 触控板的细粒度 delta 直接走原生路径，避免和系统惯性叠加
    const int dominant_delta = qAbs(vertical_delta) >= qAbs(horizontal_delta) ? vertical_delta : horizontal_delta;
    if (qAbs(dominant_delta) % 120 != 0) {
        return false;
    }

    const Qt::Orientation orientation = qAbs(vertical_delta) >= qAbs(horizontal_delta) ? Qt::Vertical : Qt::Horizontal;
    QScrollBar* bar = orientation == Qt::Vertical ? area_->verticalScrollBar() : area_->horizontalScrollBar();
    if (bar == nullptr || !bar->isVisible() || bar->maximum() <= bar->minimum()) {
        return false;
    }

    const qreal notches = static_cast<qreal>(dominant_delta) / 120.0;
    const qreal step_pixels = qMax(1, bar->singleStep()) * 3.0 * step_ratio_;
    // 向下滚（delta < 0）时滚动条值增大
    const qreal pixels = -notches * step_pixels;
    const int total_steps = qMax(2, qRound(fps_ * duration_ms_ / 1000.0));
    impulses_.push_back(Impulse{pixels, total_steps, total_steps, orientation});
    if (!timer_.isActive()) {
        timer_.start();
    }
    event->accept();
    return true;
}

void SmoothScrollDelegate::OnTick() {
    if (impulses_.empty() || area_ == nullptr) {
        timer_.stop();
        return;
    }
    qreal vertical_total = 0.0;
    qreal horizontal_total = 0.0;
    for (Impulse& impulse : impulses_) {
        const qreal step = SubDelta(impulse);
        if (impulse.orientation == Qt::Vertical) {
            vertical_total += step;
        } else {
            horizontal_total += step;
        }
        --impulse.steps_left;
    }
    while (!impulses_.empty() && impulses_.front().steps_left <= 0) {
        impulses_.pop_front();
    }
    ApplyOrientation(Qt::Vertical, vertical_total);
    ApplyOrientation(Qt::Horizontal, horizontal_total);
    if (impulses_.empty()) {
        timer_.stop();
    }
}

void SmoothScrollDelegate::ApplyOrientation(Qt::Orientation orientation, qreal total_delta) {
    if (qFuzzyIsNull(total_delta)) {
        return;
    }
    QScrollBar* bar = orientation == Qt::Vertical ? area_->verticalScrollBar() : area_->horizontalScrollBar();
    if (bar == nullptr) {
        return;
    }
    bar->setValue(bar->value() + qRound(total_delta));
}

qreal SmoothScrollDelegate::WeightSum(SmoothScrollMode mode, int total_steps) const {
    if (mode == SmoothScrollMode::kConstant || total_steps <= 0) {
        return 1.0;
    }
    qreal sum = 0.0;
    for (int i = 0; i < total_steps; ++i) {
        const qreal u = (i + 0.5) / total_steps;
        switch (mode) {
        case SmoothScrollMode::kLinear: {
            // 梯形速度曲线：中段匀速、两端平滑加减速
            const qreal half = total_steps / 2.0;
            const qreal pos = i + 0.5;
            sum += pos <= half ? pos / half : (total_steps - pos) / half;
            break;
        }
        case SmoothScrollMode::kQuadratic:
            sum += (1.0 - u) * (1.0 - u);
            break;
        case SmoothScrollMode::kCosine:
            sum += 0.5 * (1.0 - std::cos(2.0 * M_PI * u));
            break;
        default:
            sum += 1.0;
            break;
        }
    }
    return sum > 0.0 ? sum : 1.0;
}

qreal SmoothScrollDelegate::SubDelta(const Impulse& impulse) const {
    if (impulse.total_steps <= 0) {
        return 0.0;
    }
    if (mode_ == SmoothScrollMode::kConstant) {
        return impulse.delta / impulse.total_steps;
    }
    const int index = impulse.total_steps - impulse.steps_left;
    const qreal u = (index + 0.5) / impulse.total_steps;
    qreal weight = 1.0;
    switch (mode_) {
    case SmoothScrollMode::kLinear: {
        const qreal half = impulse.total_steps / 2.0;
        const qreal pos = index + 0.5;
        weight = pos <= half ? pos / half : (impulse.total_steps - pos) / half;
        break;
    }
    case SmoothScrollMode::kQuadratic:
        weight = (1.0 - u) * (1.0 - u);
        break;
    case SmoothScrollMode::kCosine:
        weight = 0.5 * (1.0 - std::cos(2.0 * M_PI * u));
        break;
    default:
        break;
    }
    return impulse.delta * weight / WeightSum(mode_, impulse.total_steps);
}
