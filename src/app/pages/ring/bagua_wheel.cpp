#include "pages/ring/bagua_wheel.h"

#include "shared/theme_style.h"

#include <QEvent>
#include <QFontMetrics>
#include <QHideEvent>
#include <QPainter>
#include <QPainterPath>
#include <QShowEvent>
#include <QTimer>
#include <QtMath>
#include <cmath>

namespace {

constexpr qreal kOuterMargin = 10.0;
constexpr int kTimerIntervalMs = 33;
constexpr qreal kMaxRotationSpeed = 120.0;

constexpr const char* kSolarTerms[24] = {
    "夏至", "小暑", "大暑", "立秋", "处暑", "白露", "秋分", "寒露", "霜降", "立冬", "小雪", "大雪",
    "冬至", "小寒", "大寒", "立春", "雨水", "惊蛰", "春分", "清明", "谷雨", "立夏", "小满", "芒种",
};

enum class FiveElement {
    Metal,
    Wood,
    Water,
    Fire,
    Earth,
};

struct Trigram {
    const char* name;
    bool top;
    bool middle;
    bool bottom;
    FiveElement element;
};

// 单个卦的固有五行：乾兑金、离火、震巽木、坎水、艮坤土
constexpr Trigram kTrigrams[8] = {
    {"乾", true, true, true, FiveElement::Metal},   {"兑", false, true, true, FiveElement::Metal},
    {"离", true, false, true, FiveElement::Fire},   {"震", false, false, true, FiveElement::Wood},
    {"巽", true, true, false, FiveElement::Wood},   {"坎", false, true, false, FiveElement::Water},
    {"艮", true, false, false, FiveElement::Earth}, {"坤", false, false, false, FiveElement::Earth},
};

// 后天八卦（文王）：离南、坤西南、兑西、乾西北、坎北、艮东北、震东、巽东南
constexpr int kLaterHeavenOrder[8] = {2, 7, 1, 0, 5, 6, 3, 4};
// 先天八卦（伏羲）：乾南、巽西南、坎西、艮西北、坤北、震东北、离东、兑东南
constexpr int kEarlierHeavenOrder[8] = {0, 4, 5, 6, 7, 3, 2, 1};

QColor TraditionalElementColor(FiveElement element) {
    switch (element) {
    case FiveElement::Metal:
        return QColor(0xD4, 0xAF, 0x37);  // 金
    case FiveElement::Wood:
        return QColor(0x2E, 0x9E, 0x5F);  // 木
    case FiveElement::Water:
        return QColor(0x2B, 0x7F, 0xBF);  // 水
    case FiveElement::Fire:
        return QColor(0xD9, 0x4A, 0x3D);  // 火
    case FiveElement::Earth:
        return QColor(0xA9, 0x71, 0x2E);  // 土
    }
    return QColor();
}

QColor WithAlpha(const QColor& color, int alpha) {
    QColor result = color;
    result.setAlpha(alpha);
    return result;
}

QPainterPath RingPath(qreal outer_radius, qreal inner_radius) {
    QPainterPath path;
    path.setFillRule(Qt::OddEvenFill);
    if (outer_radius > 0.5) {
        path.addEllipse(QPointF(0.0, 0.0), outer_radius, outer_radius);
    }
    if (inner_radius > 0.5) {
        path.addEllipse(QPointF(0.0, 0.0), inner_radius, inner_radius);
    }
    return path;
}

void DrawRadialText(QPainter& painter, const QString& text, qreal radius, qreal font_px, const QColor& color,
                    qreal angle_deg) {
    painter.save();
    painter.rotate(angle_deg);
    QFont font = painter.font();
    font.setPixelSize(qMax(6, qRound(font_px)));
    const QStringList ui_fonts = theme_style::UiFontFamilies();
#if QT_VERSION >= QT_VERSION_CHECK(5, 13, 0)
    font.setFamilies(ui_fonts);
#else
    font.setFamily(ui_fonts.isEmpty() ? QString() : ui_fonts.last());
#endif
    painter.setFont(font);
    painter.setPen(color);
    const QFontMetrics metrics(font);
    const qreal width = metrics.horizontalAdvance(text);
    const qreal height = metrics.height();
    const QRectF rect(-width / 2.0, -radius - height / 2.0, width, height);
    painter.drawText(rect, Qt::AlignCenter, text);
    painter.restore();
}

}  // namespace

