#include "pages/grid/tile_grid_layout.h"

#include "pages/grid/tile_card.h"

#include <QWidget>
#include <qglobal.h>

namespace {

using Occupancy = QVector<QVector<bool>>;

TileExtent ExtentOf(const TileCard* card) {
    return TileExtent{card->GridColumns(), card->GridRows()};
}

Occupancy EmptyOccupancy(const TileGridMetrics& metrics) {
    return Occupancy(metrics.rows, QVector<bool>(metrics.columns, false));
}

bool IsInBounds(const TileGridMetrics& metrics, const QPoint& anchor, const TileExtent& extent) {
    return anchor.x() >= 0 && anchor.y() >= 0 && anchor.x() + extent.columns <= metrics.columns &&
           anchor.y() + extent.rows <= metrics.rows;
}

bool CanPlace(const Occupancy& occupancy, const TileGridMetrics& metrics, const QPoint& anchor,
              const TileExtent& extent) {
    if (!IsInBounds(metrics, anchor, extent)) {
        return false;
    }
    for (int row = 0; row < extent.rows; ++row) {
        for (int column = 0; column < extent.columns; ++column) {
            if (occupancy[anchor.y() + row][anchor.x() + column]) {
                return false;
            }
        }
    }
    return true;
}

void MarkCells(Occupancy& occupancy, const TileGridMetrics& metrics, const QPoint& anchor, const TileExtent& extent,
               bool occupied) {
    if (!IsInBounds(metrics, anchor, extent)) {
        return;
    }
    for (int row = 0; row < extent.rows; ++row) {
        for (int column = 0; column < extent.columns; ++column) {
            occupancy[anchor.y() + row][anchor.x() + column] = occupied;
        }
    }
}

QPoint FindFirstFit(const Occupancy& occupancy, const TileGridMetrics& metrics, const TileExtent& extent) {
    for (int row = 0; row < metrics.rows; ++row) {
        for (int column = 0; column < metrics.columns; ++column) {
            const QPoint anchor(column, row);
            if (CanPlace(occupancy, metrics, anchor, extent)) {
                return anchor;
            }
        }
    }
    return QPoint(-1, -1);
}

bool CellInRect(const QPoint& cell, const QPoint& anchor, const TileExtent& extent) {
    return cell.x() >= anchor.x() && cell.x() < anchor.x() + extent.columns && cell.y() >= anchor.y() &&
           cell.y() < anchor.y() + extent.rows;
}

TileCard* CardAtCell(const QHash<TileCard*, QPoint>& positions, const QVector<TileCard*>& cards, const TileCard* ignore,
                     const QPoint& cell) {
    for (TileCard* card : cards) {
        if (card == ignore) {
            continue;
        }
        const QPoint anchor = positions.value(card, QPoint(-1, -1));
        if (anchor.x() < 0 || anchor.y() < 0) {
            continue;
        }
        if (CellInRect(cell, anchor, ExtentOf(card))) {
            return card;
        }
    }
    return nullptr;
}

void BuildOccupancyExcluding(Occupancy& occupancy, const TileGridMetrics& metrics,
                             const QHash<TileCard*, QPoint>& positions, const QVector<TileCard*>& cards,
                             const TileCard* first_exclude, const TileCard* second_exclude = nullptr) {
    for (TileCard* card : cards) {
        if (card == first_exclude || card == second_exclude) {
            continue;
        }
        const QPoint anchor = positions.value(card, QPoint(-1, -1));
        if (anchor.x() < 0 || anchor.y() < 0) {
            continue;
        }
        MarkCells(occupancy, metrics, anchor, ExtentOf(card), true);
    }
}

}  // namespace

class TileLayoutStrategy {
public:
    virtual ~TileLayoutStrategy() = default;
    virtual TileLayoutMode Mode() const = 0;
    virtual void Arrange(TileGridLayout& layout) = 0;
    virtual TileDropPreview PreviewDrag(TileGridLayout& layout, TileCard* card, const QPoint& pos) = 0;
    virtual bool CommitDrag(TileGridLayout& layout, TileCard* card, const TileDropPreview& preview) = 0;
};

