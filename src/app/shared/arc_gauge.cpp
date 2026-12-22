#include "shared/arc_gauge.h"

#include "shared/design_tokens.h"
#include "shared/theme_paint.h"

#include <QFont>
#include <QPainter>
#include <QPolygon>
#include <QtMath>

ArcGauge::ArcGauge(QWidget* parent) : GaugeBase(parent) {}

void ArcGauge::SetScaleMajor(int scale_major) {
    if (scale_major <= 0 || scale_major == scale_major_) {
        return;
    }
    scale_major_ = scale_major;
    update();
}

int ArcGauge::ScaleMajor() const {
    return scale_major_;
}

void ArcGauge::SetScaleMinor(int scale_minor) {
    if (scale_minor <= 0 || scale_minor == scale_minor_) {
        return;
    }
    scale_minor_ = scale_minor;
    update();
}

int ArcGauge::ScaleMinor() const {
    return scale_minor_;
}

void ArcGauge::SetStartAngle(int start_angle) {
    if (start_angle == start_angle_) {
        return;
    }
    start_angle_ = start_angle;
    update();
}

int ArcGauge::StartAngle() const {
    return start_angle_;
}

void ArcGauge::SetEndAngle(int end_angle) {
    if (end_angle == end_angle_) {
        return;
    }
    end_angle_ = end_angle;
    update();
}

int ArcGauge::EndAngle() const {
    return end_angle_;
}

void ArcGauge::SetPointerStyle(PointerStyle style) {
    pointer_style_ = style;
    update();
}

ArcGauge::PointerStyle ArcGauge::GetPointerStyle() const {
    return pointer_style_;
}

void ArcGauge::SetPieStyle(PieStyle style) {
    pie_style_ = style;
    update();
}

ArcGauge::PieStyle ArcGauge::GetPieStyle() const {
    return pie_style_;
}

void ArcGauge::SetRingColor(const QColor& color) {
    ring_color_ = color;
    update();
}

QColor ArcGauge::RingColor() const {
    return ResolveColors().ring;
}

void ArcGauge::SetFaceColor(const QColor& color) {
    face_color_ = color;
    update();
}

QColor ArcGauge::FaceColor() const {
    return ResolveColors().face;
}

void ArcGauge::SetScaleColor(const QColor& color) {
    scale_color_ = color;
    update();
}

QColor ArcGauge::ScaleColor() const {
    return ResolveColors().scale;
}

void ArcGauge::SetPointerColor(const QColor& color) {
    pointer_color_ = color;
    update();
}

QColor ArcGauge::PointerColor() const {
    return ResolveColors().pointer;
}

void ArcGauge::SetTextColor(const QColor& color) {
    text_color_ = color;
    update();
}

QColor ArcGauge::TextColor() const {
    return ResolveColors().text;
}

void ArcGauge::SetBandColors(const QColor& start, const QColor& mid, const QColor& end) {
    band_start_ = start;
    band_mid_ = mid;
    band_end_ = end;
    update();
}

QColor ArcGauge::BandStartColor() const {
    return ResolveColors().band_start;
}

QColor ArcGauge::BandMidColor() const {
    return ResolveColors().band_mid;
}

QColor ArcGauge::BandEndColor() const {
    return ResolveColors().band_end;
}

ArcGauge::Colors ArcGauge::ResolveColors() const {
    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    Colors colors;
    colors.ring = theme_paint::Resolve(ring_color_, palette.border);
    colors.face = theme_paint::Resolve(face_color_, palette.card);
    colors.band_start = theme_paint::Resolve(band_start_, palette.success);
    colors.band_mid = theme_paint::Resolve(band_mid_, design_tokens::WarningColor());
    colors.band_end = theme_paint::Resolve(band_end_, palette.danger);
    colors.scale = theme_paint::Resolve(scale_color_, palette.ink_muted);
    colors.pointer = theme_paint::Resolve(pointer_color_, palette.accent.accent);
    colors.text = theme_paint::Resolve(text_color_, palette.ink);
    return colors;
}