BaguaWheel::BaguaWheel(QWidget* parent) : QWidget(parent) {
    setMinimumSize(420, 420);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    timer_ = new QTimer(this);
    timer_->setInterval(kTimerIntervalMs);
    connect(timer_, &QTimer::timeout, this, [this]() {
        if (!auto_rotate_) {
            return;
        }
        const qreal dt = qBound(0.0, elapsed_.restart() / 1000.0, 0.1);
        angle_deg_ = std::fmod(angle_deg_ + rotation_speed_ * dt, 360.0);
        if (angle_deg_ < 0.0) {
            angle_deg_ += 360.0;
        }
        update();
    });
}

BaguaWheel::~BaguaWheel() = default;

QSize BaguaWheel::sizeHint() const {
    return QSize(560, 560);
}

bool BaguaWheel::AutoRotate() const {
    return auto_rotate_;
}

void BaguaWheel::SetAutoRotate(bool enabled) {
    if (auto_rotate_ == enabled) {
        return;
    }
    auto_rotate_ = enabled;
    RestartTimer();
    update();
}

qreal BaguaWheel::RotationSpeed() const {
    return rotation_speed_;
}

void BaguaWheel::SetRotationSpeed(qreal degrees_per_second) {
    rotation_speed_ = qBound(-kMaxRotationSpeed, degrees_per_second, kMaxRotationSpeed);
}

bool BaguaWheel::ShowSolarTerms() const {
    return show_solar_terms_;
}

void BaguaWheel::SetShowSolarTerms(bool visible) {
    if (show_solar_terms_ == visible) {
        return;
    }
    show_solar_terms_ = visible;
    update();
}

bool BaguaWheel::ShowTrigrams() const {
    return show_trigrams_;
}

void BaguaWheel::SetShowTrigrams(bool visible) {
    if (show_trigrams_ == visible) {
        return;
    }
    show_trigrams_ = visible;
    update();
}

bool BaguaWheel::UseTraditionalColors() const {
    return use_traditional_colors_;
}

void BaguaWheel::SetUseTraditionalColors(bool enabled) {
    if (use_traditional_colors_ == enabled) {
        return;
    }
    use_traditional_colors_ = enabled;
    update();
}

bool BaguaWheel::IsEarlierHeaven() const {
    return earlier_heaven_;
}

void BaguaWheel::SetEarlierHeaven(bool earlier_heaven) {
    if (earlier_heaven_ == earlier_heaven) {
        return;
    }
    earlier_heaven_ = earlier_heaven;
    update();
}

qreal BaguaWheel::RotationDegrees() const {
    return angle_deg_;
}

void BaguaWheel::RestartTimer() {
    timer_->stop();
    if (auto_rotate_ && isVisible()) {
        elapsed_.restart();
        timer_->start();
    }
}

void BaguaWheel::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    RestartTimer();
}

void BaguaWheel::hideEvent(QHideEvent* event) {
    timer_->stop();
    QWidget::hideEvent(event);
}

void BaguaWheel::changeEvent(QEvent* event) {
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange ||
        event->type() == QEvent::ApplicationPaletteChange) {
        update();
    }
    QWidget::changeEvent(event);
}

void BaguaWheel::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    DrawWheel(painter);
}

