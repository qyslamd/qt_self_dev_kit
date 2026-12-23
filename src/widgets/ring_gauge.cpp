#include "widgets/ring_gauge.h"

#include "theme/theme_paint.h"

#include <QFont>
#include <QLinearGradient>
#include <QPainter>

namespace {

// 进度弧起点固定在 12 点钟方向：
// Qt 角度 0° 在 3 点钟，逆时针为正，因此 12 点钟 = +90°
constexpr int kQtStartAngle = 90;
constexpr double kFullCircleDeg = 360.0;

// 中心文字布局（以控件中心为原点）
constexpr qreal kValueBaselineOffset = -4.0;
constexpr qreal kCaptionBaselineOffset = 25.0;

}  // namespace

RingGauge::RingGauge(QWidget* parent) : GaugeBase(parent) {}

void RingGauge::SetRingRadius(qreal radius) {
    radius = qMax(1.0, radius);
    if (qFuzzyCompare(ring_radius_, radius)) {
        return;
    }
    ring_radius_ = radius;
    update();
}

qreal RingGauge::RingRadius() const {
    return ring_radius_;
}

void RingGauge::SetRingWidth(qreal width) {
    width = qMax(0.5, width);
    if (qFuzzyCompare(ring_width_, width)) {
        return;
    }
    ring_width_ = width;
    update();
}

qreal RingGauge::RingWidth() const {
    return ring_width_;
}

void RingGauge::SetCaption(const QString& text) {
    if (caption_ == text) {
        return;
    }
    caption_ = text;
    update();
}

QString RingGauge::Caption() const {
    return caption_;
}

void RingGauge::SetValueFontSize(int px) {
    px = qMax(4, px);
    if (value_font_size_ == px) {
        return;
    }
    value_font_size_ = px;
    update();
}

int RingGauge::ValueFontSize() const {
    return value_font_size_;
}

void RingGauge::SetCaptionFontSize(int px) {
    px = qMax(4, px);
    if (caption_font_size_ == px) {
        return;
    }
    caption_font_size_ = px;
    update();
}

int RingGauge::CaptionFontSize() const {
    return caption_font_size_;
}

void RingGauge::SetTrackColor(const QColor& color) {
    track_color_ = color;
    update();
}

QColor RingGauge::TrackColor() const {
    return ResolveColors().track;
}

void RingGauge::SetProgressColors(const QColor& from, const QColor& to) {
    progress_from_ = from;
    progress_to_ = to;
    update();
}

QColor RingGauge::ProgressFromColor() const {
    return ResolveColors().progress_from;
}

QColor RingGauge::ProgressToColor() const {
    return ResolveColors().progress_to;
}

void RingGauge::SetTextColor(const QColor& color) {
    text_color_ = color;
    update();
}

QColor RingGauge::TextColor() const {
    return ResolveColors().text;
}

void RingGauge::SetCaptionColor(const QColor& color) {
    caption_color_ = color;
    update();
}

QColor RingGauge::CaptionColor() const {
    return ResolveColors().caption;
}

RingGauge::Colors RingGauge::ResolveColors() const {
    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    Colors colors;
    colors.track = theme_paint::Resolve(track_color_, palette.border);
    colors.progress_from = theme_paint::Resolve(progress_from_, palette.accent.hover);
    colors.progress_to = theme_paint::Resolve(progress_to_, palette.accent.pressed);
    colors.text = theme_paint::Resolve(text_color_, palette.ink);
    colors.caption = theme_paint::Resolve(caption_color_, palette.ink_muted);
    return colors;
}

