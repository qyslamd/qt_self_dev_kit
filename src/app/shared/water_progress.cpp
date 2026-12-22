#include "shared/water_progress.h"

#include "shared/theme_paint.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace {

constexpr qreal kPhaseStep = 0.09;
constexpr int kWaveSteps = 80;
constexpr qreal kSecondWaveRatio = 0.6;
constexpr qreal kFirstWaveFrequency = 1.5;
constexpr qreal kSecondWaveFrequency = 3.0;
constexpr qreal kBusyLevel = 0.5;

}  // namespace

WaterProgress::WaterProgress(QWidget* parent) : ProgressBase(parent) {}

QColor WaterProgress::WaterColor() const {
    return theme_paint::Resolve(water_color_, theme_style::CurrentThemePalette().accent.accent);
}

QColor WaterProgress::BorderColor() const {
    return theme_paint::Resolve(border_color_, theme_style::CurrentThemePalette().accent.accent);
}

void WaterProgress::Tick() {
    phase_ += kPhaseStep;
    if (phase_ > 2.0 * M_PI) {
        phase_ -= 2.0 * M_PI;
    }
}

void WaterProgress::SetWaterColor(const QColor& color) {
    water_color_ = color;
    update();
}

void WaterProgress::SetBorderColor(const QColor& color) {
    border_color_ = color;
    update();
}

void WaterProgress::SetBorderWidth(int width) {
    border_width_ = qMax(0, width);
    update();
}

void WaterProgress::SetWaveHeight(qreal height) {
    wave_height_ = qMax(0.0, height);
    update();
}

void WaterProgress::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const qreal side = qMin(width(), height());
    QRectF outer((width() - side) / 2.0, (height() - side) / 2.0, side, side);
    QRectF inner = outer.adjusted(border_width_, border_width_, -border_width_, -border_width_);
    if (inner.width() <= 1 || inner.height() <= 1) {
        return;
    }

    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    const QColor water_color = WaterColor();
    const QColor border_color = BorderColor();

    painter.save();
    QPainterPath clip;
    clip.addEllipse(inner);
    painter.setClipPath(clip);

    const qreal level = IsBusy() ? kBusyLevel : Ratio();
    const qreal water_top = inner.top() + (inner.height() * (1.0 - level));

    const qreal left = inner.left();
    const qreal wave_width = inner.width();
    const qreal amp_first = wave_height_;
    const qreal amp_second = wave_height_ * kSecondWaveRatio;

    QPainterPath wave;
    wave.moveTo(left, water_top);
    for (int i = 0; i <= kWaveSteps; ++i) {
        const qreal x = left + (wave_width * i / kWaveSteps);
        const qreal y = water_top + (amp_first * qSin((2.0 * M_PI * (i * kFirstWaveFrequency / kWaveSteps)) + phase_)) +
                        (amp_second * qSin((2.0 * M_PI * (i * kSecondWaveFrequency / kWaveSteps)) + (phase_ * 1.7)));
        wave.lineTo(x, y);
    }
    wave.lineTo(inner.right(), inner.bottom());
    wave.lineTo(left, inner.bottom());
    wave.closeSubpath();

    QColor top_color = water_color;
    top_color.setAlpha(200);
    QColor bottom_color = water_color;
    bottom_color.setAlpha(120);
    QLinearGradient grad(0, inner.top(), 0, inner.bottom());
    grad.setColorAt(0.0, top_color);
    grad.setColorAt(1.0, bottom_color);

    painter.setPen(Qt::NoPen);
    painter.setBrush(grad);
    painter.drawPath(wave);

    painter.restore();

    painter.setBrush(Qt::NoBrush);

    QColor outer_border = border_color;
    outer_border.setAlpha(180);
    painter.setPen(QPen(outer_border, border_width_));
    painter.drawEllipse(
        outer.adjusted(border_width_ / 2.0, border_width_ / 2.0, -border_width_ / 2.0, -border_width_ / 2.0));

    const QColor inner_border = palette.dark ? QColor(255, 255, 255, 60) : QColor(255, 255, 255, 140);
    painter.setPen(QPen(inner_border, border_width_ * 0.6));
    painter.drawEllipse(inner.adjusted(-border_width_, -border_width_, border_width_, border_width_));

    if (text_visible_ && !IsBusy()) {
        QFont text_font = font();
        text_font.setPixelSize(qMax(10, static_cast<int>(side * 0.20)));
        text_font.setBold(true);
        painter.setFont(text_font);
        painter.setPen(level >= 0.5 ? palette.accent.text : palette.ink);
        painter.drawText(outer, Qt::AlignCenter, QStringLiteral("%1%").arg(qRound(Ratio() * 100)));
    }
}
