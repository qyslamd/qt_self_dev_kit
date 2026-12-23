#include "widgets/hourglass_progress.h"

#include "theme/theme_paint.h"

#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace {

// 忙碌循环的时间分配：漏空 -> 翻转 -> 反向漏空 -> 翻回
constexpr qreal kDrainSpan = 0.4;
constexpr qreal kFlipSpan = 0.1;
constexpr qreal kHalfTurn = 180.0;

// 相位步长：每帧 0.006，约 167 帧（5 秒）走完一个循环
constexpr qreal kPhaseStep = 0.006;

struct BusyCycle {
    qreal drained;
    qreal rotation;
};

BusyCycle BusyAt(qreal phase) {
    if (phase < kDrainSpan) {
        return {phase / kDrainSpan, 0.0};
    }
    if (phase < kDrainSpan + kFlipSpan) {
        return {1.0, kHalfTurn * (phase - kDrainSpan) / kFlipSpan};
    }
    if (phase < (kDrainSpan * 2.0) + kFlipSpan) {
        return {1.0 - ((phase - kDrainSpan - kFlipSpan) / kDrainSpan), kHalfTurn};
    }
    const qreal u = (phase - ((kDrainSpan * 2.0) + kFlipSpan)) / kFlipSpan;
    return {0.0, kHalfTurn * (1.0 - u)};
}

}  // namespace

HourglassProgress::HourglassProgress(QWidget* parent) : ProgressBase(parent) {}

QColor HourglassProgress::FrameColor() const {
    return theme_paint::Resolve(frame_color_, theme_style::CurrentThemePalette().ink_muted);
}

QColor HourglassProgress::SandColor() const {
    return theme_paint::Resolve(sand_color_, theme_style::CurrentThemePalette().accent.accent);
}

void HourglassProgress::Tick() {
    phase_ += kPhaseStep;
    if (phase_ > 1.0) {
        phase_ -= 1.0;
    }
}

void HourglassProgress::SetFrameColor(const QColor& color) {
    frame_color_ = color;
    update();
}

void HourglassProgress::SetSandColor(const QColor& color) {
    sand_color_ = color;
    update();
}

void HourglassProgress::SetFrameWidth(int width) {
    frame_width_ = qMax(1, width);
    update();
}

void HourglassProgress::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(rect().center());

    const qreal radius = (qMin(width(), height()) / 2.0) - frame_width_ - 2.0;
    if (radius <= 0) {
        return;
    }

    const bool busy = IsBusy();
    qreal t = Ratio();
    if (busy) {
        const BusyCycle cycle = BusyAt(phase_);
        t = cycle.drained;
        painter.rotate(cycle.rotation);
    }

    const QColor frame_color = FrameColor();
    const QColor sand_color = SandColor();
    const QColor text_color = theme_paint::Resolve(sand_color_, theme_style::CurrentThemePalette().ink);

    QPainterPath frame;
    frame.moveTo(-radius, -radius);
    frame.lineTo(radius, -radius);
    frame.lineTo(0, 0);
    frame.lineTo(radius, radius);
    frame.lineTo(-radius, radius);
    frame.lineTo(0, 0);
    frame.closeSubpath();

    painter.setPen(QPen(frame_color, frame_width_, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(frame);

    painter.setPen(Qt::NoPen);
    painter.setBrush(sand_color);

    const qreal up = radius * qSqrt(qMax(0.0, 1.0 - t));
    if (up > 0.5) {
        QPainterPath sand;
        sand.moveTo(-up, -up);
        sand.lineTo(up, -up);
        sand.lineTo(0, 0);
        sand.closeSubpath();
        painter.drawPath(sand);
    }

    const qreal down = radius * qSqrt(qMax(0.0, t));
    if (down > 0.5) {
        QPainterPath sand;
        sand.moveTo(-down, down);
        sand.lineTo(down, down);
        sand.lineTo(0, 0);
        sand.closeSubpath();
        painter.drawPath(sand);
    }

    if (text_visible_ && !busy) {
        QFont text_font = font();
        text_font.setPixelSize(qMax(10, static_cast<int>(radius * 0.5)));
        text_font.setBold(true);
        painter.setFont(text_font);
        painter.setPen(text_color);
        painter.drawText(QRectF(-radius, -radius, radius * 2, radius * 2), Qt::AlignCenter,
                         QStringLiteral("%1%").arg(qRound(t * 100)));
    }
}
