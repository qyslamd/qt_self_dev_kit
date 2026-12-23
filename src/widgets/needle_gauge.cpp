#include "widgets/needle_gauge.h"

#include "theme/theme_paint.h"

#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QtMath>

namespace {

constexpr qreal kPi = 3.14159265358979323846;

constexpr qreal kArcRadius = 70.0;
constexpr qreal kArcWidth = 10.0;
constexpr qreal kNeedleLength = 58.0;
constexpr qreal kNeedleWidth = 3.0;
constexpr qreal kHubRadius = 9.0;
constexpr qreal kHubDotRadius = 4.0;
constexpr qreal kHubStroke = 2.0;
constexpr qreal kTickInnerMajor = 79.0;
constexpr qreal kTickInnerMinor = 83.0;
constexpr qreal kTickOuter = 88.0;
constexpr qreal kTickMajorW = 2.0;
constexpr qreal kTickMinorW = 1.0;
constexpr qreal kValueY = 50.0;
constexpr int kValueFontSize = 17;

QPointF Polar(qreal radius, qreal html_deg) {
    const qreal rad = html_deg * kPi / 180.0;
    return QPointF(radius * qCos(rad), radius * qSin(rad));
}

int HtmlToQtAngle(int html_angle) {
    int qt = 360 - html_angle;
    qt %= 360;
    if (qt < 0) {
        qt += 360;
    }
    return qt;
}

}  // namespace

NeedleGauge::NeedleGauge(QWidget* parent) : GaugeBase(parent) {}

int NeedleGauge::DesignExtent() const {
    return qRound(kTickOuter * 2) + 14;
}

void NeedleGauge::SetScaleMajor(int count) {
    if (count <= 0 || count == scale_major_) {
        return;
    }
    scale_major_ = count;
    update();
}

int NeedleGauge::ScaleMajor() const {
    return scale_major_;
}

void NeedleGauge::SetScaleMinor(int count) {
    if (count <= 0 || count == scale_minor_) {
        return;
    }
    scale_minor_ = count;
    update();
}

int NeedleGauge::ScaleMinor() const {
    return scale_minor_;
}

void NeedleGauge::SetStartAngle(int deg) {
    if (deg == start_angle_) {
        return;
    }
    start_angle_ = deg;
    update();
}

int NeedleGauge::StartAngle() const {
    return start_angle_;
}

void NeedleGauge::SetSweepAngle(int deg) {
    if (deg == sweep_angle_) {
        return;
    }
    sweep_angle_ = deg;
    update();
}

int NeedleGauge::SweepAngle() const {
    return sweep_angle_;
}

void NeedleGauge::SetWarnFrom(double value) {
    if (qAbs(warn_from_ - value) < 1e-9) {
        return;
    }
    warn_from_ = value;
    update();
}

double NeedleGauge::WarnFrom() const {
    return warn_from_;
}

void NeedleGauge::SetTrackColor(const QColor& color) {
    track_color_ = color;
    update();
}

QColor NeedleGauge::TrackColor() const {
    return ResolveColors().track;
}

void NeedleGauge::SetProgressColors(const QColor& from, const QColor& to) {
    progress_from_ = from;
    progress_to_ = to;
    update();
}

QColor NeedleGauge::ProgressFromColor() const {
    return ResolveColors().progress_from;
}

QColor NeedleGauge::ProgressToColor() const {
    return ResolveColors().progress_to;
}

void NeedleGauge::SetScaleColor(const QColor& color) {
    scale_color_ = color;
    update();
}

QColor NeedleGauge::ScaleColor() const {
    return ResolveColors().scale;
}

void NeedleGauge::SetWarnColor(const QColor& color) {
    warn_color_ = color;
    update();
}

QColor NeedleGauge::WarnColor() const {
    return ResolveColors().warn;
}

void NeedleGauge::SetNeedleColor(const QColor& color) {
    needle_color_ = color;
    update();
}

QColor NeedleGauge::NeedleColor() const {
    return ResolveColors().needle;
}

void NeedleGauge::SetHubColor(const QColor& color) {
    hub_color_ = color;
    update();
}

QColor NeedleGauge::HubColor() const {
    return ResolveColors().hub;
}

void NeedleGauge::SetTextColor(const QColor& color) {
    text_color_ = color;
    update();
}

QColor NeedleGauge::TextColor() const {
    return ResolveColors().text;
}

NeedleGauge::Colors NeedleGauge::ResolveColors() const {
    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    Colors colors;
    colors.track = theme_paint::Resolve(track_color_, palette.border);
    colors.progress_from = theme_paint::Resolve(progress_from_, palette.accent.hover);
    colors.progress_to = theme_paint::Resolve(progress_to_, palette.accent.pressed);
    colors.scale = theme_paint::Resolve(scale_color_, palette.ink_muted);
    colors.warn = theme_paint::Resolve(warn_color_, palette.danger);
    colors.needle = theme_paint::Resolve(needle_color_, palette.accent.accent);
    colors.hub = theme_paint::Resolve(hub_color_, palette.surface_alt);
    colors.text = theme_paint::Resolve(text_color_, palette.ink);
    return colors;
}