void BaguaWheel::DrawWheel(QPainter& painter) const {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const qreal radius = qMin(width(), height()) / 2.0 - kOuterMargin;
    if (radius <= 40.0) {
        return;
    }

    painter.save();
    // 关键技巧：只做一次平移到圆心，后续所有扇区元素都按 (0, -radius) 的顶部局部坐标绘制
    painter.translate(width() / 2.0, height() / 2.0);

    const qreal r_scale_outer = radius;
    const qreal r_scale_inner = radius * 0.86;
    const qreal r_solar_inner = radius * 0.70;
    const qreal r_trigram_outer = radius * 0.70;
    const qreal r_trigram_inner = radius * 0.34;
    const qreal r_yin_yang = radius * 0.24;

    // 环带底色
    painter.setPen(QPen(WithAlpha(theme.border, 200), 1.0));
    painter.setBrush(theme.HasMaterial() ? theme.glass_card : WithAlpha(theme.surface_alt, theme.dark ? 205 : 235));
    painter.drawPath(RingPath(r_scale_outer, r_scale_inner));

    painter.setBrush(WithAlpha(theme.surface_alt, theme.dark ? 90 : 110));
    painter.drawPath(RingPath(r_scale_inner, r_solar_inner));

    painter.setBrush(theme.HasMaterial() ? theme.glass_soft : WithAlpha(theme.accent.soft, theme.dark ? 125 : 145));
    painter.drawPath(RingPath(r_trigram_outer, r_trigram_inner));

    // 外圈刻度不旋转，作为角度参考
    DrawScale(painter, r_scale_outer, r_scale_inner);

    // 二十四节气环：绕圆心旋转指定角度后再画 24 份文字和分隔线
    if (show_solar_terms_) {
        painter.save();
        painter.rotate(angle_deg_ * 0.55);
        DrawSolarTerms(painter, r_scale_inner, r_solar_inner);
        DrawDividers(painter, r_solar_inner, r_scale_inner, 24, 7.5);
        painter.restore();
    }

    // 八卦环：同样用旋转画 8 组三爻和卦名
    if (show_trigrams_) {
        painter.save();
        painter.rotate(angle_deg_);
        DrawTrigrams(painter, r_trigram_outer, r_trigram_inner);
        DrawDividers(painter, r_trigram_inner, r_trigram_outer, 8, 22.5);
        painter.restore();
    }

    // 中心太极：反向旋转，外圈是圆，内部阴阳鱼按局部坐标绘制
    painter.save();
    painter.rotate(-angle_deg_ * 1.25);
    DrawYinYang(painter, r_yin_yang);
    painter.restore();

    // 主要圆环边界
    painter.setPen(QPen(WithAlpha(theme.accent.accent, 190), 1.5));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QPointF(0.0, 0.0), r_scale_outer, r_scale_outer);
    painter.setPen(QPen(WithAlpha(theme.border, 210), 1.0));
    painter.drawEllipse(QPointF(0.0, 0.0), r_scale_inner, r_scale_inner);
    painter.drawEllipse(QPointF(0.0, 0.0), r_solar_inner, r_solar_inner);
    painter.drawEllipse(QPointF(0.0, 0.0), r_trigram_inner, r_trigram_inner);

    painter.restore();
}

void BaguaWheel::DrawScale(QPainter& painter, qreal outer_radius, qreal inner_radius) const {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const qreal outer_end = outer_radius - 2.0;
    const qreal major_len = (outer_radius - inner_radius) * 0.43;
    const qreal medium_len = (outer_radius - inner_radius) * 0.30;
    const qreal minor_len = (outer_radius - inner_radius) * 0.18;
    const qreal label_radius = outer_radius - (outer_radius - inner_radius) * 0.72;

    for (int i = 0; i < 72; ++i) {
        const int degree = i * 5;
        const bool is_major = (degree % 30) == 0;
        const bool is_medium = (degree % 10) == 0;
        const qreal length = is_major ? major_len : (is_medium ? medium_len : minor_len);
        painter.save();
        painter.rotate(degree);
        painter.setPen(QPen(is_major ? theme.ink_muted : WithAlpha(theme.ink_muted, 150), is_major ? 1.4 : 1.0));
        painter.drawLine(QPointF(0.0, -outer_end), QPointF(0.0, -(outer_end - length)));
        painter.restore();
        if (is_major) {
            DrawRadialText(painter, QString::number(degree), label_radius, (outer_radius - inner_radius) * 0.36,
                           theme.ink_muted, degree);
        }
    }
}

void BaguaWheel::DrawSolarTerms(QPainter& painter, qreal outer_radius, qreal inner_radius) const {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const qreal height = outer_radius - inner_radius;
    const qreal text_radius = (outer_radius + inner_radius) / 2.0;
    const qreal font_px = height * 0.36;
    for (int i = 0; i < 24; ++i) {
        DrawRadialText(painter, QString::fromUtf8(kSolarTerms[i]), text_radius, font_px, theme.ink, i * 15.0);
    }
}

