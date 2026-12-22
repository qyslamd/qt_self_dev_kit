#include "shared/gauge_base.h"

#include "shared/design_tokens.h"
#include "shared/theme_paint.h"

#include <QEvent>
#include <QPainter>
#include <QVariantAnimation>

GaugeBase::GaugeBase(QWidget* parent) : QWidget(parent) {
    value_animation_ = new QVariantAnimation(this);
    value_animation_->setDuration(animation_duration_);
    value_animation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(value_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        display_value_ = value.toDouble();
        update();
    });
}

GaugeBase::~GaugeBase() {}

void GaugeBase::SetValue(double value) {
    const double clamped = qBound(min_value_, value, max_value_);
    if (qAbs(target_value_ - clamped) < 1e-9) {
        return;
    }
    target_value_ = clamped;
    if (animation_enabled_) {
        StartValueAnimation();
    } else {
        display_value_ = target_value_;
        update();
    }
    Q_EMIT ValueChanged(target_value_);
}

double GaugeBase::Value() const {
    return target_value_;
}

void GaugeBase::ResetValue() {
    SetValue(min_value_);
}

void GaugeBase::SetRange(double min_value, double max_value) {
    if (min_value > max_value) {
        qSwap(min_value, max_value);
    }
    min_value_ = min_value;
    max_value_ = max_value;
    target_value_ = qBound(min_value_, target_value_, max_value_);
    display_value_ = qBound(min_value_, display_value_, max_value_);
    update();
}

double GaugeBase::Minimum() const {
    return min_value_;
}

double GaugeBase::Maximum() const {
    return max_value_;
}

void GaugeBase::SetPrecision(int precision) {
    if (precision == precision_) {
        return;
    }
    precision_ = precision;
    update();
}

int GaugeBase::Precision() const {
    return precision_;
}

void GaugeBase::SetSuffix(const QString& suffix) {
    if (suffix == suffix_) {
        return;
    }
    suffix_ = suffix;
    update();
}

QString GaugeBase::Suffix() const {
    return suffix_;
}

void GaugeBase::SetPreset(Preset preset) {
    preset_ = preset;
    ApplyPresetChrome(preset);
    ApplyPresetColors(preset);
    update();
}

GaugeBase::Preset GaugeBase::GetPreset() const {
    return preset_;
}

void GaugeBase::ApplyPresetChrome(Preset preset) {
    // 只处理背景 / 边框 / 圆角；表盘配色交给派生类
    switch (preset) {
    case Preset::Default:
        background_color_ = Qt::transparent;
        border_color_ = Qt::transparent;
        border_width_ = 0.0;
        corner_radius_ = design_tokens::kRadiusSm;
        break;
    case Preset::SoftLight:
        background_color_ = QColor(0xFF, 0xFF, 0xFF);
        border_color_ = QColor(0xE5, 0xE7, 0xEB);
        border_width_ = 1.0;
        corner_radius_ = 14.0;
        break;
    case Preset::DarkSlate:
        background_color_ = QColor(0x1F, 0x29, 0x37);
        border_color_ = QColor(0x37, 0x41, 0x51);
        border_width_ = 1.0;
        corner_radius_ = 14.0;
        break;
    case Preset::NeonNight:
        background_color_ = QColor(0x0E, 0x11, 0x16);
        border_color_ = QColor(0x2A, 0x33, 0x40);
        border_width_ = 1.0;
        corner_radius_ = 14.0;
        break;
    case Preset::FlameOrange:
        background_color_ = QColor(0x1A, 0x13, 0x10);
        border_color_ = QColor(0x3A, 0x2A, 0x22);
        border_width_ = 1.0;
        corner_radius_ = 14.0;
        break;
    case Preset::ElectricBlue:
        background_color_ = QColor(0x0A, 0x16, 0x28);
        border_color_ = QColor(0x1E, 0x3A, 0x5F);
        border_width_ = 1.5;
        corner_radius_ = 14.0;
        break;
    case Preset::CyberPink:
        background_color_ = QColor(0x14, 0x10, 0x1F);
        border_color_ = QColor(0x2E, 0x24, 0x45);
        border_width_ = 1.0;
        corner_radius_ = 14.0;
        break;
    case Preset::WarningYellow:
        background_color_ = QColor(0x11, 0x11, 0x11);
        border_color_ = QColor(0xFF, 0xD4, 0x00);
        border_width_ = 2.0;
        corner_radius_ = design_tokens::kRadiusSm;
        break;
    case Preset::VenomGreen:
        background_color_ = QColor(0x0B, 0x14, 0x10);
        border_color_ = QColor(0x1F, 0x3A, 0x2E);
        border_width_ = 1.0;
        corner_radius_ = 14.0;
        break;
    }
}