void ArcGauge::ApplyPresetColors(Preset preset) {
    switch (preset) {
    case Preset::Default:
        // 清空覆盖，绘制时按主题令牌解析
        ring_color_ = QColor();
        face_color_ = QColor();
        scale_color_ = QColor();
        pointer_color_ = QColor();
        text_color_ = QColor();
        band_start_ = QColor();
        band_mid_ = QColor();
        band_end_ = QColor();
        break;
    case Preset::SoftLight:
        ring_color_ = QColor(0xE5, 0xE7, 0xEB);
        face_color_ = QColor(0xFF, 0xFF, 0xFF);
        scale_color_ = QColor(0x6B, 0x72, 0x80);
        pointer_color_ = QColor(0x22, 0xC5, 0x5E);
        text_color_ = QColor(0x1F, 0x29, 0x37);
        band_start_ = QColor(0x22, 0xC5, 0x5E);
        band_mid_ = QColor(0xF5, 0x9E, 0x0B);
        band_end_ = QColor(0xEF, 0x44, 0x44);
        break;
    case Preset::DarkSlate:
        ring_color_ = QColor(0x37, 0x41, 0x51);
        face_color_ = QColor(0x1F, 0x29, 0x37);
        scale_color_ = QColor(0x8A, 0x96, 0xA8);
        pointer_color_ = QColor(0x60, 0xA5, 0xFA);
        text_color_ = QColor(0xF3, 0xF4, 0xF6);
        band_start_ = QColor(0x34, 0xD3, 0x99);
        band_mid_ = QColor(0xFB, 0xBF, 0x24);
        band_end_ = QColor(0xF8, 0x71, 0x71);
        break;
    case Preset::NeonNight:
        ring_color_ = QColor(0x1E, 0x26, 0x33);
        face_color_ = QColor(0x0E, 0x11, 0x16);
        scale_color_ = QColor(0x7A, 0x86, 0x99);
        pointer_color_ = QColor(0x39, 0xFF, 0x88);
        text_color_ = QColor(0xE6, 0xED, 0xF3);
        band_start_ = QColor(0x39, 0xFF, 0x88);
        band_mid_ = QColor(0xFF, 0xD4, 0x00);
        band_end_ = QColor(0xFF, 0x2E, 0x9A);
        break;
    case Preset::FlameOrange:
        ring_color_ = QColor(0x2A, 0x1F, 0x18);
        face_color_ = QColor(0x1A, 0x13, 0x10);
        scale_color_ = QColor(0xB0, 0x8C, 0x70);
        pointer_color_ = QColor(0xFF, 0x6B, 0x1A);
        text_color_ = QColor(0xFF, 0xE8, 0xD6);
        band_start_ = QColor(0xFF, 0xD4, 0x00);
        band_mid_ = QColor(0xFF, 0x6B, 0x1A);
        band_end_ = QColor(0xFF, 0x2E, 0x00);
        break;
    case Preset::ElectricBlue:
        ring_color_ = QColor(0x14, 0x28, 0x44);
        face_color_ = QColor(0x0A, 0x16, 0x28);
        scale_color_ = QColor(0x6F, 0x92, 0xB8);
        pointer_color_ = QColor(0x00, 0xD4, 0xFF);
        text_color_ = QColor(0xD6, 0xF0, 0xFF);
        band_start_ = QColor(0x00, 0xD4, 0xFF);
        band_mid_ = QColor(0x00, 0xA3, 0xFF);
        band_end_ = QColor(0x00, 0x66, 0xFF);
        break;
    case Preset::CyberPink:
        ring_color_ = QColor(0x22, 0x1A, 0x33);
        face_color_ = QColor(0x14, 0x10, 0x1F);
        scale_color_ = QColor(0x8E, 0x7A, 0xB8);
        pointer_color_ = QColor(0xFF, 0x2E, 0x9A);
        text_color_ = QColor(0xF5, 0xD6, 0xFF);
        band_start_ = QColor(0x00, 0xFF, 0x9D);
        band_mid_ = QColor(0xFF, 0x2E, 0x9A);
        band_end_ = QColor(0x8A, 0x2E, 0xFF);
        break;
    case Preset::WarningYellow:
        ring_color_ = QColor(0x33, 0x33, 0x33);
        face_color_ = QColor(0x11, 0x11, 0x11);
        scale_color_ = QColor(0xFF, 0xD4, 0x00);
        pointer_color_ = QColor(0xFF, 0xD4, 0x00);
        text_color_ = QColor(0xFF, 0xD4, 0x00);
        band_start_ = QColor(0x22, 0xC5, 0x5E);
        band_mid_ = QColor(0xFF, 0xD4, 0x00);
        band_end_ = QColor(0xEF, 0x44, 0x44);
        break;
    case Preset::VenomGreen:
        ring_color_ = QColor(0x15, 0x28, 0x1E);
        face_color_ = QColor(0x0B, 0x14, 0x10);
        scale_color_ = QColor(0x6F, 0xA8, 0x8C);
        pointer_color_ = QColor(0x00, 0xFF, 0x9D);
        text_color_ = QColor(0xC8, 0xFF, 0xE8);
        band_start_ = QColor(0x00, 0xFF, 0x9D);
        band_mid_ = QColor(0x00, 0xFF, 0xCC);
        band_end_ = QColor(0x22, 0xC5, 0x5E);
        break;
    }
}