void RingGauge::ApplyPresetColors(Preset preset) {
    switch (preset) {
    case Preset::Default:
        track_color_ = QColor();
        progress_from_ = QColor();
        progress_to_ = QColor();
        text_color_ = QColor();
        caption_color_ = QColor();
        break;
    case Preset::SoftLight:
        track_color_ = QColor(0xE5, 0xE7, 0xEB);
        progress_from_ = QColor(0x22, 0xC5, 0x5E);
        progress_to_ = QColor(0x16, 0xA3, 0x4A);
        text_color_ = QColor(0x1F, 0x29, 0x37);
        caption_color_ = QColor(0x9C, 0xA3, 0xAF);
        break;
    case Preset::DarkSlate:
        track_color_ = QColor(0x37, 0x41, 0x51);
        progress_from_ = QColor(0x60, 0xA5, 0xFA);
        progress_to_ = QColor(0x3B, 0x82, 0xF6);
        text_color_ = QColor(0xF3, 0xF4, 0xF6);
        caption_color_ = QColor(0x8A, 0x96, 0xA8);
        break;
    case Preset::NeonNight:
        track_color_ = QColor(0x1A, 0x21, 0x2C);
        progress_from_ = QColor(0x39, 0xFF, 0x88);
        progress_to_ = QColor(0x00, 0xD4, 0xFF);
        text_color_ = QColor(0xE6, 0xED, 0xF3);
        caption_color_ = QColor(0x7A, 0x86, 0x99);
        break;
    case Preset::FlameOrange:
        track_color_ = QColor(0x2A, 0x1F, 0x18);
        progress_from_ = QColor(0xFF, 0xD4, 0x00);
        progress_to_ = QColor(0xFF, 0x2E, 0x00);
        text_color_ = QColor(0xFF, 0xE8, 0xD6);
        caption_color_ = QColor(0xB0, 0x8C, 0x70);
        break;
    case Preset::ElectricBlue:
        track_color_ = QColor(0x14, 0x28, 0x44);
        progress_from_ = QColor(0x00, 0xD4, 0xFF);
        progress_to_ = QColor(0x00, 0x66, 0xFF);
        text_color_ = QColor(0xD6, 0xF0, 0xFF);
        caption_color_ = QColor(0x6F, 0x92, 0xB8);
        break;
    case Preset::CyberPink:
        track_color_ = QColor(0x22, 0x1A, 0x33);
        progress_from_ = QColor(0xFF, 0x2E, 0x9A);
        progress_to_ = QColor(0x8A, 0x2E, 0xFF);
        text_color_ = QColor(0xF5, 0xD6, 0xFF);
        caption_color_ = QColor(0x8E, 0x7A, 0xB8);
        break;
    case Preset::WarningYellow:
        track_color_ = QColor(0x33, 0x33, 0x33);
        progress_from_ = QColor(0xFF, 0xD4, 0x00);
        progress_to_ = QColor(0xFF, 0x8C, 0x00);
        text_color_ = QColor(0xFF, 0xD4, 0x00);
        caption_color_ = QColor(0xB8, 0x99, 0x00);
        break;
    case Preset::VenomGreen:
        track_color_ = QColor(0x15, 0x28, 0x1E);
        progress_from_ = QColor(0x00, 0xFF, 0x9D);
        progress_to_ = QColor(0x00, 0xFF, 0xCC);
        text_color_ = QColor(0xC8, 0xFF, 0xE8);
        caption_color_ = QColor(0x6F, 0xA8, 0x8C);
        break;
    }
}

void RingGauge::DrawGauge(QPainter* painter) {
    const Colors colors = ResolveColors();
    DrawTrack(painter, colors);
    DrawProgress(painter, colors);
    DrawValue(painter, colors);
    DrawCaption(painter, colors);
}

void RingGauge::DrawTrack(QPainter* painter, const Colors& colors) {
    const QRectF rect(-ring_radius_, -ring_radius_, ring_radius_ * 2, ring_radius_ * 2);

    painter->save();
    painter->setPen(QPen(colors.track, ring_width_, Qt::SolidLine, Qt::RoundCap));
    painter->setBrush(Qt::NoBrush);
    painter->drawEllipse(rect);
    painter->restore();
}

void RingGauge::DrawProgress(QPainter* painter, const Colors& colors) {
    const double t = NormalizedValue();
    if (t <= 0.0) {
        return;
    }

    const QRectF rect(-ring_radius_, -ring_radius_, ring_radius_ * 2, ring_radius_ * 2);
    const int qt_start = kQtStartAngle;
    const int qt_span = -qRound(kFullCircleDeg * t);

    QLinearGradient grad(QPointF(-ring_radius_, -ring_radius_), QPointF(ring_radius_, ring_radius_));
    grad.setColorAt(0.0, colors.progress_from);
    grad.setColorAt(1.0, colors.progress_to);

    painter->save();
    painter->setPen(QPen(QBrush(grad), ring_width_, Qt::SolidLine, Qt::RoundCap));
    painter->setBrush(Qt::NoBrush);
    painter->drawArc(rect, qt_start * 16, qt_span * 16);
    painter->restore();
}

void RingGauge::DrawValue(QPainter* painter, const Colors& colors) {
    painter->save();
    painter->setPen(colors.text);

    QFont text_font = painter->font();
    text_font.setPixelSize(value_font_size_);
    text_font.setBold(true);
    painter->setFont(text_font);

    const QString text = QString::number(DisplayValue(), 'f', precision_) + suffix_;
    const QRectF rect(-90, kValueBaselineOffset - 32, 180, 64);
    painter->drawText(rect, Qt::AlignCenter, text);

    painter->restore();
}

void RingGauge::DrawCaption(QPainter* painter, const Colors& colors) {
    if (caption_.isEmpty()) {
        return;
    }

    painter->save();
    painter->setPen(colors.caption);

    QFont caption_font = painter->font();
    caption_font.setPixelSize(caption_font_size_);
    caption_font.setBold(false);
    caption_font.setLetterSpacing(QFont::AbsoluteSpacing, 2.0);
    painter->setFont(caption_font);

    const QRectF rect(-90, kCaptionBaselineOffset - 10, 180, 20);
    painter->drawText(rect, Qt::AlignCenter, caption_);

    painter->restore();
}