namespace {

// 自动排列：按 items 顺序从左到右、从上到下找第一个能放下的位置
class AutoFlowStrategy final : public TileLayoutStrategy {
public:
    TileLayoutMode Mode() const override { return TileLayoutMode::AutoFlow; }

    void Arrange(TileGridLayout& layout) override {
        layout.ApplyPositions(layout.ComputeAutoPositions(layout.Cards()));
    }

    TileDropPreview PreviewDrag(TileGridLayout& layout, TileCard* card, const QPoint& pos) override {
        TileDropPreview preview;
        const TileGridMetrics& metrics = layout.Metrics();
        const QPoint cell = metrics.CellAt(pos);
        if (!metrics.ContainsCell(cell)) {
            return preview;
        }
        preview.inside_grid = true;
        preview.extent = ExtentOf(card);
        preview.anchor = cell;
        preview.target_rect = metrics.CellRect(cell, TileExtent{1, 1});

        const QHash<TileCard*, QPoint> positions = layout.Positions();
        TileCard* target = CardAtCell(positions, layout.Cards(), card, cell);
        if (target == nullptr) {
            return preview;
        }

        const QVector<TileCard*> cards = layout.Cards();
        const int drag_index = cards.indexOf(card);
        const int target_index = cards.indexOf(target);
        if (drag_index < 0 || target_index < 0) {
            return preview;
        }
        QVector<TileCard*> new_order = cards;
        new_order.removeAt(drag_index);
        new_order.insert(qBound(0, target_index, new_order.size()), card);

        const QHash<TileCard*, QPoint> new_positions = layout.ComputeAutoPositions(new_order);
        const QPoint anchor = new_positions.value(card, QPoint(-1, -1));
        if (anchor.x() < 0 || anchor.y() < 0) {
            return preview;
        }
        preview.valid = true;
        preview.anchor = anchor;
        preview.target_rect = layout.RectFor(anchor, preview.extent);
        preview.order = new_order;
        return preview;
    }

    bool CommitDrag(TileGridLayout& layout, TileCard* card, const TileDropPreview& preview) override {
        Q_UNUSED(card);
        if (!preview.valid || preview.order.isEmpty()) {
            return false;
        }
        layout.ReorderCards(preview.order);
        layout.Relayout();
        return true;
    }
};

// 自由布局：每个磁贴保留格子坐标，可移动到空位；同格拖拽时尝试互相交换
class FreeGridStrategy final : public TileLayoutStrategy {
public:
    TileLayoutMode Mode() const override { return TileLayoutMode::FreeGrid; }

    void Arrange(TileGridLayout& layout) override {
        const TileGridMetrics& metrics = layout.Metrics();
        const QHash<TileCard*, QPoint> previous = layout.Positions();
        Occupancy occupancy = EmptyOccupancy(metrics);
        QHash<TileCard*, QPoint> positions;

        for (TileCard* card : layout.Cards()) {
            const TileExtent extent = ExtentOf(card);
            QPoint anchor = previous.value(card, QPoint(-1, -1));
            if (!CanPlace(occupancy, metrics, anchor, extent)) {
                anchor = FindFirstFit(occupancy, metrics, extent);
            }
            positions.insert(card, anchor);
            if (anchor.x() >= 0 && anchor.y() >= 0) {
                MarkCells(occupancy, metrics, anchor, extent, true);
            }
        }
        layout.ApplyPositions(positions);
    }

