#include "shared/half_gauge.h"

#include "shared/theme_paint.h"

#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QtMath>

namespace {

constexpr qreal kPi = 3.14159265358979323846;

// Qt 角度约定：0° 在 3 点钟，逆时针为正。
// 半圆对应 Qt 角度 180°（左）-> 0°（右），顺时针方向。
constexpr int kQtStartDeg = 180;
constexpr int kQtSpanDeg = -180;

constexpr qreal kValueYOffset = -24.0;

QPointF PolarQt(qreal radius, qreal qt_deg) {
    const qreal rad = qt_deg * kPi / 180.0;
    return QPointF(radius * qCos(rad), -radius * qSin(rad));
}

qreal QtAngleFromT(qreal t) {
    return 180.0 - 180.0 * t;
}

}  // namespace

HalfGauge::HalfGauge(QWidget* parent) : GaugeBase(parent) {}

int HalfGauge::DesignExtent() const {
    return qRound(tick_outer_radius_) + 6;
}

QSize HalfGauge::sizeHint() const {
    const int extent = DesignExtent();
    const int chrome = qRound(BorderWidth()) * 2 + 4;
    return QSize(extent * 2 + chrome, extent + chrome);
}

QSize HalfGauge::minimumSizeHint() const {
    const int extent = DesignExtent();
    return QSize(extent * 4 / 3, extent * 2 / 3);
}

void HalfGauge::SetRingRadius(qreal radius) {
    radius = qMax(1.0, radius);
    if (qFuzzyCompare(ring_radius_, radius)) {
        return;
    }
    ring_radius_ = radius;
    update();
}

qreal HalfGauge::RingRadius() const {
    return ring_radius_;
}

void HalfGauge::SetRingWidth(qreal width) {
    width = qMax(0.5, width);
    if (qFuzzyCompare(ring_width_, width)) {
        return;
    }
    ring_width_ = width;
    update();
}

qreal HalfGauge::RingWidth() const {
    return ring_width_;
}

void HalfGauge::SetTickCount(int count) {
    count = qMax(2, count);
    if (tick_count_ == count) {
        return;
    }
    tick_count_ = count;
    update();
}

int HalfGauge::TickCount() const {
    return tick_count_;
}

void HalfGauge::SetTickInnerRadius(qreal radius) {
    radius = qMax(1.0, radius);
    if (qFuzzyCompare(tick_inner_radius_, radius)) {
        return;
    }
    tick_inner_radius_ = radius;
    update();
}

qreal HalfGauge::TickInnerRadius() const {
    return tick_inner_radius_;
}

void HalfGauge::SetTickOuterRadius(qreal radius) {
    radius = qMax(1.0, radius);
    if (qFuzzyCompare(tick_outer_radius_, radius)) {
        return;
    }
    tick_outer_radius_ = radius;
    update();
}

qreal HalfGauge::TickOuterRadius() const {
    return tick_outer_radius_;
}

void HalfGauge::SetDotRadius(qreal radius) {
    radius = qMax(1.0, radius);
    if (qFuzzyCompare(dot_radius_, radius)) {
        return;
    }
    dot_radius_ = radius;
    update();
}

qreal HalfGauge::DotRadius() const {
    return dot_radius_;
}

void HalfGauge::SetValueFontSize(int px) {
    px = qMax(4, px);
    if (value_font_size_ == px) {
        return;
    }
    value_font_size_ = px;
    update();
}

int HalfGauge::ValueFontSize() const {
    return value_font_size_;
}

void HalfGauge::SetGlowEnabled(bool enabled) {
    if (glow_enabled_ == enabled) {
        return;
    }
    glow_enabled_ = enabled;
    update();
}

bool HalfGauge::IsGlowEnabled() const {
    return glow_enabled_;
}

void HalfGauge::SetTrackColor(const QColor& color) {
    track_color_ = color;
    update();
}

QColor HalfGauge::TrackColor() const {
    return ResolveColors().track;
}

void HalfGauge::SetProgressColors(const QColor& from, const QColor& to) {
    progress_from_ = from;
    progress_to_ = to;
    update();
}

QColor HalfGauge::ProgressFromColor() const {
    return ResolveColors().progress_from;
}

QColor HalfGauge::ProgressToColor() const {
    return ResolveColors().progress_to;
}

void HalfGauge::SetTickColor(const QColor& color) {
    tick_color_ = color;
    update();
}

QColor HalfGauge::TickColor() const {
    return ResolveColors().tick;
}

void HalfGauge::SetDotFillColor(const QColor& color) {
    dot_fill_color_ = color;
    update();
}

QColor HalfGauge::DotFillColor() const {
    return ResolveColors().dot_fill;
}

void HalfGauge::SetDotOutlineColor(const QColor& color) {
    dot_outline_color_ = color;
    update();
}

QColor HalfGauge::DotOutlineColor() const {
    return ResolveColors().dot_outline;
}

