#include "widgets/md3_checkbox.h"

#include "theme/svg_icon.h"
#include "theme/theme_style.h"

#include <QEvent>
#include <QFocusEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QVariantAnimation>

namespace {

constexpr int kControlHeight = design_tokens::kControlHeight;
constexpr int kIndicatorSize = 18;
constexpr qreal kIndicatorRadius = 2.0;
constexpr int kIndicatorMargin = 11;  // 让 40px 状态层完整落在控件内
constexpr int kLabelSpacing = design_tokens::kSpaceSm;
constexpr int kTextMarginRight = design_tokens::kSpaceXs;
constexpr int kStateRadius = design_tokens::kControlHeight / 2;

QColor WithAlpha(QColor color, qreal alpha) {
    color.setAlphaF(alpha);
    return color;
}

}  // namespace

Md3CheckBox::Md3CheckBox(QWidget* parent) : QCheckBox(parent) {
    setAttribute(Qt::WA_Hover, true);
    setFocusPolicy(Qt::StrongFocus);
    setFixedHeight(kControlHeight);

    state_animation_ = new QVariantAnimation(this);
    state_animation_->setDuration(design_tokens::kDurationFast);
    state_animation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(state_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        state_opacity_ = value.toReal();
        update();
    });
    connect(this, &QAbstractButton::pressed, this, [this]() {
        UpdateStateLayer();
        update();
    });
    connect(this, &QAbstractButton::released, this, [this]() {
        UpdateStateLayer();
        update();
    });
    connect(this, &QCheckBox::stateChanged, this, [this](int) { update(); });
}

Md3CheckBox::Md3CheckBox(const QString& text, QWidget* parent) : Md3CheckBox(parent) {
    setText(text);
}

Md3CheckBox::~Md3CheckBox() = default;

QSize Md3CheckBox::sizeHint() const {
    const QFontMetrics metrics(font());
    const int text_width = text().isEmpty() ? 0 : metrics.horizontalAdvance(text()) + kLabelSpacing;
    const int width = kIndicatorMargin + kIndicatorSize + text_width + kTextMarginRight;
    return QSize(qMax(40, width), kControlHeight);
}

QSize Md3CheckBox::minimumSizeHint() const {
    return QSize(40, kControlHeight);
}

bool Md3CheckBox::FocusVisible() const {
    return hasFocus() && isEnabled() && last_focus_reason_ != Qt::MouseFocusReason;
}

void Md3CheckBox::UpdateStateLayer() {
    qreal target = 0.0;
    if (isEnabled()) {
        if (isDown()) {
            target = design_tokens::kStateLayerPressed;
        } else if (FocusVisible()) {
            target = design_tokens::kStateLayerFocus;
        } else if (hovered_) {
            target = design_tokens::kStateLayerHover;
        }
    }
    if (qFuzzyCompare(target + 1.0, state_target_ + 1.0)) {
        return;
    }
    state_target_ = target;
    state_animation_->stop();
    state_animation_->setStartValue(state_opacity_);
    state_animation_->setEndValue(target);
    state_animation_->start();
}

void Md3CheckBox::enterEvent(QEvent* event) {
    QCheckBox::enterEvent(event);
    if (!hovered_) {
        hovered_ = true;
        UpdateStateLayer();
        update();
    }
}

void Md3CheckBox::leaveEvent(QEvent* event) {
    QCheckBox::leaveEvent(event);
    if (hovered_) {
        hovered_ = false;
        UpdateStateLayer();
        update();
    }
}

void Md3CheckBox::focusInEvent(QFocusEvent* event) {
    last_focus_reason_ = event->reason();
    QCheckBox::focusInEvent(event);
    UpdateStateLayer();
    update();
}

void Md3CheckBox::focusOutEvent(QFocusEvent* event) {
    QCheckBox::focusOutEvent(event);
    UpdateStateLayer();
    update();
}

void Md3CheckBox::changeEvent(QEvent* event) {
    QCheckBox::changeEvent(event);
    switch (event->type()) {
    case QEvent::EnabledChange:
        if (!isEnabled()) {
            hovered_ = false;
        }
        UpdateStateLayer();
        update();
        break;
    case QEvent::PaletteChange:
    case QEvent::StyleChange:
    case QEvent::FontChange:
        update();
        break;
    default:
        break;
    }
}

void Md3CheckBox::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    const bool enabled = isEnabled();
    const bool rtl = layoutDirection() == Qt::RightToLeft;
    const qreal indicator_x = rtl ? width() - kIndicatorMargin - kIndicatorSize : kIndicatorMargin;
    const QRectF indicator(indicator_x, (height() - kIndicatorSize) / 2.0, kIndicatorSize, kIndicatorSize);
    const QPointF center = indicator.center();

    if (enabled && state_opacity_ > 0.001) {
        QColor layer = md3.primary;
        layer.setAlphaF(state_opacity_);
        painter.setPen(Qt::NoPen);
        painter.setBrush(layer);
        painter.drawEllipse(center, kStateRadius, kStateRadius);
    }

    const Qt::CheckState state = checkState();
    const bool checked = state != Qt::Unchecked;
    const bool partial = state == Qt::PartiallyChecked;
    QColor border = md3.on_surface_variant;
    QColor fill = Qt::transparent;
    QColor mark = md3.on_primary;
    if (!enabled) {
        border = WithAlpha(md3.on_surface, design_tokens::kDisabledContentOpacity);
        fill = checked ? WithAlpha(md3.on_surface, design_tokens::kDisabledContentOpacity) : Qt::transparent;
        mark = md3.surface;
    } else if (checked) {
        border = md3.primary;
        fill = md3.primary;
    }

    const QRectF box = indicator.adjusted(1.0, 1.0, -1.0, -1.0);
    painter.setPen(QPen(border, 2.0));
    painter.setBrush(fill);
    painter.drawRoundedRect(box, kIndicatorRadius, kIndicatorRadius);

    if (checked) {
        if (partial) {
            painter.setPen(QPen(mark, 2.0, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(QPointF(center.x() - 4.5, center.y()), QPointF(center.x() + 4.5, center.y()));
        } else {
            const QPixmap check = RenderSvgIcon(QStringLiteral(":/resources/icons/svg/check.svg"), QSize(12, 12),
                                                devicePixelRatioF(), mark);
            if (!check.isNull()) {
                const qreal dpr = check.devicePixelRatio();
                const QSizeF logical(check.width() / dpr, check.height() / dpr);
                painter.drawPixmap(QPointF(center.x() - logical.width() / 2.0, center.y() - logical.height() / 2.0),
                                   check);
            }
        }
    }

    const QFont text_font = font();
    painter.setFont(text_font);
    const QFontMetrics metrics(text_font);
    const int text_left = rtl ? kTextMarginRight : kIndicatorMargin + kIndicatorSize + kLabelSpacing;
    const int text_width = rtl ? width() - text_left - (kIndicatorMargin + kIndicatorSize + kLabelSpacing)
                               : width() - text_left - kTextMarginRight;
    const QRect text_rect(text_left, 0, qMax(0, text_width), height());
    QColor text_color = enabled ? md3.on_surface : WithAlpha(md3.on_surface, design_tokens::kDisabledContentOpacity);
    painter.setPen(text_color);
    const QString elided = metrics.elidedText(text(), Qt::ElideRight, text_rect.width());
    painter.drawText(text_rect, (rtl ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, elided);
}
