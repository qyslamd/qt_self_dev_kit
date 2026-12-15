#include "theme_switch_button.h"

#include <QEvent>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>

namespace {

constexpr int kWidth = 180;
constexpr int kHeight = 32;
// 轨道与控件边缘之间的留白（留焦点圈）
constexpr qreal kInset = 3.0;
constexpr int kSegmentCount = 3;
constexpr int kAnimationMs = 220;

}  // namespace

ThemeSwitchButton::ThemeSwitchButton(QWidget* parent) : QWidget(parent) {
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setFixedSize(kWidth, kHeight);
    setAccessibleName(QStringLiteral("主题模式"));

    animation_.setDuration(kAnimationMs);
    animation_.setEasingCurve(QEasingCurve::OutCubic);
    connect(&animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        indicator_ = value.toReal();
        update();
    });
}

void ThemeSwitchButton::SetCurrentIndex(int index, bool animate) {
    if (index < kSystem || index > kDark) {
        return;
    }
    const bool changed = current_ != index;
    current_ = index;
    if (!animate) {
        animation_.stop();
        indicator_ = index;
    } else if (changed || animation_.state() == QAbstractAnimation::Stopped) {
        StartAnimation();
    }
    update();
    if (changed) {
        emit CurrentIndexChanged(current_);
    }
}

QSize ThemeSwitchButton::sizeHint() const {
    return QSize(kWidth, kHeight);
}

QString ThemeSwitchButton::LabelFor(int index) const {
    switch (index) {
    case kSystem:
        return QStringLiteral("系统");
    case kLight:
        return QStringLiteral("亮色");
    case kDark:
        return QStringLiteral("暗色");
    }
    return QString();
}

QRectF ThemeSwitchButton::TrackRect() const {
    return QRectF(rect()).adjusted(kInset, kInset, -kInset, -kInset);
}

int ThemeSwitchButton::IndexAt(const QPointF& pos) const {
    const QRectF track = TrackRect();
    if (!track.contains(pos)) {
        return -1;
    }
    const qreal slot_width = track.width() / kSegmentCount;
    const int index = int((pos.x() - track.left()) / slot_width);
    return qBound(0, index, kSegmentCount - 1);
}

void ThemeSwitchButton::StartAnimation() {
    animation_.stop();
    if (qFuzzyCompare(indicator_ + 1.0, current_ + 1.0)) {
        indicator_ = current_;
        return;
    }
    animation_.setStartValue(indicator_);
    animation_.setEndValue(qreal(current_));
    animation_.start();
}

void ThemeSwitchButton::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::EnabledChange) {
        if (!isEnabled()) {
            hovered_ = -1;
            pressed_ = false;
        }
        update();
    }
}

void ThemeSwitchButton::focusInEvent(QFocusEvent* event) {
    QWidget::focusInEvent(event);
    focus_visible_ = event->reason() != Qt::MouseFocusReason;
    update();
}

void ThemeSwitchButton::focusOutEvent(QFocusEvent* event) {
    QWidget::focusOutEvent(event);
    focus_visible_ = false;
    update();
}

void ThemeSwitchButton::mousePressEvent(QMouseEvent* event) {
    if (!isEnabled() || event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    const int index = IndexAt(event->localPos());
    if (index < 0) {
        event->ignore();
        return;
    }
    pressed_ = true;
    pressed_index_ = index;
    event->accept();
}

void ThemeSwitchButton::mouseReleaseEvent(QMouseEvent* event) {
    if (!isEnabled() || event->button() != Qt::LeftButton || !pressed_) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    const int index = IndexAt(event->localPos());
    const bool same = index == pressed_index_;
    pressed_ = false;
    pressed_index_ = -1;
    if (same && index >= 0) {
        SetCurrentIndex(index);
    }
    event->accept();
}

void ThemeSwitchButton::mouseMoveEvent(QMouseEvent* event) {
    if (!isEnabled()) {
        QWidget::mouseMoveEvent(event);
        return;
    }
    const int index = IndexAt(event->localPos());
    if (hovered_ != index) {
        hovered_ = index;
        update();
    }
    QWidget::mouseMoveEvent(event);
}

void ThemeSwitchButton::leaveEvent(QEvent* event) {
    if (hovered_ != -1) {
        hovered_ = -1;
        update();
    }
    QWidget::leaveEvent(event);
}

void ThemeSwitchButton::keyPressEvent(QKeyEvent* event) {
    int next = current_;
    switch (event->key()) {
    case Qt::Key_Left:
        next = qMax(int(kSystem), current_ - 1);
        break;
    case Qt::Key_Right:
        next = qMin(int(kDark), current_ + 1);
        break;
    case Qt::Key_Home:
        next = kSystem;
        break;
    case Qt::Key_End:
        next = kDark;
        break;
    default:
        QWidget::keyPressEvent(event);
        return;
    }
    SetCurrentIndex(next);
    event->accept();
}

void ThemeSwitchButton::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    if (!isEnabled()) {
        painter.setOpacity(0.45);
    }

    const QPalette pal = palette();
    const QRectF track = TrackRect();
    const qreal radius = 8.0;
    const qreal slot_width = track.width() / kSegmentCount;
    const QColor highlight = pal.color(QPalette::Highlight);
    const QColor border = pal.color(QPalette::Mid);
    const QColor text = pal.color(QPalette::Text);
    const QColor highlight_text = pal.color(QPalette::HighlightedText);

    // 轨道底 + 描边
    painter.setPen(QPen(border, 1.0));
    painter.setBrush(pal.color(QPalette::Button));
    painter.drawRoundedRect(track.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);

    // 分隔符：插在相邻分段之间，不贴上下边
    painter.setPen(QPen(border, 1.0));
    for (int i = 1; i < kSegmentCount; ++i) {
        const qreal x = track.left() + slot_width * i;
        painter.drawLine(QPointF(x, track.top() + 6.0), QPointF(x, track.bottom() - 6.0));
    }

    // 悬停分段给一点很轻的提示
    if (hovered_ >= 0 && hovered_ != current_) {
        QColor hover = highlight;
        hover.setAlpha(28);
        painter.setPen(Qt::NoPen);
        painter.setBrush(hover);
        painter.drawRoundedRect(QRectF(track.left() + hovered_ * slot_width + 2.0, track.top() + 2.0, slot_width - 4.0,
                                       track.height() - 4.0),
                                radius - 2.0, radius - 2.0);
    }

    // 当前分段的滑块：在分段之间滑动
    const QRectF indicator(track.left() + indicator_ * slot_width + 2.0, track.top() + 2.0, slot_width - 4.0,
                           track.height() - 4.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(highlight);
    painter.drawRoundedRect(indicator, radius - 2.0, radius - 2.0);

    // 三段文字
    QFont label_font = font();
    label_font.setPixelSize(12);
    painter.setFont(label_font);
    for (int i = 0; i < kSegmentCount; ++i) {
        const QRectF slot(track.left() + i * slot_width, track.top(), slot_width, track.height());
        painter.setPen(i == current_ ? highlight_text : text);
        painter.drawText(slot, Qt::AlignCenter, LabelFor(i));
    }

    // 键盘焦点圈
    if (focus_visible_ && hasFocus()) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(highlight, 1.5));
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.75, 0.75, -0.75, -0.75), radius + 2.0, radius + 2.0);
    }
}