void GaugeBase::SetBackgroundColor(const QColor& color) {
    background_color_ = color;
    update();
}

QColor GaugeBase::BackgroundColor() const {
    return background_color_;
}

void GaugeBase::SetBorderColor(const QColor& color) {
    border_color_ = color;
    update();
}

QColor GaugeBase::BorderColor() const {
    return border_color_;
}

void GaugeBase::SetBorderWidth(qreal width) {
    border_width_ = qMax(0.0, width);
    update();
}

qreal GaugeBase::BorderWidth() const {
    return border_width_;
}

void GaugeBase::SetCornerRadius(qreal radius) {
    corner_radius_ = radius;
    update();
}

qreal GaugeBase::CornerRadius() const {
    return corner_radius_;
}

void GaugeBase::SetAnimationEnabled(bool enabled) {
    animation_enabled_ = enabled;
    if (!enabled && value_animation_->state() != QAbstractAnimation::Stopped) {
        value_animation_->stop();
        display_value_ = target_value_;
        update();
    }
}

bool GaugeBase::IsAnimationEnabled() const {
    return animation_enabled_;
}

void GaugeBase::SetAnimationDuration(int ms) {
    animation_duration_ = qMax(0, ms);
    value_animation_->setDuration(animation_duration_);
}

int GaugeBase::AnimationDuration() const {
    return animation_duration_;
}

void GaugeBase::StartValueAnimation() {
    value_animation_->stop();
    value_animation_->setStartValue(display_value_);
    value_animation_->setEndValue(target_value_);
    value_animation_->start();
}

qreal GaugeBase::ResolvedCornerRadius() const {
    const qreal short_side = qMin(width(), height());
    if (corner_radius_ < 0.0) {
        return short_side / 2.0;
    }
    return qBound(0.0, corner_radius_, short_side / 2.0);
}

double GaugeBase::DisplayValue() const {
    return display_value_;
}

double GaugeBase::NormalizedValue() const {
    if (max_value_ <= min_value_) {
        return 0.0;
    }
    return qBound(0.0, (display_value_ - min_value_) / (max_value_ - min_value_), 1.0);
}

int GaugeBase::DesignExtent() const {
    return 200;
}

QSize GaugeBase::sizeHint() const {
    const int side = DesignExtent() + qRound(border_width_ * 2) + 4;
    return QSize(side, side);
}

QSize GaugeBase::minimumSizeHint() const {
    return QSize(DesignExtent() * 2 / 3, DesignExtent() * 2 / 3);
}

void GaugeBase::changeEvent(QEvent* event) {
    if (theme_paint::IsPaletteEvent(event)) {
        update();
    }
    QWidget::changeEvent(event);
}

void GaugeBase::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    // 控件背景 + 边框
    {
        const qreal radius = ResolvedCornerRadius();
        const bool has_border = (border_width_ > 0.0 && border_color_.alpha() > 0);
        const qreal inset = has_border ? border_width_ / 2.0 : 0.0;
        const QRectF bg_rect = QRectF(rect()).adjusted(inset, inset, -inset, -inset);
        const qreal bg_radius = qMax(0.0, radius - inset);

        if (background_color_.alpha() > 0) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(background_color_);
            painter.drawRoundedRect(bg_rect, bg_radius, bg_radius);
        }
        if (has_border) {
            painter.setPen(QPen(border_color_, border_width_, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(bg_rect, bg_radius, bg_radius);
        }
    }

    // 表盘：避开边框，等比缩放居中；原点是控件中心
    const int chrome = qRound(border_width_ * 2);
    const int side = qMin(width() - chrome, height() - chrome);
    if (side <= 0) {
        return;
    }

    const qreal scale = side / static_cast<qreal>(DesignExtent());
    painter.translate(width() / 2.0, height() / 2.0);
    painter.scale(scale, scale);

    DrawGauge(&painter);
}
