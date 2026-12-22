#include "shared/circle_progress.h"

#include "shared/theme_paint.h"

#include <QPainter>

namespace {

// 忙碌扫掠的相位步长：每帧 0.02，50 帧（约 1.5 秒）转一圈
constexpr qreal kPhaseStep = 0.02;

// 扫掠弧的跨度，四分之一圈
constexpr int kSweepDegrees = 90;

}  // namespace

CircleProgress::CircleProgress(QWidget* parent) : ProgressBase(parent) {}

QColor CircleProgress::Color() const {
    return theme_paint::Resolve(color_, theme_style::CurrentThemePalette().accent.accent);
}

QColor CircleProgress::BackgroundColor() const {
    return theme_paint::Resolve(background_color_, theme_paint::TrackColor(theme_style::CurrentThemePalette()));
}

QColor CircleProgress::TextColor() const {
    return theme_paint::Resolve(text_color_, theme_style::CurrentThemePalette().ink);
}

void CircleProgress::Tick() {
    phase_ += kPhaseStep;
    if (phase_ > 1.0) {
        phase_ -= 1.0;
    }
}

void CircleProgress::SetLineWidth(int width) {
    line_width_ = qMax(1, width);
    update();
}

void CircleProgress::SetColor(const QColor& color) {
    color_ = color;
    update();
}

void CircleProgress::SetBackgroundColor(const QColor& color) {
    background_color_ = color;
    update();
}

void CircleProgress::SetTextColor(const QColor& color) {
    text_color_ = color;
    update();
}

void CircleProgress::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const qreal side = qMin(width(), height());
    const qreal pen_width = line_width_;
    const qreal half = pen_width / 2.0;

    QRectF rect((width() - side) / 2.0 + half, (height() - side) / 2.0 + half, side - pen_width, side - pen_width);

    const QColor color = Color();
    const QColor background = BackgroundColor();
    const QColor text_color = TextColor();

    painter.setPen(QPen(background, pen_width, Qt::SolidLine, Qt::RoundCap));
    painter.drawArc(rect, start_angle_ * 16, -span_angle_ * 16);

    if (IsBusy()) {
        const int sweep_start = (start_angle_ * 16) - qRound(360.0 * 16 * phase_);
        painter.setPen(QPen(color, pen_width, Qt::SolidLine, Qt::RoundCap));
        painter.drawArc(rect, sweep_start, -kSweepDegrees * 16);
        return;
    }

    const int span = qRound(-span_angle_ * 16 * Ratio());
    if (span != 0) {
        painter.setPen(QPen(color, pen_width, Qt::SolidLine, Qt::RoundCap));
        painter.drawArc(rect, start_angle_ * 16, span);
    }

    if (text_visible_) {
        QFont text_font = font();
        text_font.setPixelSize(qMax(10, static_cast<int>(side * 0.18)));
        text_font.setBold(true);
        painter.setFont(text_font);
        painter.setPen(text_color);
        painter.drawText(rect, Qt::AlignCenter, QStringLiteral("%1%").arg(qRound(Ratio() * 100)));
    }
}