void BaguaWheel::DrawTrigrams(QPainter& painter, qreal outer_radius, qreal inner_radius) const {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const qreal height = outer_radius - inner_radius;
    const qreal line_radius_top = inner_radius + height * 0.78;
    const qreal line_radius_middle = inner_radius + height * 0.61;
    const qreal line_radius_bottom = inner_radius + height * 0.44;
    const qreal label_radius = inner_radius + height * 0.17;
    const qreal pen_width = height * 0.125;
    const qreal font_px = height * 0.27;
    constexpr qreal kLineSpanDeg = 30.0;
    constexpr qreal kLineGapDeg = 8.0;

    const qreal radii[3] = {line_radius_top, line_radius_middle, line_radius_bottom};
    const int* order = earlier_heaven_ ? kEarlierHeavenOrder : kLaterHeavenOrder;

    for (int i = 0; i < 8; ++i) {
        const Trigram& trigram = kTrigrams[order[i]];
        const bool solid[3] = {trigram.top, trigram.middle, trigram.bottom};
        const QColor element_color = TraditionalElementColor(trigram.element);
        const QColor line_color = use_traditional_colors_ ? element_color : theme.accent.accent;
        const QColor label_color = use_traditional_colors_ ? element_color : theme.ink;
        painter.save();
        painter.rotate(i * 45.0);

        painter.setPen(QPen(line_color, pen_width, Qt::SolidLine, Qt::RoundCap, Qt::MiterJoin));
        for (int line = 0; line < 3; ++line) {
            const qreal r = radii[line];
            const QRectF rect(-r, -r, 2.0 * r, 2.0 * r);
            if (solid[line]) {
                painter.drawArc(rect, qRound((90.0 - kLineSpanDeg / 2.0) * 16.0), qRound(kLineSpanDeg * 16.0));
            } else {
                const qreal half = (kLineSpanDeg - kLineGapDeg) / 2.0;
                painter.drawArc(rect, qRound((90.0 + kLineGapDeg / 2.0) * 16.0), qRound(half * 16.0));
                painter.drawArc(rect, qRound((90.0 - kLineSpanDeg / 2.0) * 16.0), qRound(half * 16.0));
            }
        }

        QFont font = painter.font();
        font.setPixelSize(qMax(8, qRound(font_px)));
        font.setFamily(QStringLiteral("KaiTi"));
        painter.setFont(font);
        painter.setPen(label_color);
        const QFontMetrics metrics(font);
        const QString name = QString::fromUtf8(trigram.name);
        const qreal width = metrics.horizontalAdvance(name);
        const qreal text_height = metrics.height();
        painter.drawText(QRectF(-width / 2.0, -label_radius - text_height / 2.0, width, text_height), Qt::AlignCenter,
                         name);
        painter.restore();
    }
}

void BaguaWheel::DrawYinYang(QPainter& painter, qreal radius) const {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const QColor dark_color = theme.ink;
    const QColor light_color = theme.dark ? theme.surface_alt : theme.card;
    const QColor border_color = WithAlpha(theme.border, 220);

    painter.save();
    painter.setPen(Qt::NoPen);
    painter.setBrush(dark_color);
    painter.drawEllipse(QPointF(0.0, 0.0), radius, radius);

    QPainterPath fish(QPointF(0.0, -radius));
    fish.arcTo(QRectF(-radius, -radius, 2.0 * radius, 2.0 * radius), 90.0, 180.0);
    fish.arcTo(QRectF(-radius / 2.0, 0.0, radius, radius), -90.0, -180.0);
    fish.arcTo(QRectF(-radius / 2.0, -radius, radius, radius), -90.0, 180.0);
    painter.setBrush(light_color);
    painter.drawPath(fish);

    const qreal eye = radius * 0.16;
    painter.setPen(QPen(dark_color, eye, Qt::SolidLine, Qt::RoundCap));
    painter.drawPoint(QPointF(0.0, -radius / 2.0));
    painter.setPen(QPen(light_color, eye, Qt::SolidLine, Qt::RoundCap));
    painter.drawPoint(QPointF(0.0, radius / 2.0));

    painter.setPen(QPen(border_color, 1.5));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QPointF(0.0, 0.0), radius, radius);
    painter.restore();
}

void BaguaWheel::DrawDividers(QPainter& painter, qreal inner_radius, qreal outer_radius, int count,
                              qreal offset_deg) const {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const qreal step = 360.0 / count;
    painter.save();
    painter.setPen(QPen(WithAlpha(theme.border, 200), 1.0));
    for (int i = 0; i < count; ++i) {
        painter.save();
        painter.rotate(offset_deg + step * i);
        painter.drawLine(QPointF(0.0, -inner_radius), QPointF(0.0, -outer_radius));
        painter.restore();
    }
    painter.restore();
}
