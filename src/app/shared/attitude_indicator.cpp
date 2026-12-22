#include "shared/attitude_indicator.h"

#include "shared/theme_paint.h"
#include "shared/theme_style.h"

#include <QEvent>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QtMath>

namespace {

// 每度俯仰对应的像素数，按玻璃半径归一化（基准 4.6 / 161 ≈ 0.0286）
constexpr qreal kPixelsPerDegreeRatio = 0.0286;
// 外壳外圆与玻璃圆之间的厚度
constexpr qreal kCasePadding = 27.0;
// 俯仰刻度梯覆盖的角度范围
constexpr int kPitchRange = 30;

QColor DefaultSkyTop() {
    return QColor(0x08, 0x42, 0x7F);
}

QColor DefaultSkyBottom() {
    return QColor(0x63, 0xA8, 0xE3);
}

QColor DefaultGroundTop() {
    return QColor(0xA9, 0x71, 0x3A);
}

QColor DefaultGroundBottom() {
    return QColor(0x3F, 0x28, 0x11);
}

}  // namespace

AttitudeIndicator::AttitudeIndicator(QWidget* parent) : QWidget(parent) {
    setMinimumSize(minimumSizeHint());
}

void AttitudeIndicator::SetSkyColors(const QColor& top, const QColor& bottom) {
    sky_top_ = top;
    sky_bottom_ = bottom;
    update();
}

QColor AttitudeIndicator::SkyTopColor() const {
    return theme_paint::Resolve(sky_top_, DefaultSkyTop());
}

QColor AttitudeIndicator::SkyBottomColor() const {
    return theme_paint::Resolve(sky_bottom_, DefaultSkyBottom());
}

void AttitudeIndicator::SetGroundColors(const QColor& top, const QColor& bottom) {
    ground_top_ = top;
    ground_bottom_ = bottom;
    update();
}

QColor AttitudeIndicator::GroundTopColor() const {
    return theme_paint::Resolve(ground_top_, DefaultGroundTop());
}

QColor AttitudeIndicator::GroundBottomColor() const {
    return theme_paint::Resolve(ground_bottom_, DefaultGroundBottom());
}

void AttitudeIndicator::SetAccentColor(const QColor& color) {
    accent_ = color;
    update();
}

QColor AttitudeIndicator::AccentColor() const {
    return theme_paint::Resolve(accent_, theme_style::CurrentThemePalette().accent.accent);
}

void AttitudeIndicator::SetPitch(qreal degrees) {
    pitch_ = qBound<qreal>(-90.0, degrees, 90.0);
    update();
}

void AttitudeIndicator::SetRoll(qreal degrees) {
    roll_ = qBound<qreal>(-180.0, degrees, 180.0);
    update();
}

void AttitudeIndicator::SetAttitude(qreal pitch_degrees, qreal roll_degrees) {
    pitch_ = qBound<qreal>(-90.0, pitch_degrees, 90.0);
    roll_ = qBound<qreal>(-180.0, roll_degrees, 180.0);
    update();
}

QSize AttitudeIndicator::sizeHint() const {
    return QSize(260, 260);
}

QSize AttitudeIndicator::minimumSizeHint() const {
    return QSize(140, 140);
}

void AttitudeIndicator::changeEvent(QEvent* event) {
    if (theme_paint::IsPaletteEvent(event)) {
        update();
    }
    QWidget::changeEvent(event);
}