void NeedleGauge::ApplyPresetColors(Preset preset) {
    switch (preset) {
    case Preset::Default:
        track_color_ = QColor();
        progress_from_ = QColor();
        progress_to_ = QColor();
        scale_color_ = QColor();
        warn_color_ = QColor();
        needle_color_ = QColor();
        hub_color_ = QColor();
        text_color_ = QColor();
        break;
    case Preset::SoftLight:
        track_color_ = QColor(0xE5, 0xE7, 0xEB);
        progress_from_ = QColor(0x22, 0xC5, 0x5E);
        progress_to_ = QColor(0x16, 0xA3, 0x4A);
        scale_color_ = QColor(0x6B, 0x72, 0x80);
        warn_color_ = QColor(0xEF, 0x44, 0x44);
        needle_color_ = QColor(0x22, 0xC5, 0x5E);
        hub_color_ = QColor(0xE5, 0xE7, 0xEB);
        text_color_ = QColor(0x1F, 0x29, 0x37);
        break;
    case Preset::DarkSlate:
        track_color_ = QColor(0x37, 0x41, 0x51);
        progress_from_ = QColor(0x60, 0xA5, 0xFA);
        progress_to_ = QColor(0x3B, 0x82, 0xF6);
        scale_color_ = QColor(0x8A, 0x96, 0xA8);
        warn_color_ = QColor(0xF8, 0x71, 0x71);
        needle_color_ = QColor(0x60, 0xA5, 0xFA);
        hub_color_ = QColor(0x37, 0x41, 0x51);
        text_color_ = QColor(0xF3, 0xF4, 0xF6);
        break;
    case Preset::NeonNight:
        track_color_ = QColor(0x1A, 0x21, 0x2C);
        progress_from_ = QColor(0x22, 0xD3, 0xEE);
        progress_to_ = QColor(0x3B, 0x82, 0xF6);
        scale_color_ = QColor(0x4A, 0x55, 0x68);
        warn_color_ = QColor(0xF8, 0x71, 0x71);
        needle_color_ = QColor(0xF8, 0x71, 0x71);
        hub_color_ = QColor(0x1E, 0x26, 0x33);
        text_color_ = QColor(0xE6, 0xED, 0xF3);
        break;
    case Preset::FlameOrange:
        track_color_ = QColor(0x2A, 0x1F, 0x18);
        progress_from_ = QColor(0xFB, 0xBF, 0x24);
        progress_to_ = QColor(0xF9, 0x73, 0x16);
        scale_color_ = QColor(0xB0, 0x8C, 0x70);
        warn_color_ = QColor(0xFF, 0x2E, 0x00);
        needle_color_ = QColor(0xFF, 0x6B, 0x1A);
        hub_color_ = QColor(0x2A, 0x1F, 0x18);
        text_color_ = QColor(0xFF, 0xE8, 0xD6);
        break;
    case Preset::ElectricBlue:
        track_color_ = QColor(0x14, 0x28, 0x44);
        progress_from_ = QColor(0x00, 0xD4, 0xFF);
        progress_to_ = QColor(0x00, 0x66, 0xFF);
        scale_color_ = QColor(0x6F, 0x92, 0xB8);
        warn_color_ = QColor(0xFF, 0x2E, 0x9A);
        needle_color_ = QColor(0x00, 0xD4, 0xFF);
        hub_color_ = QColor(0x14, 0x28, 0x44);
        text_color_ = QColor(0xD6, 0xF0, 0xFF);
        break;
    case Preset::CyberPink:
        track_color_ = QColor(0x22, 0x1A, 0x33);
        progress_from_ = QColor(0xFF, 0x2E, 0x9A);
        progress_to_ = QColor(0x8A, 0x2E, 0xFF);
        scale_color_ = QColor(0x8E, 0x7A, 0xB8);
        warn_color_ = QColor(0xFF, 0x2E, 0x9A);
        needle_color_ = QColor(0xFF, 0x2E, 0x9A);
        hub_color_ = QColor(0x22, 0x1A, 0x33);
        text_color_ = QColor(0xF5, 0xD6, 0xFF);
        break;
    case Preset::WarningYellow:
        track_color_ = QColor(0x33, 0x33, 0x33);
        progress_from_ = QColor(0xFF, 0xD4, 0x00);
        progress_to_ = QColor(0xFF, 0x8C, 0x00);
        scale_color_ = QColor(0xFF, 0xD4, 0x00);
        warn_color_ = QColor(0xFF, 0x2E, 0x00);
        needle_color_ = QColor(0xFF, 0xD4, 0x00);
        hub_color_ = QColor(0x33, 0x33, 0x33);
        text_color_ = QColor(0xFF, 0xD4, 0x00);
        break;
    case Preset::VenomGreen:
        track_color_ = QColor(0x15, 0x28, 0x1E);
        progress_from_ = QColor(0x00, 0xFF, 0x9D);
        progress_to_ = QColor(0x00, 0xFF, 0xCC);
        scale_color_ = QColor(0x6F, 0xA8, 0x8C);
        warn_color_ = QColor(0xFF, 0xD4, 0x00);
        needle_color_ = QColor(0x00, 0xFF, 0x9D);
        hub_color_ = QColor(0x15, 0x28, 0x1E);
        text_color_ = QColor(0xC8, 0xFF, 0xE8);
        break;
    }
}

