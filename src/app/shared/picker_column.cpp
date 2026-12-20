#include "shared/picker_column.h"

#include "shared/design_tokens.h"
#include "shared/theme_style.h"

#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

PickerColumn::PickerColumn(QWidget* parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setAttribute(Qt::WA_Hover, true);
}

void PickerColumn::SetItems(const QStringList& items) {
    const QString previous = CurrentText();
    items_ = items;
    NormalizeIndex();
    if (!items_.isEmpty()) {
        const int preserved = items_.indexOf(previous);
        if (preserved >= 0) {
            current_index_ = preserved;
        }
    }
    updateGeometry();
    update();
    if (CurrentText() != previous) {
        emit CurrentTextChanged(CurrentText());
    }
}

QStringList PickerColumn::Items() const {
    return items_;
}

QString PickerColumn::CurrentText() const {
    if (items_.isEmpty() || current_index_ < 0 || current_index_ >= items_.size()) {
        return QString();
    }
    return items_.at(current_index_);
}

void PickerColumn::SetCurrentText(const QString& text) {
    const int index = items_.indexOf(text);
    if (index >= 0) {
        SetCurrentIndex(index);
    }
}

int PickerColumn::CurrentIndex() const {
    return current_index_;
}

void PickerColumn::SetCurrentIndex(int index) {
    if (items_.isEmpty()) {
        current_index_ = 0;
        return;
    }
    const QString previous = CurrentText();
    current_index_ = ((index % items_.size()) + items_.size()) % items_.size();
    update();
    if (CurrentText() != previous) {
        emit CurrentTextChanged(CurrentText());
    }
}

int PickerColumn::ItemCount() const {
    return static_cast<int>(items_.size());
}

int PickerColumn::VisibleCount() const {
    return visible_count_;
}

void PickerColumn::SetVisibleCount(int count) {
    const int bounded = qMax(1, count);
    if (visible_count_ == bounded) {
        return;
    }
    visible_count_ = bounded;
    updateGeometry();
    update();
}

void PickerColumn::SetItemHeight(int height) {
    const int bounded = qMax(18, height);
    if (item_height_ == bounded) {
        return;
    }
    item_height_ = bounded;
    updateGeometry();
    update();
}

int PickerColumn::ItemHeight() const {
    return item_height_;
}

void PickerColumn::Step(int delta) {
    SetCurrentIndex(current_index_ + delta);
}

QSize PickerColumn::sizeHint() const {
    return QSize(84, visible_count_ * item_height_);
}

QSize PickerColumn::minimumSizeHint() const {
    return sizeHint();
}

void PickerColumn::NormalizeIndex() {
    if (items_.isEmpty()) {
        current_index_ = 0;
        return;
    }
    current_index_ = qBound(0, current_index_, static_cast<int>(items_.size()) - 1);
}

int PickerColumn::WrappedIndex(int offset) const {
    const int count = static_cast<int>(items_.size());
    if (count <= 0) {
        return -1;
    }
    return ((current_index_ + offset) % count + count) % count;
}

void PickerColumn::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    if (items_.isEmpty()) {
        return;
    }
    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    const int center = visible_count_ / 2;
    const qreal radius = design_tokens::kRadiusMd;

    QFont base_font = font();
    base_font.setPixelSize(design_tokens::kFontBody);
    QFont selected_font = base_font;
    selected_font.setWeight(QFont::DemiBold);

    for (int row = 0; row < visible_count_; ++row) {
        const int offset = row - center;
        const int item_index = WrappedIndex(offset);
        const QRectF row_rect(0, row * item_height_, width(), item_height_);
        const QString text = items_.at(item_index);
        if (offset == 0) {
            QColor highlight = palette.accent.soft;
            if (!highlight.isValid()) {
                highlight = palette.accent.accent;
                highlight.setAlpha(60);
            }
            painter.setPen(Qt::NoPen);
            painter.setBrush(highlight);
            painter.drawRoundedRect(row_rect.adjusted(4, 2, -4, -2), radius, radius);
            painter.setPen(palette.ink);
            painter.setFont(selected_font);
        } else {
            QColor muted = palette.ink_muted;
            const int distance = qAbs(offset);
            muted.setAlpha(qMax(70, 255 - distance * 48));
            painter.setPen(muted);
            painter.setFont(base_font);
        }
        painter.drawText(row_rect, Qt::AlignCenter, text);
    }
    if (hasFocus()) {
        QColor ring = palette.accent.accent;
        ring.setAlpha(150);
        painter.setPen(QPen(ring, 1.5));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), design_tokens::kRadiusSm,
                                design_tokens::kRadiusSm);
    }
}

void PickerColumn::wheelEvent(QWheelEvent* event) {
    const int delta = event->angleDelta().y();
    if (delta == 0) {
        event->ignore();
        return;
    }
    Step(delta < 0 ? 1 : -1);
    event->accept();
}

void PickerColumn::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Up) {
        Step(-1);
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Down) {
        Step(1);
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void PickerColumn::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && item_height_ > 0) {
        const int center = visible_count_ / 2;
        const int row = qBound(0, static_cast<int>(event->pos().y()) / item_height_, visible_count_ - 1);
        const int delta = row - center;
        if (delta != 0) {
            Step(delta);
        }
        setFocus(Qt::MouseFocusReason);
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void PickerColumn::changeEvent(QEvent* event) {
    const QEvent::Type type = event->type();
    if (type == QEvent::PaletteChange || type == QEvent::ApplicationPaletteChange || type == QEvent::StyleChange) {
        update();
    }
    QWidget::changeEvent(event);
}
