#include "shared/win10_progress.h"

#include "shared/theme_paint.h"

#include <QPainter>
#include <QPainterPath>

namespace {

// 相位步长：每帧 0.01，约 100 帧（3 秒）走完一圈
constexpr qreal kPhaseStep = 0.01;

// 拖尾点之间的基准间距，实际间距再乘 (1 - t) 随头部前进收拢
constexpr qreal kTailStep = 0.05;

// InOutCubic：让头部在起止两端减速
qreal EaseInOutCubic(qreal t) {
    if (t < 0.5) {
        return 4.0 * t * t * t;
    }
    const qreal u = (-2.0 * t) + 2.0;
    return 1.0 - ((u * u * u) / 2.0);
}

}  // namespace

Win10Progress::Win10Progress(QWidget* parent) : ProgressBase(parent) {}

QColor Win10Progress::Color() const {
    return theme_paint::Resolve(color_, theme_style::CurrentThemePalette().accent.accent);
}

void Win10Progress::Tick() {
    phase_ += kPhaseStep;
    if (phase_ > 1.0) {
        phase_ -= 1.0;
    }
}

void Win10Progress::SetColor(const QColor& color) {
    color_ = color;
    update();
}

void Win10Progress::SetLineWidth(int width) {
    line_width_ = qMax(1, width);
    update();
}

void Win10Progress::SetTailCount(int count) {
    tail_count_ = qMax(0, count);
    update();
}

void Win10Progress::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const qreal margin = qMin(width(), height()) * 0.15;
    QRectF rect = QRectF(this->rect()).adjusted(margin, margin, -margin, -margin);
    const qreal side = qMin(rect.width(), rect.height());
    rect.setWidth(side);
    rect.setHeight(side);
    rect.moveCenter(QRectF(this->rect()).center());

    QPainterPath path;
    path.moveTo(rect.center().x(), rect.top());
    path.arcTo(rect, 90, -360);

    const bool busy = IsBusy();
    const qreal t = busy ? EaseInOutCubic(phase_) : Ratio();
    const QColor color = Color();

    painter.setPen(QPen(color, line_width_, Qt::SolidLine, Qt::RoundCap));
    painter.setBrush(Qt::NoBrush);

    if (busy || t > 0.0) {
        painter.drawPoint(path.pointAtPercent(t));

        for (int i = 1; i <= tail_count_; ++i) {
            const qreal delta = t - (i * kTailStep * (1.0 - t));
            if (delta > 0.0) {
                painter.drawPoint(path.pointAtPercent(delta));
            }
        }
    }

    if (text_visible_ && !busy) {
        QFont text_font = font();
        text_font.setPixelSize(qMax(10, static_cast<int>(side * 0.20)));
        text_font.setBold(true);
        painter.setFont(text_font);
        painter.setPen(theme_style::CurrentThemePalette().ink);
        painter.drawText(rect, Qt::AlignCenter, QStringLiteral("%1%").arg(qRound(t * 100)));
    }
}
