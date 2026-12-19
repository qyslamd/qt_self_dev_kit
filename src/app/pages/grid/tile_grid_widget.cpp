#include "pages/grid/tile_grid_widget.h"

#include "pages/grid/tile_card.h"
#include "shared/theme_style.h"

#include <QApplication>
#include <QEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>

namespace {

QColor WithAlpha(const QColor& color, int alpha) {
    QColor result = color;
    result.setAlpha(alpha);
    return result;
}

}  // namespace

class TileGridOverlay final : public QWidget {
public:
    explicit TileGridOverlay(TileGridWidget* owner) : QWidget(owner), owner_(owner) {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_TranslucentBackground, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
    }

protected:
    void paintEvent(QPaintEvent* event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        owner_->PaintOverlay(painter);
    }

private:
    TileGridWidget* owner_ = nullptr;
};

TileGridWidget::TileGridWidget(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("tile-grid-widget"));
    setMinimumSize(480, 400);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    layout_ = new TileGridLayout(this);
    layout_->setContentsMargins(0, 0, 0, 0);
    installEventFilter(this);

    overlay_ = new TileGridOverlay(this);
    overlay_->setGeometry(rect());
    overlay_->installEventFilter(this);
    overlay_->raise();
}

TileGridWidget::~TileGridWidget() = default;

void TileGridWidget::AddTile(TileCard* card) {
    if (card == nullptr) {
        return;
    }
    cards_by_id_.insert(card->TileId(), card);
    card->installEventFilter(this);
    connect(card, &TileCard::Clicked, this, [this](TileCard* clicked) { emit TileClicked(clicked->Title()); });
    layout_->addWidget(card);
    overlay_->raise();
}

void TileGridWidget::SetGridShape(int columns, int rows) {
    if (layout_ == nullptr) {
        return;
    }
    layout_->SetGridShape(columns, rows);
    overlay_->update();
    update();
}

bool TileGridWidget::EditEnabled() const {
    return edit_enabled_;
}

void TileGridWidget::SetEditEnabled(bool enabled) {
    if (edit_enabled_ == enabled) {
        return;
    }
    edit_enabled_ = enabled;
    if (!edit_enabled_) {
        press_card_ = nullptr;
        dragging_ = false;
        if (drag_card_ != nullptr) {
            drag_card_->SetDragging(false);
            drag_card_ = nullptr;
        }
        preview_ = TileDropPreview();
        drag_pixmap_ = QPixmap();
        overlay_->update();
    }
}

bool TileGridWidget::AutoLayout() const {
    return layout_ != nullptr && layout_->Mode() == TileLayoutMode::AutoFlow;
}

void TileGridWidget::SetAutoLayout(bool auto_layout) {
    if (layout_ == nullptr) {
        return;
    }
    layout_->SetMode(auto_layout ? TileLayoutMode::AutoFlow : TileLayoutMode::FreeGrid);
    overlay_->update();
    update();
}

bool TileGridWidget::ShowBaseGrid() const {
    return show_base_grid_;
}

void TileGridWidget::SetShowBaseGrid(bool show) {
    if (show_base_grid_ == show) {
        return;
    }
    show_base_grid_ = show;
    update();
}

bool TileGridWidget::ShowJudgeGrid() const {
    return show_judge_grid_;
}

void TileGridWidget::SetShowJudgeGrid(bool show) {
    if (show_judge_grid_ == show) {
        return;
    }
    show_judge_grid_ = show;
    overlay_->update();
}

bool TileGridWidget::ShowOccupiedGrid() const {
    return show_occupied_grid_;
}

void TileGridWidget::SetShowOccupiedGrid(bool show) {
    if (show_occupied_grid_ == show) {
        return;
    }
    show_occupied_grid_ = show;
    overlay_->update();
}

int TileGridWidget::DropStyleValue() const {
    return static_cast<int>(drop_style_);
}

void TileGridWidget::SetDropStyle(int style) {
    const int bounded = qBound(0, style, 2);
    if (static_cast<int>(drop_style_) == bounded) {
        return;
    }
    drop_style_ = static_cast<DropStyle>(bounded);
    overlay_->update();
}

int TileGridWidget::TileCount() const {
    return layout_ != nullptr ? layout_->count() : 0;
}