void HalfGauge::SetTextColor(const QColor& color) {
    text_color_ = color;
    update();
}

QColor HalfGauge::TextColor() const {
    return ResolveColors().text;
}

HalfGauge::Colors HalfGauge::ResolveColors() const {
    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    Colors colors;
    colors.track = theme_paint::Resolve(track_color_, palette.border);
    colors.progress_from = theme_paint::Resolve(progress_from_, palette.accent.hover);
    colors.progress_to = theme_paint::Resolve(progress_to_, palette.accent.pressed);
    colors.tick = theme_paint::Resolve(tick_color_, palette.ink_muted);
    colors.dot_fill = theme_paint::Resolve(dot_fill_color_, palette.accent.accent);
    colors.dot_outline = theme_paint::Resolve(dot_outline_color_, palette.card);
    colors.text = theme_paint::Resolve(text_color_, palette.ink);
    return colors;
}

void HalfGauge::ApplyPresetColors(Preset preset) {
    switch (preset) {
    case Preset::Default:
        track_color_ = QColor();
        progress_from_ = QColor();
        progress_to_ = QColor();
        tick_color_ = QColor();
        dot_fill_color_ = QColor();
        dot_outline_color_ = QColor();
        text_color_ = QColor();
        break;
    case Preset::SoftLight:
        track_color_ = QColor(0xE5, 0xE7, 0xEB);
        progress_from_ = QColor(0x22, 0xC5, 0x5E);
        progress_to_ = QColor(0x16, 0xA3, 0x4A);
        tick_color_ = QColor(0x9C, 0xA3, 0xAF);
        dot_fill_color_ = QColor(0x16, 0xA3, 0x4A);
        dot_outline_color_ = QColor(0xFF, 0xFF, 0xFF);
        text_color_ = QColor(0x1F, 0x29, 0x37);
        break;
    case Preset::DarkSlate:
        track_color_ = QColor(0x37, 0x41, 0x51);
        progress_from_ = QColor(0x60, 0xA5, 0xFA);
        progress_to_ = QColor(0x3B, 0x82, 0xF6);
        tick_color_ = QColor(0x8A, 0x96, 0xA8);
        dot_fill_color_ = QColor(0x60, 0xA5, 0xFA);
        dot_outline_color_ = QColor(0x1F, 0x29, 0x37);
        text_color_ = QColor(0xF3, 0xF4, 0xF6);
        break;
    case Preset::NeonNight:
        track_color_ = QColor(0x1A, 0x21, 0x2C);
        progress_from_ = QColor(0xFB, 0xBF, 0x24);
        progress_to_ = QColor(0xF9, 0x73, 0x16);
        tick_color_ = QColor(0x4A, 0x55, 0x68);
        dot_fill_color_ = QColor(0xFD, 0xE6, 0x8A);
        dot_outline_color_ = QColor(0x0A, 0x0D, 0x12);
        text_color_ = QColor(0xE6, 0xED, 0xF3);
        break;
    case Preset::FlameOrange:
        track_color_ = QColor(0x2A, 0x1F, 0x18);
        progress_from_ = QColor(0xFB, 0xBF, 0x24);
        progress_to_ = QColor(0xF9, 0x73, 0x16);
        tick_color_ = QColor(0xB0, 0x8C, 0x70);
        dot_fill_color_ = QColor(0xFD, 0xE6, 0x8A);
        dot_outline_color_ = QColor(0x1A, 0x13, 0x10);
        text_color_ = QColor(0xFF, 0xE8, 0xD6);
        break;
    case Preset::ElectricBlue:
        track_color_ = QColor(0x14, 0x28, 0x44);
        progress_from_ = QColor(0x00, 0xD4, 0xFF);
        progress_to_ = QColor(0x00, 0x66, 0xFF);
        tick_color_ = QColor(0x6F, 0x92, 0xB8);
        dot_fill_color_ = QColor(0x00, 0xD4, 0xFF);
        dot_outline_color_ = QColor(0x0A, 0x16, 0x28);
        text_color_ = QColor(0xD6, 0xF0, 0xFF);
        break;
    case Preset::CyberPink:
        track_color_ = QColor(0x22, 0x1A, 0x33);
        progress_from_ = QColor(0xFF, 0x2E, 0x9A);
        progress_to_ = QColor(0x8A, 0x2E, 0xFF);
        tick_color_ = QColor(0x8E, 0x7A, 0xB8);
        dot_fill_color_ = QColor(0xFF, 0x2E, 0x9A);
        dot_outline_color_ = QColor(0x14, 0x10, 0x1F);
        text_color_ = QColor(0xF5, 0xD6, 0xFF);
        break;
    case Preset::WarningYellow:
        track_color_ = QColor(0x33, 0x33, 0x33);
        progress_from_ = QColor(0xFF, 0xD4, 0x00);
        progress_to_ = QColor(0xFF, 0x8C, 0x00);
        tick_color_ = QColor(0xFF, 0xD4, 0x00);
        dot_fill_color_ = QColor(0xFF, 0xD4, 0x00);
        dot_outline_color_ = QColor(0x11, 0x11, 0x11);
        text_color_ = QColor(0xFF, 0xD4, 0x00);
        break;
    case Preset::VenomGreen:
        track_color_ = QColor(0x15, 0x28, 0x1E);
        progress_from_ = QColor(0x00, 0xFF, 0x9D);
        progress_to_ = QColor(0x00, 0xFF, 0xCC);
        tick_color_ = QColor(0x6F, 0xA8, 0x8C);
        dot_fill_color_ = QColor(0x00, 0xFF, 0x9D);
        dot_outline_color_ = QColor(0x0B, 0x14, 0x10);
        text_color_ = QColor(0xC8, 0xFF, 0xE8);
        break;
    }
}