    TileDropPreview PreviewDrag(TileGridLayout& layout, TileCard* card, const QPoint& pos) override {
        TileDropPreview preview;
        const TileGridMetrics& metrics = layout.Metrics();
        const QPoint cell = metrics.CellAt(pos);
        if (!metrics.ContainsCell(cell)) {
            return preview;
        }
        preview.inside_grid = true;
        preview.extent = ExtentOf(card);
        preview.anchor = cell;
        preview.target_rect = metrics.CellRect(cell, TileExtent{1, 1});

        const QHash<TileCard*, QPoint> positions = layout.Positions();
        const QVector<TileCard*> cards = layout.Cards();
        const QPoint old_anchor = positions.value(card, QPoint(-1, -1));

        Occupancy occupancy = EmptyOccupancy(metrics);
        BuildOccupancyExcluding(occupancy, metrics, positions, cards, card);

        // 先找包含落点格、且完全空闲的合法锚点（支持跨格磁贴边缘落点）
        QPoint move_anchor(-1, -1);
        for (int offset_y = 0; offset_y < preview.extent.rows && move_anchor.x() < 0; ++offset_y) {
            for (int offset_x = 0; offset_x < preview.extent.columns; ++offset_x) {
                const QPoint candidate(cell.x() - offset_x, cell.y() - offset_y);
                if (CanPlace(occupancy, metrics, candidate, preview.extent)) {
                    move_anchor = candidate;
                    break;
                }
            }
        }
        if (move_anchor.x() >= 0 && move_anchor.y() >= 0) {
            preview.valid = true;
            preview.anchor = move_anchor;
            preview.target_rect = layout.RectFor(move_anchor, preview.extent);
            return preview;
        }

        // 落在其他磁贴上：两个磁贴都能放进对方位置时允许交换
        TileCard* occupant = CardAtCell(positions, cards, card, cell);
        if (occupant != nullptr && old_anchor.x() >= 0 && old_anchor.y() >= 0) {
            const QPoint occupant_anchor = positions.value(occupant, QPoint(-1, -1));
            const TileExtent occupant_extent = ExtentOf(occupant);
            Occupancy swap_occupancy = EmptyOccupancy(metrics);
            BuildOccupancyExcluding(swap_occupancy, metrics, positions, cards, card, occupant);
            if (IsInBounds(metrics, occupant_anchor, preview.extent) &&
                CanPlace(swap_occupancy, metrics, occupant_anchor, preview.extent) &&
                CanPlace(swap_occupancy, metrics, old_anchor, occupant_extent)) {
                preview.valid = true;
                preview.anchor = occupant_anchor;
                preview.swap_card = occupant;
                preview.target_rect = layout.RectFor(occupant_anchor, preview.extent);
                return preview;
            }
        }
        return preview;
    }

    bool CommitDrag(TileGridLayout& layout, TileCard* card, const TileDropPreview& preview) override {
        if (!preview.valid) {
            return false;
        }
        QHash<TileCard*, QPoint> positions = layout.Positions();
        if (preview.swap_card != nullptr) {
            const QPoint old_anchor = positions.value(card, QPoint(-1, -1));
            positions.insert(card, preview.anchor);
            positions.insert(preview.swap_card, old_anchor);
        } else {
            positions.insert(card, preview.anchor);
        }
        layout.ApplyPositions(positions);
        return true;
    }
};

}  // namespace

// ---- TileGridMetrics ----
bool TileGridMetrics::ContainsCell(const QPoint& cell_pos) const {
    return cell_pos.x() >= 0 && cell_pos.y() >= 0 && cell_pos.x() < columns && cell_pos.y() < rows;
}

QPoint TileGridMetrics::CellAt(const QPoint& pos) const {
    if (!area.contains(pos)) {
        return QPoint(-1, -1);
    }
    const int stride = cell + spacing;
    const QPoint local = pos - area.topLeft();
    // 落在格子之间的间距里时归到最近的一格，避免大磁贴中心刚好落在内部缝隙上无法落点
    const int column = (local.x() + spacing / 2) / stride;
    const int row = (local.y() + spacing / 2) / stride;
    if (!ContainsCell(QPoint(column, row))) {
        return QPoint(-1, -1);
    }
    return QPoint(column, row);
}