void AttitudeIndicator::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    const qreal side = qMin(width(), height());
    const QPointF center(width() / 2.0, height() / 2.0);
    const qreal r_case = qMax<qreal>(2.0, side / 2.0 - 2.0);
    const qreal r_glass = qMax<qreal>(4.0, r_case - kCasePadding);
    const QColor accent = AccentColor();

    DrawCase(painter, QRectF(center.x() - r_case, center.y() - r_case, r_case * 2.0, r_case * 2.0));

    // 球体：先裁到玻璃圆，再旋转(roll) + 平移(pitch)
    const qreal ppd = r_glass * kPixelsPerDegreeRatio;
    painter.save();
    QPainterPath clip;
    clip.addEllipse(center, r_glass, r_glass);
    painter.setClipPath(clip);
    painter.translate(center);
    painter.rotate(-roll_);
    painter.translate(0.0, pitch_ * ppd);
    DrawSphere(painter, r_glass);
    painter.restore();

    DrawGlass(painter, center, r_glass);
    DrawBankScale(painter, center, r_glass, accent);
    DrawSkyPointer(painter, center, r_glass, accent);
    DrawAircraftSymbol(painter, center, r_glass, accent);
}

void AttitudeIndicator::DrawCase(QPainter& painter, const QRectF& rect) {
    QLinearGradient gradient(rect.topLeft(), rect.bottomLeft());
    gradient.setColorAt(0.0, QColor(0x3A, 0x41, 0x49));
    gradient.setColorAt(0.5, QColor(0x11, 0x14, 0x18));
    gradient.setColorAt(1.0, QColor(0x2B, 0x31, 0x38));

    painter.save();
    painter.setPen(Qt::NoPen);
    painter.setBrush(gradient);
    painter.drawEllipse(rect);
    painter.restore();
}

void AttitudeIndicator::DrawSphere(QPainter& painter, qreal radius) {
    const qreal ext = radius * 2.4;
    const qreal ppd = radius * kPixelsPerDegreeRatio;

    QLinearGradient sky(0.0, -ext, 0.0, 0.0);
    sky.setColorAt(0.0, SkyTopColor());
    sky.setColorAt(1.0, SkyBottomColor());
    painter.fillRect(QRectF(-ext, -ext, ext * 2.0, ext), sky);

    QLinearGradient ground(0.0, 0.0, 0.0, ext);
    ground.setColorAt(0.0, GroundTopColor());
    ground.setColorAt(1.0, GroundBottomColor());
    painter.fillRect(QRectF(-ext, 0.0, ext * 2.0, ext), ground);

    QFont font = painter.font();
    font.setStyleHint(QFont::Monospace);
    font.setPixelSize(qMax(7, qRound(radius * 0.07)));
    font.setBold(true);
    painter.setFont(font);

    const qreal base_stroke = qMax<qreal>(1.0, radius * 0.008);
    const qreal text_w = radius * 0.16;
    const qreal text_h = radius * 0.12;

    for (int d = -kPitchRange; d <= kPitchRange; d += 5) {
        if (d == 0) {
            continue;
        }
        const qreal y = -d * ppd;
        const bool major = (d % 10 == 0);
        const qreal len = radius * (major ? 0.24 : 0.12);

        QPen pen(horizon_, base_stroke);
        pen.setCapStyle(Qt::FlatCap);
        if (d < 0) {
            pen.setStyle(Qt::DashLine);
        }
        painter.setPen(pen);
        painter.drawLine(QPointF(-len, y), QPointF(len, y));

        if (major) {
            painter.setPen(horizon_);
            const QString text = QString::number(qAbs(d));
            painter.drawText(QRectF(-len - text_w - radius * 0.04, y - text_h / 2.0, text_w, text_h),
                             Qt::AlignRight | Qt::AlignVCenter, text);
            painter.drawText(QRectF(len + radius * 0.04, y - text_h / 2.0, text_w, text_h),
                             Qt::AlignLeft | Qt::AlignVCenter, text);
        }
    }

    painter.setPen(QPen(horizon_, qMax<qreal>(1.5, radius * 0.014)));
    painter.drawLine(QPointF(-ext, 0.0), QPointF(ext, 0.0));
}

