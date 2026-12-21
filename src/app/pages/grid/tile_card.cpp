#include "pages/grid/tile_card.h"

#include "shared/design_tokens.h"
#include "shared/theme_style.h"

#include <QEvent>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

namespace {

QColor WithAlpha(const QColor& color, int alpha) {
    QColor result = color;
    result.setAlpha(alpha);
    return result;
}

QPixmap TintedIcon(const QIcon& icon, const QColor& color, int size) {
    const QPixmap source = icon.pixmap(size, size);
    if (source.isNull()) {
        return source;
    }
    QPixmap result(source.size());
    result.fill(Qt::transparent);
    QPainter painter(&result);
    painter.drawPixmap(0, 0, source);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(result.rect(), color);
    return result;
}

void DrawElidedText(QPainter& painter, const QRectF& rect, const QString& text, const QFont& font, const QColor& color,
                    Qt::Alignment alignment = Qt::AlignLeft | Qt::AlignVCenter) {
    painter.setFont(font);
    painter.setPen(color);
    const QFontMetrics metrics(font);
    const QString elided = metrics.elidedText(text, Qt::ElideRight, qMax(1, qRound(rect.width())));
    painter.drawText(rect, alignment, elided);
}

}  // namespace

TileCard::TileCard(const QString& tile_id, const QString& title, const QString& subtitle, const QIcon& icon,
                   int columns, int rows, TileTone tone, QWidget* parent)
    : QWidget(parent),
      tile_id_(tile_id),
      title_(title),
      subtitle_(subtitle),
      icon_(icon),
      columns_(qMax(1, columns)),
      rows_(qMax(1, rows)),
      tone_(tone) {
    setAttribute(Qt::WA_Hover, true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::TabFocus);
    setAccessibleName(title_);
    setToolTip(subtitle_.isEmpty() ? title_ : title_ + QLatin1Char('\n') + subtitle_);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

const QString& TileCard::TileId() const {
    return tile_id_;
}

const QString& TileCard::Title() const {
    return title_;
}

int TileCard::GridColumns() const {
    return columns_;
}

int TileCard::GridRows() const {
    return rows_;
}

void TileCard::SetDragging(bool dragging) {
    if (dragging_ == dragging) {
        return;
    }
    dragging_ = dragging;
    update();
}

QSize TileCard::sizeHint() const {
    return QSize(columns_ * 100 + (columns_ - 1) * 12, rows_ * 100 + (rows_ - 1) * 12);
}

void TileCard::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    if (dragging_) {
        painter.setOpacity(0.35);
    }

    QColor background;
    QColor border;
    QColor foreground;
    QColor muted;
    switch (tone_) {
    case TileTone::Accent:
        background = theme.accent.accent;
        border = theme.accent.hover;
        foreground = theme.accent.text;
        muted = WithAlpha(foreground, 200);
        break;
    case TileTone::Soft:
        background = theme.HasMaterial() ? theme.glass_soft : theme.accent.soft;
        border = WithAlpha(theme.accent.accent, 135);
        foreground = theme.ink;
        muted = theme.ink_muted;
        break;
    case TileTone::Surface:
        background = theme.HasMaterial() ? theme.glass_card : theme.surface_alt;
        border = theme.border;
        foreground = theme.ink;
        muted = theme.ink_muted;
        break;
    }

    const bool hot = underMouse() || hasFocus();
    if (hot) {
        border = theme.accent.accent;
    }
    const QRectF box = QRectF(rect()).adjusted(0.75, 0.75, -0.75, -0.75);
    painter.setPen(QPen(border, hasFocus() ? 2.0 : (hot ? 1.6 : 1.0)));
    painter.setBrush(background);
    painter.drawRoundedRect(box, design_tokens::kRadiusLg, design_tokens::kRadiusLg);

    const bool compact = columns_ == 1 && rows_ == 1;
    if (!compact) {
        // 大磁贴加两圈极淡的装饰弧，避免大面积纯色显得空
        QColor ornament = WithAlpha(foreground, tone_ == TileTone::Accent ? 26 : 18);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(ornament, 1.5));
        const QPointF ornament_center(width() - 6.0, height() - 6.0);
        const qreal base_radius = qMin(width(), height()) * 0.30;
        painter.drawEllipse(ornament_center, base_radius, base_radius);
        painter.drawEllipse(ornament_center, base_radius * 1.42, base_radius * 1.42);
    }

    const int margin = qBound(12, qMin(width(), height()) / 11, 20);
    if (compact) {
        const qreal icon_size = qBound(20.0, qMin(width(), height()) * 0.30, 36.0);
        const QRectF icon_rect((width() - icon_size) / 2.0, height() * 0.21, icon_size, icon_size);
        const QPixmap pixmap = TintedIcon(icon_, foreground, qRound(icon_size));
        if (!pixmap.isNull()) {
            painter.drawPixmap(icon_rect, pixmap, QRectF(pixmap.rect()));
        }
        QFont title_font = font();
        title_font.setPixelSize(qBound(10, qRound(height() * 0.11), 12));
        title_font.setWeight(QFont::DemiBold);
        const QRectF title_rect(6.0, height() - 34.0, width() - 12.0, 22.0);
        DrawElidedText(painter, title_rect, title_, title_font, foreground, Qt::AlignCenter);
        return;
    }

    const bool wide = width() >= qRound(height() * 1.5);
    const qreal icon_size = qBound(22.0, qMin(width(), height()) * 0.19, 36.0);
    const QPixmap pixmap = TintedIcon(icon_, foreground, qRound(icon_size));

    QFont title_font = font();
    title_font.setPixelSize(qBound(13, qRound(qMin(width(), height()) * 0.13), 18));
    title_font.setWeight(QFont::DemiBold);
    QFont subtitle_font = font();
    subtitle_font.setPixelSize(qBound(10, qRound(title_font.pixelSize() * 0.72), 12));
    const int title_height = QFontMetrics(title_font).height();
    const int subtitle_height = QFontMetrics(subtitle_font).height();
    const bool has_subtitle = !subtitle_.isEmpty() && height() >= 92;

    if (wide) {
        const QRectF icon_rect(margin, (height() - icon_size) / 2.0, icon_size, icon_size);
        if (!pixmap.isNull()) {
            painter.drawPixmap(icon_rect, pixmap, QRectF(pixmap.rect()));
        }
        const qreal text_left = margin + icon_size + 12.0;
        const qreal text_width = qMax(10.0, width() - text_left - margin);
        if (has_subtitle) {
            const qreal total_height = title_height + 2.0 + subtitle_height;
            const qreal top = (height() - total_height) / 2.0;
            DrawElidedText(painter, QRectF(text_left, top, text_width, title_height), title_, title_font, foreground);
            DrawElidedText(painter, QRectF(text_left, top + title_height + 2.0, text_width, subtitle_height), subtitle_,
                           subtitle_font, muted);
        } else {
            const qreal top = (height() - title_height) / 2.0;
            DrawElidedText(painter, QRectF(text_left, top, text_width, title_height), title_, title_font, foreground);
        }
    } else {
        const QRectF icon_rect(margin, margin, icon_size, icon_size);
        if (!pixmap.isNull()) {
            painter.drawPixmap(icon_rect, pixmap, QRectF(pixmap.rect()));
        }
        const qreal text_width = qMax(10.0, width() - 2.0 * margin);
        qreal top = height() - margin - title_height;
        if (has_subtitle) {
            top -= subtitle_height + 2.0;
            DrawElidedText(painter, QRectF(margin, top + title_height + 2.0, text_width, subtitle_height), subtitle_,
                           subtitle_font, muted);
        }
        DrawElidedText(painter, QRectF(margin, top, text_width, title_height), title_, title_font, foreground);
    }
}

void TileCard::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        emit Clicked(this);
    }
    QWidget::mouseReleaseEvent(event);
}

void TileCard::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Space) {
        emit Clicked(this);
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void TileCard::enterEvent(QEvent* event) {
    QWidget::enterEvent(event);
    update();
}

void TileCard::leaveEvent(QEvent* event) {
    QWidget::leaveEvent(event);
    update();
}

void TileCard::changeEvent(QEvent* event) {
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange ||
        event->type() == QEvent::ApplicationPaletteChange) {
        update();
    }
    QWidget::changeEvent(event);
}