QRect TileGridMetrics::CellRect(const QPoint& anchor, const TileExtent& extent) const {
    return QRect(area.left() + anchor.x() * (cell + spacing), area.top() + anchor.y() * (cell + spacing),
                 extent.columns * cell + (extent.columns - 1) * spacing,
                 extent.rows * cell + (extent.rows - 1) * spacing);
}

QRect TileGridMetrics::ExpandedCellRect(int column, int row) const {
    return CellRect(QPoint(column, row), TileExtent{1, 1})
        .adjusted(-spacing / 2, -spacing / 2, spacing / 2, spacing / 2);
}

// ---- TileGridLayout ----
TileGridLayout::TileGridLayout(QWidget* parent) : QLayout(parent), strategy_(std::make_unique<AutoFlowStrategy>()) {
    setContentsMargins(0, 0, 0, 0);
}

TileGridLayout::~TileGridLayout() {
    while (!items_.isEmpty()) {
        delete items_.takeLast();
    }
}

void TileGridLayout::addItem(QLayoutItem* item) {
    if (item == nullptr) {
        return;
    }
    items_.append(item);
    if (auto* card = qobject_cast<TileCard*>(item->widget())) {
        cards_.append(card);
    }
    invalidate();
    if (geometry_rect_.isValid()) {
        Relayout();
    }
}

int TileGridLayout::count() const {
    return items_.size();
}

QLayoutItem* TileGridLayout::itemAt(int index) const {
    return index >= 0 && index < items_.size() ? items_.at(index) : nullptr;
}

QLayoutItem* TileGridLayout::takeAt(int index) {
    if (index < 0 || index >= items_.size()) {
        return nullptr;
    }
    QLayoutItem* item = items_.takeAt(index);
    if (auto* card = qobject_cast<TileCard*>(item->widget())) {
        cards_.removeOne(card);
        positions_.remove(card);
    }
    invalidate();
    if (geometry_rect_.isValid()) {
        Relayout();
    }
    return item;
}

Qt::Orientations TileGridLayout::expandingDirections() const {
    return Qt::Horizontal | Qt::Vertical;
}

bool TileGridLayout::hasHeightForWidth() const {
    return false;
}

int TileGridLayout::heightForWidth(int width) const {
    Q_UNUSED(width);
    return -1;
}

QSize TileGridLayout::sizeHint() const {
    return QSize(640, 500);
}

QSize TileGridLayout::minimumSize() const {
    return QSize(480, 400);
}

void TileGridLayout::setGeometry(const QRect& rect) {
    QLayout::setGeometry(rect);
    geometry_rect_ = rect;
    UpdateMetrics();
    if (strategy_ != nullptr) {
        strategy_->Arrange(*this);
    }
}

TileLayoutMode TileGridLayout::Mode() const {
    return strategy_ != nullptr ? strategy_->Mode() : TileLayoutMode::AutoFlow;
}

void TileGridLayout::SetMode(TileLayoutMode mode) {
    if (Mode() == mode) {
        return;
    }
    strategy_ = mode == TileLayoutMode::AutoFlow
                    ? std::unique_ptr<TileLayoutStrategy>(std::make_unique<AutoFlowStrategy>())
                    : std::unique_ptr<TileLayoutStrategy>(std::make_unique<FreeGridStrategy>());
    invalidate();
    Relayout();
}

void TileGridLayout::SetGridShape(int columns, int rows) {
    columns = qMax(1, columns);
    rows = qMax(1, rows);
    if (grid_columns_ == columns && grid_rows_ == rows) {
        return;
    }
    grid_columns_ = columns;
    grid_rows_ = rows;
    invalidate();
    Relayout();
}

const TileGridMetrics& TileGridLayout::Metrics() const {
    return metrics_;
}

const QVector<TileCard*>& TileGridLayout::Cards() const {
    return cards_;
}

const QHash<TileCard*, QPoint>& TileGridLayout::Positions() const {
    return positions_;
}

QRect TileGridLayout::RectFor(const QPoint& anchor, const TileExtent& extent) const {
    return metrics_.CellRect(anchor, extent);
}