void ArcGauge::DrawGauge(QPainter* painter) {
    const Colors colors = ResolveColors();
    DrawOuterCircle(painter, colors);
    DrawInnerCircle(painter, colors);
    DrawColorPie(painter, colors);
    DrawCoverCircle(painter, colors);
    DrawScale(painter, colors);
    DrawScaleNum(painter, colors);

    switch (pointer_style_) {
    case PointerStyle::Circle:
        DrawPointerCircle(painter, colors);
        break;
    case PointerStyle::Indicator:
        DrawPointerIndicator(painter, colors);
        break;
    case PointerStyle::IndicatorR:
        DrawPointerIndicatorR(painter, colors);
        break;
    case PointerStyle::Triangle:
        DrawPointerTriangle(painter, colors);
        break;
    }

    DrawRoundCircle(painter, colors);
    DrawCenterCircle(painter, colors);
    DrawValue(painter, colors);
}

void ArcGauge::DrawOuterCircle(QPainter* painter, const Colors& colors) {
    const int r = 99;
    painter->save();
    painter->setPen(Qt::NoPen);
    painter->setBrush(colors.ring);
    painter->drawEllipse(-r, -r, r * 2, r * 2);
    painter->restore();
}

void ArcGauge::DrawInnerCircle(QPainter* painter, const Colors& colors) {
    const int r = 90;
    painter->save();
    painter->setPen(Qt::NoPen);
    painter->setBrush(colors.face);
    painter->drawEllipse(-r, -r, r * 2, r * 2);
    painter->restore();
}

void ArcGauge::DrawColorPie(QPainter* painter, const Colors& colors) {
    const int r = 60;
    painter->save();
    painter->setPen(Qt::NoPen);
    const QRectF rect(-r, -r, r * 2, r * 2);

    if (pie_style_ == PieStyle::Three) {
        const double angle_all = 360.0 - start_angle_ - end_angle_;
        const double a1 = angle_all * 0.7;
        const double a2 = angle_all * 0.15;
        const double a3 = angle_all * 0.15;
        const int offset = 3;

        painter->setBrush(colors.band_start);
        painter->drawPie(rect, (270 - start_angle_ - a1) * 16, a1 * 16);

        painter->setBrush(colors.band_mid);
        painter->drawPie(rect, (270 - start_angle_ - a1 - a2) * 16 + offset, a2 * 16);

        painter->setBrush(colors.band_end);
        painter->drawPie(rect, (270 - start_angle_ - a1 - a2 - a3) * 16 + offset * 2, a3 * 16);
    } else {
        const double angle_all = 360.0 - start_angle_ - end_angle_;
        const double t = NormalizedValue();
        const double angle_current = angle_all * t;
        const double angle_other = angle_all - angle_current;

        painter->setBrush(colors.band_start);
        painter->drawPie(rect, (270 - start_angle_ - angle_current) * 16, angle_current * 16);

        painter->setBrush(colors.band_end);
        painter->drawPie(rect, (270 - start_angle_ - angle_current - angle_other) * 16, angle_other * 16);
    }
    painter->restore();
}

void ArcGauge::DrawCoverCircle(QPainter* painter, const Colors& colors) {
    const int r = 50;
    painter->save();
    painter->setPen(Qt::NoPen);
    painter->setBrush(colors.face);
    painter->drawEllipse(-r, -r, r * 2, r * 2);
    painter->restore();
}

void ArcGauge::DrawScale(QPainter* painter, const Colors& colors) {
    const int r = 72;
    painter->save();
    painter->rotate(start_angle_);
    const int steps = scale_major_ * scale_minor_;
    const double step = (360.0 - start_angle_ - end_angle_) / steps;

    QPen pen;
    pen.setColor(colors.scale);
    pen.setCapStyle(Qt::RoundCap);

    for (int i = 0; i <= steps; ++i) {
        if (i % scale_minor_ == 0) {
            pen.setWidthF(1.5);
            painter->setPen(pen);
            painter->drawLine(0, r - 10, 0, r);
        } else {
            pen.setWidthF(0.5);
            painter->setPen(pen);
            painter->drawLine(0, r - 5, 0, r);
        }
        painter->rotate(step);
    }
    painter->restore();
}