void NeedleGauge::DrawGauge(QPainter* painter) {
    const Colors colors = ResolveColors();
    DrawScale(painter, colors);
    DrawTrack(painter, colors);
    DrawProgress(painter, colors);
    DrawNeedle(painter, colors);
    DrawHub(painter, colors);
    DrawValue(painter, colors);
}

void NeedleGauge::DrawScale(QPainter* painter, const Colors& colors) {
    if (scale_major_ <= 0 || scale_minor_ <= 0) {
        return;
    }
    const int total = scale_major_ * scale_minor_;
    const double range = max_value_ - min_value_;

    painter->save();
    painter->setBrush(Qt::NoBrush);

    for (int i = 0; i <= total; ++i) {
        const bool is_major = (i % scale_minor_ == 0);
        const double t = static_cast<double>(i) / total;
        const double angle = start_angle_ + sweep_angle_ * t;
        const double r_in = is_major ? kTickInnerMajor : kTickInnerMinor;

        const QPointF a = Polar(r_in, angle);
        const QPointF b = Polar(kTickOuter, angle);

        const double tick_value = min_value_ + range * t;
        const bool in_warn = (warn_from_ > min_value_ && tick_value >= warn_from_ - 1e-9);
        const QColor color = in_warn ? colors.warn : colors.scale;
        const qreal width = is_major ? kTickMajorW : kTickMinorW;

        painter->setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap));
        painter->drawLine(a, b);
    }
    painter->restore();
}

void NeedleGauge::DrawTrack(QPainter* painter, const Colors& colors) {
    const QRectF rect(-kArcRadius, -kArcRadius, kArcRadius * 2, kArcRadius * 2);
    const int qt_start = HtmlToQtAngle(start_angle_);
    const int qt_span = -sweep_angle_;

    painter->save();
    painter->setPen(QPen(colors.track, kArcWidth, Qt::SolidLine, Qt::RoundCap));
    painter->setBrush(Qt::NoBrush);
    painter->drawArc(rect, qt_start * 16, qt_span * 16);
    painter->restore();
}

void NeedleGauge::DrawProgress(QPainter* painter, const Colors& colors) {
    const double t = NormalizedValue();
    if (t <= 0.0) {
        return;
    }

    const QRectF rect(-kArcRadius, -kArcRadius, kArcRadius * 2, kArcRadius * 2);
    const int qt_start = HtmlToQtAngle(start_angle_);
    const int qt_span = -qRound(sweep_angle_ * t);

    QLinearGradient grad(QPointF(-kArcRadius, -kArcRadius), QPointF(kArcRadius, kArcRadius));
    grad.setColorAt(0.0, colors.progress_from);
    grad.setColorAt(1.0, colors.progress_to);

    painter->save();
    painter->setPen(QPen(QBrush(grad), kArcWidth, Qt::SolidLine, Qt::RoundCap));
    painter->setBrush(Qt::NoBrush);
    painter->drawArc(rect, qt_start * 16, qt_span * 16);
    painter->restore();
}

void NeedleGauge::DrawNeedle(QPainter* painter, const Colors& colors) {
    const double angle = start_angle_ + sweep_angle_ * NormalizedValue();
    const QPointF tip = Polar(kNeedleLength, angle);

    painter->save();
    painter->setPen(QPen(colors.needle, kNeedleWidth, Qt::SolidLine, Qt::RoundCap));
    painter->drawLine(QPointF(0, 0), tip);
    painter->restore();
}

void NeedleGauge::DrawHub(QPainter* painter, const Colors& colors) {
    painter->save();
    painter->setPen(QPen(colors.hub.darker(180), kHubStroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(colors.hub);
    painter->drawEllipse(QPointF(0, 0), kHubRadius, kHubRadius);

    painter->setPen(Qt::NoPen);
    painter->setBrush(colors.needle);
    painter->drawEllipse(QPointF(0, 0), kHubDotRadius, kHubDotRadius);
    painter->restore();
}

void NeedleGauge::DrawValue(QPainter* painter, const Colors& colors) {
    painter->save();
    painter->setPen(colors.text);
    QFont text_font = painter->font();
    text_font.setPixelSize(kValueFontSize);
    text_font.setBold(true);
    painter->setFont(text_font);

    const QString text = QString::number(DisplayValue(), 'f', precision_) + suffix_;
    painter->drawText(QRectF(-60, kValueY - 14, 120, 28), Qt::AlignCenter, text);
    painter->restore();
}