void AttitudeIndicator::DrawGlass(QPainter& painter, const QPointF& center, qreal radius) {
    const QPointF focal = center + QPointF(-radius * 0.45, -radius * 0.5);
    QRadialGradient gradient(center, radius * 1.35, focal, radius * 0.05);
    gradient.setColorAt(0.0, QColor(255, 255, 255, 41));
    gradient.setColorAt(0.45, QColor(255, 255, 255, 0));
    gradient.setColorAt(1.0, QColor(0, 0, 0, 77));

    painter.save();
    painter.setPen(Qt::NoPen);
    painter.setBrush(gradient);
    painter.drawEllipse(center, radius, radius);
    painter.restore();
}

void AttitudeIndicator::DrawBankScale(QPainter& painter, const QPointF& center, qreal radius, const QColor& accent) {
    const int marks[] = {0, 10, 20, 30, 45, 60};
    const QColor tick_color(220, 228, 238, 191);
    const QColor text_color(200, 210, 224, 204);

    QFont font = painter.font();
    font.setStyleHint(QFont::Monospace);
    font.setPixelSize(qMax(7, qRound(radius * 0.07)));
    font.setBold(true);

    painter.save();
    painter.translate(center);
    painter.setFont(font);

    for (int m : marks) {
        const int signs[2] = {-1, 1};
        for (int sign : signs) {
            if (m == 0 && sign == 1) {
                continue;
            }
            const bool major = (m % 10 == 0);
            const qreal angle = qDegreesToRadians(qreal(-90 + sign * m));
            const qreal cos_a = qCos(angle);
            const qreal sin_a = qSin(angle);
            const qreal r1 = radius + 3.0;
            const qreal r2 = radius + (major ? 12.0 : 7.0);

            QPen pen(m == 0 ? accent : tick_color);
            pen.setWidthF(major ? 2.0 : 1.4);
            painter.setPen(pen);
            painter.drawLine(QPointF(cos_a * r1, sin_a * r1), QPointF(cos_a * r2, sin_a * r2));

            if (major && m != 0) {
                painter.setPen(text_color);
                const qreal label_r = radius + 21.0;
                const QRectF text_rect(cos_a * label_r - 8.0, sin_a * label_r - 6.0, 16.0, 12.0);
                painter.drawText(text_rect, Qt::AlignCenter, QString::number(m));
            }
        }
    }

    painter.restore();
}

void AttitudeIndicator::DrawSkyPointer(QPainter& painter, const QPointF& center, qreal radius, const QColor& accent) {
    const qreal half = qMax<qreal>(3.0, radius * 0.05);
    const qreal tip_y = -(radius - 1.0);
    const qreal base_y = -(radius - 15.0);

    QPainterPath path;
    path.moveTo(0.0, tip_y);
    path.lineTo(-half, base_y);
    path.lineTo(half, base_y);
    path.closeSubpath();

    painter.save();
    painter.translate(center);
    painter.rotate(-roll_);
    painter.setPen(Qt::NoPen);
    painter.setBrush(accent);
    painter.drawPath(path);
    painter.restore();
}

void AttitudeIndicator::DrawAircraftSymbol(QPainter& painter, const QPointF& center, qreal radius,
                                           const QColor& accent) {
    const qreal scale = radius / 161.0;
    const qreal w = 62.0 * scale;
    const qreal gap = 17.0 * scale;
    const qreal th = qMax<qreal>(2.0, 4.0 * scale);

    painter.save();
    painter.translate(center);
    painter.setPen(Qt::NoPen);
    painter.setBrush(accent);

    painter.drawRect(QRectF(-w, -th / 2.0, w - gap, th));
    painter.drawRect(QRectF(gap, -th / 2.0, w - gap, th));

    const qreal tick_w = qMax<qreal>(1.5, 3.0 * scale);
    const qreal tick_h = 8.0 * scale;
    painter.drawRect(QRectF(-gap - tick_w, 0.0, tick_w, tick_h));
    painter.drawRect(QRectF(gap, 0.0, tick_w, tick_h));

    painter.setBrush(Qt::white);
    painter.drawEllipse(QPointF(0.0, 0.0), 3.2 * scale, 3.2 * scale);

    painter.restore();
}
