#include "md3_badge.h"

#include "theme/theme_style.h"

#include <QEvent>
#include <QFontMetrics>
#include <QPainter>

namespace {

// MD3 badge 尺寸：小圆点 6dp；大号标签 16dp 高、最小 16dp 宽、左右各 4dp 内边距
constexpr int kDotSize = 6;
constexpr int kLabelHeight = 16;
constexpr int kLabelMinWidth = 16;
constexpr int kLabelPadding = design_tokens::kSpaceXs;
constexpr int kLabelPixelSize = design_tokens::kFontLabelSmall;

}  // namespace

Md3Badge::Md3Badge(const QString& text, QWidget* parent) : QWidget(parent), text_(text) {
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    UpdateGeometry();
}

Md3Badge::Md3Badge(Variant variant, QWidget* parent) : QWidget(parent), variant_(variant) {
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    UpdateGeometry();
}

QFont Md3Badge::LabelFont() const {
    QFont label_font = font();
    label_font.setPixelSize(kLabelPixelSize);
    label_font.setWeight(QFont::Medium);
    return label_font;
}

QSize Md3Badge::sizeHint() const {
    if (variant_ == Variant::Dot) {
        return QSize(kDotSize, kDotSize);
    }
    const QFontMetrics metrics(LabelFont());
    const int text_width = metrics.horizontalAdvance(text_);
    return QSize(qMax(kLabelMinWidth, text_width + kLabelPadding * 2), kLabelHeight);
}

QSize Md3Badge::minimumSizeHint() const {
    return sizeHint();
}

void Md3Badge::UpdateGeometry() {
    setFixedSize(sizeHint());
    updateGeometry();
    update();
}

void Md3Badge::SetText(const QString& text) {
    if (text_ == text) {
        return;
    }
    text_ = text;
    UpdateGeometry();
    emit BadgeChanged();
}

void Md3Badge::SetVariant(Variant variant) {
    if (variant_ == variant) {
        return;
    }
    variant_ = variant;
    UpdateGeometry();
    emit BadgeChanged();
}

void Md3Badge::SetVariantIndex(int index) {
    if (index < static_cast<int>(Variant::Dot) || index > static_cast<int>(Variant::Label)) {
        return;
    }
    SetVariant(static_cast<Variant>(index));
}

void Md3Badge::SetTone(Tone tone) {
    if (tone_ == tone) {
        return;
    }
    tone_ = tone;
    update();
    emit BadgeChanged();
}

void Md3Badge::SetToneIndex(int index) {
    if (index < static_cast<int>(Tone::Error) || index > static_cast<int>(Tone::Neutral)) {
        return;
    }
    SetTone(static_cast<Tone>(index));
}

QColor Md3Badge::ContainerColor() const {
    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    switch (tone_) {
    case Tone::Warning:
        return md3.warning_container;
    case Tone::Neutral:
        return md3.secondary_container;
    case Tone::Error:
    default:
        return md3.error;
    }
}

QColor Md3Badge::ContentColor() const {
    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    switch (tone_) {
    case Tone::Warning:
        return md3.on_warning_container;
    case Tone::Neutral:
        return md3.on_secondary_container;
    case Tone::Error:
    default:
        return md3.on_error;
    }
}

void Md3Badge::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) {
        update();
    } else if (event->type() == QEvent::FontChange) {
        UpdateGeometry();
    }
}

void Md3Badge::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    if (!isEnabled()) {
        painter.setOpacity(design_tokens::kDisabledContentOpacity);
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(ContainerColor());
    if (variant_ == Variant::Dot) {
        painter.drawEllipse(QRectF(rect()));
        return;
    }
    const QRectF bounds(rect());
    const qreal radius = bounds.height() / 2.0;
    painter.drawRoundedRect(bounds, radius, radius);
    painter.setFont(LabelFont());
    painter.setPen(ContentColor());
    painter.drawText(bounds, Qt::AlignCenter, text_);
}
