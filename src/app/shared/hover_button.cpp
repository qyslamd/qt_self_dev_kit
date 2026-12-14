#include "hover_button.h"

#include "shared/design_tokens.h"

#include <QPainter>
#include <QPalette>
#include <QPropertyAnimation>

namespace {

constexpr int kHoverDurationMs = design_tokens::kDurationSlow;

QColor MixColor(const QColor& from, const QColor& to, qreal t) {
    return QColor::fromRgbF(from.redF() + (to.redF() - from.redF()) * t,
                            from.greenF() + (to.greenF() - from.greenF()) * t,
                            from.blueF() + (to.blueF() - from.blueF()) * t);
}

QColor WithAlpha(QColor color, qreal alpha) {
    color.setAlphaF(alpha);
    return color;
}

}  // namespace

HoverButton::HoverButton(const QString& text, Variant variant, QWidget* parent)
    : QAbstractButton(parent), variant_(variant) {
    setText(text);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover, true);

    hover_animation_ = new QPropertyAnimation(this, "hoverProgress", this);
    hover_animation_->setDuration(kHoverDurationMs);
    hover_animation_->setEasingCurve(QEasingCurve::OutCubic);
}

void HoverButton::SetLeadingIcon(const QIcon& icon) {
    leading_icon_ = icon;
    update();
}

void HoverButton::SetAccentColor(const QColor& color) {
    accent_ = color;
    has_custom_accent_ = true;
    update();
}

// 默认现读调色板：主题一换，已经建好的按钮也跟着变色
QColor HoverButton::AccentColor() const {
    return has_custom_accent_ ? accent_ : palette().color(QPalette::Highlight);
}

void HoverButton::SetHoverProgress(qreal progress) {
    hover_progress_ = qBound(0.0, progress, 1.0);
    update();
}

QSize HoverButton::sizeHint() const {
    const QFontMetrics metrics(font());
    return QSize(qMax(140, metrics.horizontalAdvance(text()) + 56), 40);
}

QSize HoverButton::minimumSizeHint() const {
    return sizeHint();
}

void HoverButton::AnimateHover(bool hovered) {
    hover_animation_->stop();
    hover_animation_->setStartValue(hover_progress_);
    hover_animation_->setEndValue(hovered ? 1.0 : 0.0);
    hover_animation_->start();
}

void HoverButton::enterEvent(QEvent* event) {
    QAbstractButton::enterEvent(event);
    AnimateHover(true);
}

void HoverButton::leaveEvent(QEvent* event) {
    QAbstractButton::leaveEvent(event);
    AnimateHover(false);
}

void HoverButton::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF rect = QRectF(this->rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const QColor base = palette().color(QPalette::Base);
    const QColor border = palette().color(QPalette::Mid);
    const QColor text_color = palette().color(QPalette::Text);
    const QColor white(0xFF, 0xFF, 0xFF);
    const QColor accent = AccentColor();

    QColor fill = variant_ == Primary ? accent : base;
    QColor text_ink = variant_ == Primary ? white : text_color;
    if (hover_progress_ > 0.0) {
        fill = MixColor(fill, accent, hover_progress_);
        text_ink = MixColor(text_ink, white, hover_progress_);
    }
    if (!isEnabled()) {
        fill.setAlpha(110);
        text_ink.setAlpha(150);
    }

    painter.setPen(variant_ == Secondary && hover_progress_ < 1.0 ? QPen(border, 1.0) : Qt::NoPen);
    painter.setBrush(fill);
    painter.drawRoundedRect(rect, 10, 10);

    // 文字右滑 + 淡出/换色
    QFont text_font = font();
    text_font.setPointSizeF(10.5);
    text_font.setWeight(QFont::DemiBold);
    painter.setFont(text_font);
    painter.setPen(text_ink);

    const int slide = qRound(hover_progress_ * 12.0);
    int left = 18 + slide;
    if (variant_ == Secondary && !leading_icon_.isNull() && hover_progress_ < 0.5) {
        const QPixmap icon = leading_icon_.pixmap(QSize(16, 16));
        painter.setOpacity(1.0 - hover_progress_ * 2.0);
        painter.drawPixmap(QPoint(left, (height() - icon.height()) / 2), icon);
        painter.setOpacity(1.0);
        left += icon.width() + 8;
    }
    painter.drawText(QRect(left, 0, width() - left - 34, height()), Qt::AlignVCenter | Qt::AlignLeft, text());

    // 箭头随 hover 出现
    if (hover_progress_ > 0.05 && isEnabled()) {
        QColor arrow = white;
        arrow.setAlphaF(hover_progress_);
        painter.setPen(QPen(arrow, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const int x = width() - 24;
        const int y = height() / 2;
        const int shift = qRound((1.0 - hover_progress_) * 6.0);
        painter.drawLine(QPoint(x - 6 + shift, y - 5), QPoint(x + shift, y));
        painter.drawLine(QPoint(x + shift, y), QPoint(x - 6 + shift, y + 5));
    }

    if (hasFocus()) {
        QColor ring = accent;
        ring.setAlpha(150);
        painter.setPen(QPen(ring, 1.5, Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(rect.adjusted(2, 2, -2, -2), 8, 8);
    }

    if (!isEnabled()) {
        painter.setPen(Qt::NoPen);
    }
}
