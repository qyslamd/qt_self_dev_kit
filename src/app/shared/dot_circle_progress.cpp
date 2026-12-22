#include "shared/dot_circle_progress.h"

#include "shared/theme_paint.h"

#include <QPainter>
#include <QPainterPath>

namespace {

// 忙碌绕圈的相位步长：每帧 0.012，约 83 帧（2.5 秒）转一圈
constexpr qreal kPhaseStep = 0.012;

}  // namespace

DotCircleProgress::DotCircleProgress(QWidget* parent) : ProgressBase(parent) {}

QColor DotCircleProgress::Color() const {
    return theme_paint::Resolve(color_, theme_style::CurrentThemePalette().accent.accent);
}

QColor DotCircleProgress::TrackColor() const {
    return theme_paint::Resolve(track_color_, theme_paint::TrackColor(theme_style::CurrentThemePalette()));
}

void DotCircleProgress::Tick() {
    phase_ += kPhaseStep;
    if (phase_ > 1.0) {
        phase_ -= 1.0;
    }
}

void DotCircleProgress::SetColor(const QColor& color) {
    color_ = color;
    update();
}

void DotCircleProgress::SetTrackColor(const QColor& color) {
    track_color_ = color;
    update();
}

void DotCircleProgress::SetDotRadius(int radius) {
    dot_radius_ = qMax(1, radius);
    update();
}

void DotCircleProgress::SetTailCount(int count) {
    tail_count_ = qMax(0, count);
    update();
}

void DotCircleProgress::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const qreal margin = qMin(width(), height()) * 0.15;
    QRectF rect = QRectF(this->rect()).adjusted(margin, margin, -margin, -margin);
    const qreal side = qMin(rect.width(), rect.height());
    rect.setWidth(side);
    rect.setHeight(side);
    rect.moveCenter(QPointF(this->rect().center()));

    QPainterPath path;
    path.moveTo(rect.center().x(), rect.top());
    path.arcTo(rect, 90, -360);

    const QColor color = Color();
    const QColor track = TrackColor();

    painter.setPen(QPen(track, track_width_, Qt::SolidLine, Qt::RoundCap));
    painter.drawArc(rect, 90 * 16, -360 * 16);

    const bool busy = IsBusy();
    const qreal t = busy ? phase_ : Ratio();
    if (!busy && t <= 0.0) {
        return;
    }

    if (!busy) {
        QColor arc_color = color;
        arc_color.setAlpha(50);
        painter.setPen(QPen(arc_color, track_width_, Qt::SolidLine, Qt::RoundCap));
        painter.drawArc(rect, 90 * 16, qRound(-360 * 16 * t));
    }

    painter.setPen(Qt::NoPen);
    for (int i = tail_count_; i >= 0; --i) {
        qreal pos = t - (i * tail_step_);
        if (busy) {
            while (pos < 0.0) {
                pos += 1.0;
            }
        } else if (pos < 0.0) {
            continue;
        }
        const QPointF point = path.pointAtPercent(pos);
        const qreal k = (tail_count_ == 0) ? 0.0 : qreal(i) / tail_count_;

        QColor dot_color = color;
        dot_color.setAlpha(qRound(255 * (1.0 - (k * 0.85))));
        painter.setBrush(dot_color);
        const qreal radius = dot_radius_ * (1.0 - (k * 0.55));
        painter.drawEllipse(point, radius, radius);
    }

    if (text_visible_ && !busy) {
        QFont text_font = font();
        text_font.setPixelSize(qMax(10, static_cast<int>(side * 0.22)));
        text_font.setBold(true);
        painter.setFont(text_font);
        painter.setPen(theme_style::CurrentThemePalette().ink);
        painter.drawText(rect, Qt::AlignCenter, QStringLiteral("%1%").arg(qRound(t * 100)));
    }
}
