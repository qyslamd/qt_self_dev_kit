#include "md3_segmented_button.h"

#include "theme/theme_style.h"

#include <QEvent>
#include <QFocusEvent>
#include <QFontMetrics>
#include <QHash>
#include <QIcon>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QPixmap>

namespace {

constexpr int kMinSegmentWidth = 60;
constexpr int kHeight = 32;
constexpr int kLabelPixelSize = 12;
constexpr int kLabelPadding = 20;
constexpr int kIconSize = 16;
constexpr int kIconTextGap = 6;
constexpr int kIconOnlySegmentWidth = 30;
// 轨道与控件边缘之间的留白（留焦点圈）
constexpr qreal kInset = 3.0;
constexpr int kAnimationMs = 220;

// 线稿图标按前景色重染，选中与未选中保持与文字一致的对比度
QPixmap TintedIconPixmap(const QString& path, const QColor& color, int size) {
    if (path.isEmpty()) {
        return QPixmap();
    }
    const QString key =
        path + QLatin1Char('|') + color.name(QColor::HexArgb) + QLatin1Char('|') + QString::number(size);
    static QHash<QString, QPixmap> cache;
    const auto hit = cache.constFind(key);
    if (hit != cache.constEnd()) {
        return hit.value();
    }
    const QPixmap source = QIcon(path).pixmap(QSize(size, size));
    if (source.isNull()) {
        return QPixmap();
    }
    QPixmap result(source.size());
    result.fill(Qt::transparent);
    QPainter painter(&result);
    painter.drawPixmap(0, 0, source);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(result.rect(), color);
    cache.insert(key, result);
    return result;
}

}  // namespace

Md3SegmentedButton::Md3SegmentedButton(const QStringList& labels, QWidget* parent)
    : Md3SegmentedButton(labels, QStringList(), parent) {}

Md3SegmentedButton::Md3SegmentedButton(const QStringList& labels, const QStringList& icons, QWidget* parent)
    : QWidget(parent), labels_(labels), icons_(icons) {
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);

    QFont label_font = font();
    label_font.setPixelSize(kLabelPixelSize);
    const QFontMetrics metrics(label_font);
    int total_width = int(kInset * 2);
    for (int i = 0; i < labels_.size(); ++i) {
        const QString& label = labels_.at(i);
        const bool has_icon = i < icons_.size() && !icons_.at(i).isEmpty();
        const bool has_label = !label.isEmpty();
        int width = 0;
        if (!has_label && has_icon) {
            width = kIconOnlySegmentWidth;
        } else {
            int content_width = 0;
            if (has_icon) {
                content_width += kIconSize;
                if (has_label) {
                    content_width += kIconTextGap;
                }
            }
            if (has_label) {
                content_width += metrics.horizontalAdvance(label);
            }
            width = qMax(kMinSegmentWidth, content_width + kLabelPadding);
        }
        segment_widths_.append(width);
        total_width += width;
    }
    setFixedSize(total_width, kHeight);

    animation_.setDuration(kAnimationMs);
    animation_.setEasingCurve(QEasingCurve::OutCubic);
    connect(&animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        indicator_ = value.toReal();
        update();
    });
}

void Md3SegmentedButton::SetCurrentIndex(int index, bool animate) {
    if (index < 0 || index >= Count()) {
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

QSize Md3SegmentedButton::sizeHint() const {
    int total_width = int(kInset * 2);
    for (const int width : segment_widths_) {
        total_width += width;
    }
    return QSize(total_width, kHeight);
}

QRectF Md3SegmentedButton::TrackRect() const {
    return QRectF(rect()).adjusted(kInset, kInset, -kInset, -kInset);
}

QRectF Md3SegmentedButton::SegmentRect(int index) const {
    const QRectF track = TrackRect();
    qreal x = track.left();
    for (int i = 0; i < index && i < segment_widths_.size(); ++i) {
        x += segment_widths_.at(i);
    }
    const int width = (index >= 0 && index < segment_widths_.size()) ? segment_widths_.at(index) : 0;
    return QRectF(x, track.top(), width, track.height());
}

QRectF Md3SegmentedButton::SegmentInnerRect(int index) const {
    return SegmentRect(index).adjusted(2.0, 2.0, -2.0, -2.0);
}

QRectF Md3SegmentedButton::IndicatorRect(qreal position) const {
    const int count = Count();
    if (count <= 0) {
        return QRectF();
    }
    const int index = qBound(0, int(position), count - 1);
    const QRectF from = SegmentInnerRect(index);
    if (index >= count - 1) {
        return from;
    }
    const qreal fraction = qBound(qreal(0.0), position - index, qreal(1.0));
    if (qFuzzyIsNull(fraction)) {
        return from;
    }
    const QRectF to = SegmentInnerRect(index + 1);
    return QRectF(from.left() + (to.left() - from.left()) * fraction, from.top(),
                  from.width() + (to.width() - from.width()) * fraction, from.height());
}

int Md3SegmentedButton::IndexAt(const QPointF& pos) const {
    const QRectF track = TrackRect();
    const int count = Count();
    if (!track.contains(pos) || count <= 0) {
        return -1;
    }
    qreal x = track.left();
    for (int i = 0; i < count; ++i) {
        x += segment_widths_.at(i);
        if (pos.x() < x) {
            return i;
        }
    }
    return count - 1;
}

void Md3SegmentedButton::StartAnimation() {
    animation_.stop();
    if (qFuzzyCompare(indicator_ + 1.0, current_ + 1.0)) {
        indicator_ = current_;
        return;
    }
    animation_.setStartValue(indicator_);
    animation_.setEndValue(qreal(current_));
    animation_.start();
}

void Md3SegmentedButton::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::EnabledChange) {
        if (!isEnabled()) {
            hovered_ = -1;
            pressed_ = false;
        }
        update();
    } else if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) {
        update();
    }
}