void ArcGauge::DrawScaleNum(QPainter* painter, const Colors& colors) {
    const int r = 82;
    painter->save();
    painter->setPen(colors.scale);

    const double start_rad = (360 - start_angle_ - 90) * (M_PI / 180);
    const double delta_rad = (360 - start_angle_ - end_angle_) * (M_PI / 180) / scale_major_;

    for (int i = 0; i <= scale_major_; ++i) {
        const double sina = qSin(start_rad - i * delta_rad);
        const double cosa = qCos(start_rad - i * delta_rad);
        const double value = 1.0 * i * ((max_value_ - min_value_) / scale_major_) + min_value_;
        const QString text = QStringLiteral("%1").arg(value, 0, 'f', precision_);
        const double text_w = fontMetrics().horizontalAdvance(text);
        const double text_h = fontMetrics().height();
        painter->drawText(static_cast<int>(r * cosa - text_w / 2), static_cast<int>(-r * sina + text_h / 4), text);
    }
    painter->restore();
}

void ArcGauge::DrawPointerCircle(QPainter* painter, const Colors& colors) {
    const int r = 6;
    const int offset = 30;
    painter->save();
    painter->setPen(Qt::NoPen);
    painter->setBrush(colors.pointer);
    painter->rotate(start_angle_);
    painter->rotate((360.0 - start_angle_ - end_angle_) * NormalizedValue());
    painter->drawEllipse(-r, r + offset, r * 2, r * 2);
    painter->restore();
}

void ArcGauge::DrawPointerIndicator(QPainter* painter, const Colors& colors) {
    const int r = 75;
    painter->save();
    painter->setOpacity(0.8);
    painter->setPen(Qt::NoPen);
    painter->setBrush(colors.pointer);
    QPolygon pts;
    pts.setPoints(3, -5, 0, 5, 0, 0, r);
    painter->rotate(start_angle_);
    painter->rotate((360.0 - start_angle_ - end_angle_) * NormalizedValue());
    painter->drawConvexPolygon(pts);
    painter->restore();
}

void ArcGauge::DrawPointerIndicatorR(QPainter* painter, const Colors& colors) {
    const int r = 75;
    painter->save();
    painter->setOpacity(1.0);
    QPen pen;
    pen.setWidth(1);
    pen.setColor(colors.pointer);
    painter->setPen(pen);
    painter->setBrush(colors.pointer);
    QPolygon pts;
    pts.setPoints(3, -5, 0, 5, 0, 0, r);
    painter->rotate(start_angle_);
    painter->rotate((360.0 - start_angle_ - end_angle_) * NormalizedValue());
    painter->drawConvexPolygon(pts);
    pen.setCapStyle(Qt::RoundCap);
    pen.setWidthF(4);
    painter->setPen(pen);
    painter->drawLine(0, 0, 0, r);
    painter->restore();
}

void ArcGauge::DrawPointerTriangle(QPainter* painter, const Colors& colors) {
    const int r = 10;
    const int offset = 38;
    painter->save();
    painter->setPen(Qt::NoPen);
    painter->setBrush(colors.pointer);
    QPolygon pts;
    pts.setPoints(3, -5, offset, 5, offset, 0, r + offset);
    painter->rotate(start_angle_);
    painter->rotate((360.0 - start_angle_ - end_angle_) * NormalizedValue());
    painter->drawConvexPolygon(pts);
    painter->restore();
}

void ArcGauge::DrawRoundCircle(QPainter* painter, const Colors& colors) {
    const int r = 18;
    painter->save();
    painter->setOpacity(0.8);
    painter->setPen(Qt::NoPen);
    painter->setBrush(colors.pointer);
    painter->drawEllipse(-r, -r, r * 2, r * 2);
    painter->restore();
}

void ArcGauge::DrawCenterCircle(QPainter* painter, const Colors& colors) {
    const int r = 15;
    painter->save();
    painter->setPen(Qt::NoPen);
    painter->setBrush(colors.face);
    painter->drawEllipse(-r, -r, r * 2, r * 2);
    painter->restore();
}

void ArcGauge::DrawValue(QPainter* painter, const Colors& colors) {
    const int r = 100;
    painter->save();
    painter->setPen(colors.text);
    QFont text_font = painter->font();
    text_font.setPixelSize(18);
    painter->setFont(text_font);
    const QString text = QStringLiteral("%1").arg(DisplayValue(), 0, 'f', precision_) + suffix_;
    painter->drawText(QRectF(-r, -r, r * 2, r * 2), Qt::AlignCenter, text);
    painter->restore();
}