QHash<TileCard*, QPoint> TileGridLayout::ComputeAutoPositions(const QVector<TileCard*>& order) const {
    Occupancy occupancy = EmptyOccupancy(metrics_);
    QHash<TileCard*, QPoint> positions;
    for (TileCard* card : order) {
        const TileExtent extent = ExtentOf(card);
        const QPoint anchor = FindFirstFit(occupancy, metrics_, extent);
        positions.insert(card, anchor);
        if (anchor.x() >= 0 && anchor.y() >= 0) {
            MarkCells(occupancy, metrics_, anchor, extent, true);
        }
    }
    return positions;
}

void TileGridLayout::ApplyPositions(const QHash<TileCard*, QPoint>& positions) {
    positions_ = positions;
    for (TileCard* card : cards_) {
        const QPoint anchor = positions_.value(card, QPoint(-1, -1));
        if (anchor.x() < 0 || anchor.y() < 0) {
            card->hide();
            card->setGeometry(QRect());
            continue;
        }
        card->show();
        card->setGeometry(RectFor(anchor, ExtentOf(card)));
    }
}

void TileGridLayout::ReorderCards(const QVector<TileCard*>& order) {
    if (order.size() != cards_.size()) {
        return;
    }
    QHash<TileCard*, QLayoutItem*> item_by_card;
    for (QLayoutItem* item : items_) {
        if (auto* card = qobject_cast<TileCard*>(item->widget())) {
            item_by_card.insert(card, item);
        }
    }
    QVector<QLayoutItem*> new_items;
    QVector<TileCard*> new_cards;
    new_items.reserve(items_.size());
    new_cards.reserve(cards_.size());
    for (TileCard* card : order) {
        if (!item_by_card.contains(card) || new_cards.contains(card)) {
            continue;
        }
        new_cards.append(card);
        new_items.append(item_by_card.value(card));
    }
    for (TileCard* card : cards_) {
        if (!new_cards.contains(card)) {
            new_cards.append(card);
            new_items.append(item_by_card.value(card));
        }
    }
    items_ = new_items;
    cards_ = new_cards;
}

void TileGridLayout::Relayout() {
    if (!geometry_rect_.isValid() || geometry_rect_.isEmpty()) {
        return;
    }
    UpdateMetrics();
    if (strategy_ != nullptr) {
        strategy_->Arrange(*this);
    }
    if (QWidget* host = parentWidget()) {
        host->update();
    }
}

TileDropPreview TileGridLayout::PreviewDrag(TileCard* card, const QPoint& pos) {
    if (strategy_ == nullptr || card == nullptr) {
        return TileDropPreview();
    }
    return strategy_->PreviewDrag(*this, card, pos);
}

bool TileGridLayout::CommitDrag(TileCard* card, const TileDropPreview& preview) {
    if (strategy_ == nullptr || card == nullptr) {
        return false;
    }
    return strategy_->CommitDrag(*this, card, preview);
}

void TileGridLayout::UpdateMetrics() {
    constexpr int kSpacing = 12;
    constexpr int kMargin = 24;
    const int columns = grid_columns_;
    const int rows = grid_rows_;

    metrics_.columns = columns;
    metrics_.rows = rows;
    metrics_.spacing = kSpacing;

    const int available_width = geometry_rect_.width() - 2 * kMargin - (columns - 1) * kSpacing;
    const int available_height = geometry_rect_.height() - 2 * kMargin - (rows - 1) * kSpacing;
    int cell = qMin(available_width / columns, available_height / rows);
    cell = qBound(36, cell, 132);
    metrics_.cell = cell;

    const int grid_width = columns * cell + (columns - 1) * kSpacing;
    const int grid_height = rows * cell + (rows - 1) * kSpacing;
    const int left = geometry_rect_.left() + (geometry_rect_.width() - grid_width) / 2;
    const int top = geometry_rect_.top() + (geometry_rect_.height() - grid_height) / 2;
    metrics_.area = QRect(left, top, grid_width, grid_height);
}