void Md3SegmentedButton::focusInEvent(QFocusEvent* event) {
    QWidget::focusInEvent(event);
    focus_visible_ = event->reason() != Qt::MouseFocusReason;
    update();
}

void Md3SegmentedButton::focusOutEvent(QFocusEvent* event) {
    QWidget::focusOutEvent(event);
    focus_visible_ = false;
    update();
}

void Md3SegmentedButton::mousePressEvent(QMouseEvent* event) {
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

void Md3SegmentedButton::mouseReleaseEvent(QMouseEvent* event) {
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

void Md3SegmentedButton::mouseMoveEvent(QMouseEvent* event) {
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

void Md3SegmentedButton::leaveEvent(QEvent* event) {
    if (hovered_ != -1) {
        hovered_ = -1;
        update();
    }
    QWidget::leaveEvent(event);
}

void Md3SegmentedButton::keyPressEvent(QKeyEvent* event) {
    int next = current_;
    switch (event->key()) {
    case Qt::Key_Left:
        next = qMax(0, current_ - 1);
        break;
    case Qt::Key_Right:
        next = qMin(Count() - 1, current_ + 1);
        break;
    case Qt::Key_Home:
        next = 0;
        break;
    case Qt::Key_End:
        next = Count() - 1;
        break;
    default:
        QWidget::keyPressEvent(event);
        return;
    }
    SetCurrentIndex(next);
    event->accept();
}

void Md3SegmentedButton::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    const int count = Count();
    if (count <= 0) {
        return;
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    if (!isEnabled()) {
        painter.setOpacity(0.38);
    }

    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    const QRectF track = TrackRect();
    const qreal radius = track.height() / 2.0;
    const qreal inner_radius = qMax(0.0, radius - 1.0 - 2.0);
    const QColor border = md3.outline;
    const QColor text = md3.on_surface_variant;
    const QColor selected_text = md3.on_secondary_container;

    // MD3 分段按钮：透明容器 + 1px outline，选中段用 secondary-container 填充
    painter.setPen(QPen(border, 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(track.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);

    // 分隔符：插在相邻分段之间
    painter.setPen(QPen(border, 1.0));
    qreal separator_x = track.left();
    for (int i = 0; i < count - 1; ++i) {
        separator_x += segment_widths_.at(i);
        painter.drawLine(QPointF(separator_x, track.top() + 7.0), QPointF(separator_x, track.bottom() - 7.0));
    }

    // 悬停分段：on-surface 8% 状态层
    if (hovered_ >= 0 && hovered_ != current_) {
        QColor hover = md3.on_surface;
        hover.setAlphaF(0.08);
        painter.setPen(Qt::NoPen);
        painter.setBrush(hover);
        painter.drawRoundedRect(SegmentInnerRect(hovered_), inner_radius, inner_radius);
    }

    // 当前分段的滑块：在分段之间滑动
    painter.setPen(Qt::NoPen);
    painter.setBrush(md3.secondary_container);
    painter.drawRoundedRect(IndicatorRect(indicator_), inner_radius, inner_radius);

    // 分段内容：可选图标 + 文字；只有图标时居中，有文字时图标与文字作为一组居中
    QFont label_font = font();
    label_font.setPixelSize(kLabelPixelSize);
    painter.setFont(label_font);
    const QFontMetrics metrics(label_font);
    for (int i = 0; i < count; ++i) {
        const QString label = labels_.at(i);
        const QString icon_path = i < icons_.size() ? icons_.at(i) : QString();
        const bool has_icon = !icon_path.isEmpty();
        const bool has_label = !label.isEmpty();
        const QColor foreground = i == current_ ? selected_text : text;
        const QRectF segment = SegmentRect(i);
        if (!has_icon) {
            painter.setPen(foreground);
            painter.drawText(segment, Qt::AlignCenter, label);
            continue;
        }
        const int text_width = has_label ? metrics.horizontalAdvance(label) : 0;
        const int gap = has_label ? kIconTextGap : 0;
        const int content_width = kIconSize + gap + text_width;
        const qreal left = segment.center().x() - content_width / 2.0;
        const QRectF icon_rect(left, segment.center().y() - kIconSize / 2.0, kIconSize, kIconSize);
        const QPixmap pixmap = TintedIconPixmap(icon_path, foreground, kIconSize);
        if (!pixmap.isNull()) {
            painter.drawPixmap(icon_rect.topLeft(), pixmap);
        }
        if (has_label) {
            painter.setPen(foreground);
            const QRectF text_rect(icon_rect.right() + gap, segment.top(), text_width + 1.0, segment.height());
            painter.drawText(text_rect, Qt::AlignLeft | Qt::AlignVCenter, label);
        }
    }

    // 键盘焦点圈
    if (focus_visible_ && hasFocus()) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(md3.primary, 1.5));
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.75, 0.75, -0.75, -0.75), radius + 2.0, radius + 2.0);
    }
}