bool TileGridWidget::eventFilter(QObject* watched, QEvent* event) {
    auto* source = qobject_cast<QWidget*>(watched);
    if (source == nullptr || (source != this && source != overlay_ && qobject_cast<TileCard*>(source) == nullptr)) {
        return QWidget::eventFilter(watched, event);
    }
    if (!edit_enabled_) {
        return QWidget::eventFilter(watched, event);
    }

    switch (event->type()) {
    case QEvent::MouseButtonPress: {
        auto* card = qobject_cast<TileCard*>(source);
        auto* mouse = static_cast<QMouseEvent*>(event);
        if (card != nullptr && mouse->button() == Qt::LeftButton) {
            press_card_ = card;
            press_canvas_pos_ = card->mapTo(this, mouse->pos());
            dragging_ = false;
            drag_card_ = nullptr;
        }
        return false;
    }
    case QEvent::MouseMove: {
        if (press_card_ == nullptr) {
            return false;
        }
        auto* mouse = static_cast<QMouseEvent*>(event);
        if (!(mouse->buttons() & Qt::LeftButton)) {
            return false;
        }
        const QPoint current = source->mapTo(this, mouse->pos());
        if (!dragging_) {
            if ((current - press_canvas_pos_).manhattanLength() < QApplication::startDragDistance()) {
                return false;
            }
            dragging_ = true;
            drag_card_ = press_card_;
            drag_pixmap_ = drag_card_->grab();
            preview_ = TileDropPreview();
            drag_card_->SetDragging(true);
            overlay_->raise();
        }
        preview_ = layout_->PreviewDrag(drag_card_, current);
        overlay_->update();
        return true;
    }
    case QEvent::MouseButtonRelease: {
        auto* mouse = static_cast<QMouseEvent*>(event);
        if (mouse->button() != Qt::LeftButton) {
            return false;
        }
        if (dragging_ && drag_card_ != nullptr) {
            const QPoint current = source->mapTo(this, mouse->pos());
            preview_ = layout_->PreviewDrag(drag_card_, current);
            const bool moved = preview_.valid && layout_->CommitDrag(drag_card_, preview_);
            const QString title = drag_card_->Title();
            drag_card_->SetDragging(false);
            dragging_ = false;
            drag_card_ = nullptr;
            press_card_ = nullptr;
            preview_ = TileDropPreview();
            drag_pixmap_ = QPixmap();
            overlay_->update();
            emit TileMoved(title, moved);
            return true;
        }
        if (source == press_card_) {
            press_card_ = nullptr;
            return false;
        }
        press_card_ = nullptr;
        dragging_ = false;
        drag_card_ = nullptr;
        return false;
    }
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}

void TileGridWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    if (!show_base_grid_) {
        return;
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    PaintBaseGrid(painter);
}

void TileGridWidget::PaintBaseGrid(QPainter& painter) const {
    if (layout_ == nullptr) {
        return;
    }
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const TileGridMetrics& metrics = layout_->Metrics();
    QColor fill = theme.surface_alt;
    fill.setAlpha(theme.dark ? 100 : 150);
    const QColor border = WithAlpha(theme.border, theme.dark ? 110 : 150);
    painter.save();
    painter.setPen(QPen(border, 1.0));
    painter.setBrush(fill);
    for (int row = 0; row < metrics.rows; ++row) {
        for (int column = 0; column < metrics.columns; ++column) {
            painter.drawRoundedRect(metrics.CellRect(QPoint(column, row), TileExtent{1, 1}).adjusted(2, 2, -2, -2), 10,
                                    10);
        }
    }
    painter.restore();
}

void TileGridWidget::PaintOverlay(QPainter& painter) const {
    if (layout_ == nullptr) {
        return;
    }
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const TileGridMetrics& metrics = layout_->Metrics();
    painter.save();

    if (show_judge_grid_) {
        painter.setPen(QPen(WithAlpha(theme.accent.accent, 120), 1.0, Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        for (int row = 0; row < metrics.rows; ++row) {
            for (int column = 0; column < metrics.columns; ++column) {
                painter.drawRoundedRect(metrics.ExpandedCellRect(column, row).adjusted(1, 1, -1, -1), 6, 6);
            }
        }
    }

    if (show_occupied_grid_) {
        painter.setPen(QPen(WithAlpha(theme.accent.accent, 160), 1.0, Qt::DotLine));
        painter.setBrush(Qt::NoBrush);
        const QHash<TileCard*, QPoint>& positions = layout_->Positions();
        for (TileCard* card : layout_->Cards()) {
            const QPoint anchor = positions.value(card, QPoint(-1, -1));
            if (anchor.x() < 0 || anchor.y() < 0) {
                continue;
            }
            for (int row = 0; row < card->GridRows(); ++row) {
                for (int column = 0; column < card->GridColumns(); ++column) {
                    const QRect cell =
                        metrics.CellRect(QPoint(anchor.x() + column, anchor.y() + row), TileExtent{1, 1});
                    painter.drawRect(cell.adjusted(3, 3, -3, -3));
                }
            }
        }
    }

    if (dragging_ && preview_.inside_grid && !preview_.target_rect.isEmpty()) {
        const QColor color = preview_.valid ? theme.accent.accent : theme.danger;
        const QRectF target = QRectF(preview_.target_rect).adjusted(1.0, 1.0, -1.0, -1.0);
        if (drop_style_ == DropStyle::Ghost && preview_.valid && !drag_pixmap_.isNull()) {
            painter.setOpacity(0.62);
            painter.drawPixmap(target, drag_pixmap_, QRectF(drag_pixmap_.rect()));
            painter.setOpacity(1.0);
            painter.setPen(QPen(WithAlpha(color, 210), 1.5));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(target, 12, 12);
        } else if (drop_style_ == DropStyle::Fill && preview_.valid) {
            painter.setPen(QPen(color, 2.0));
            painter.setBrush(WithAlpha(color, 55));
            painter.drawRoundedRect(target, 12, 12);
        } else {
            painter.setPen(QPen(color, 2.0, Qt::DashLine));
            painter.setBrush(preview_.valid ? Qt::NoBrush : WithAlpha(color, 28));
            painter.drawRoundedRect(target, 12, 12);
        }
    }
    painter.restore();
}

void TileGridWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    if (overlay_ != nullptr) {
        overlay_->setGeometry(rect());
        overlay_->raise();
        overlay_->update();
    }
    if (layout_ != nullptr) {
        layout_->Relayout();
    }
}

void TileGridWidget::changeEvent(QEvent* event) {
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange ||
        event->type() == QEvent::ApplicationPaletteChange) {
        update();
        if (overlay_ != nullptr) {
            overlay_->update();
        }
    }
    QWidget::changeEvent(event);
}