void HalfGauge::DrawGauge(QPainter* painter) {
    const Colors colors = ResolveColors();
    painter->save();
    // 半圆在设计坐标中占 y ∈ [-tick_outer, 0]，把它下移让其垂直居中
    painter->translate(0.0, tick_outer_radius_ / 2.0);

    DrawTrack(painter, colors);
    DrawProgress(painter, colors);
    DrawTicks(painter, colors);
    DrawDot(painter, colors);
    DrawValue(painter, colors);

    painter->restore();
}

void HalfGauge::DrawTrack(QPainter* painter, const Colors& colors) {
    const QRectF rect(-ring_radius_, -ring_radius_, ring_radius_ * 2, ring_radius_ * 2);

    painter->save();
    painter->setPen(QPen(colors.track, ring_width_, Qt::SolidLine, Qt::RoundCap));
    painter->setBrush(Qt::NoBrush);
    painter->drawArc(rect, kQtStartDeg * 16, kQtSpanDeg * 16);
    painter->restore();
}

void HalfGauge::DrawProgress(QPainter* painter, const Colors& colors) {
    const double t = NormalizedValue();
    if (t <= 0.0) {
        return;
    }

    const QRectF rect(-ring_radius_, -ring_radius_, ring_radius_ * 2, ring_radius_ * 2);
    const int qt_span = -qRound(180.0 * t);

    QLinearGradient grad(QPointF(-ring_radius_, 0.0), QPointF(ring_radius_, 0.0));
    grad.setColorAt(0.0, colors.progress_from);
    grad.setColorAt(1.0, colors.progress_to);

    if (glow_enabled_) {
        QColor glow = colors.progress_from;
        glow.setAlpha(70);
        painter->save();
        painter->setPen(QPen(glow, ring_width_ + 8.0, Qt::SolidLine, Qt::RoundCap));
        painter->setBrush(Qt::NoBrush);
        painter->drawArc(rect, kQtStartDeg * 16, qt_span * 16);
        painter->restore();
    }

    painter->save();
    painter->setPen(QPen(QBrush(grad), ring_width_, Qt::SolidLine, Qt::RoundCap));
    painter->setBrush(Qt::NoBrush);
    painter->drawArc(rect, kQtStartDeg * 16, qt_span * 16);
    painter->restore();
}

void HalfGauge::DrawTicks(QPainter* painter, const Colors& colors) {
    if (tick_count_ <= 1) {
        return;
    }

    painter->save();
    painter->setPen(QPen(colors.tick, 2.0, Qt::SolidLine, Qt::RoundCap));

    for (int i = 0; i < tick_count_; ++i) {
        const qreal t = static_cast<qreal>(i) / (tick_count_ - 1);
        const qreal angle = QtAngleFromT(t);

        const QPointF p1 = PolarQt(tick_inner_radius_, angle);
        const QPointF p2 = PolarQt(tick_outer_radius_, angle);
        painter->drawLine(p1, p2);
    }
    painter->restore();
}

void HalfGauge::DrawDot(QPainter* painter, const Colors& colors) {
    const qreal angle = QtAngleFromT(NormalizedValue());
    const QPointF point = PolarQt(ring_radius_, angle);

    painter->save();
    painter->setPen(QPen(colors.dot_outline, 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(colors.dot_fill);
    painter->drawEllipse(point, dot_radius_, dot_radius_);
    painter->restore();
}

void HalfGauge::DrawValue(QPainter* painter, const Colors& colors) {
    painter->save();
    painter->setPen(colors.text);

    QFont text_font = painter->font();
    text_font.setPixelSize(value_font_size_);
    text_font.setBold(true);
    painter->setFont(text_font);

    const QString text = QString::number(DisplayValue(), 'f', precision_) + suffix_;
    const QRectF rect(-90.0, kValueYOffset - 24.0, 180.0, 48.0);
    painter->drawText(rect, Qt::AlignCenter, text);

    painter->restore();
}
