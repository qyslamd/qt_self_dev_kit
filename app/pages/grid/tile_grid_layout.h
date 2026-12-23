#ifndef QWIDGET_NEW_UI_PAGES_GRID_TILE_GRID_LAYOUT_H_
#define QWIDGET_NEW_UI_PAGES_GRID_TILE_GRID_LAYOUT_H_

#include <QHash>
#include <QLayout>
#include <QPoint>
#include <QRect>
#include <QVector>
#include <memory>

class TileCard;
class TileLayoutStrategy;

struct TileExtent {
    int columns = 1;
    int rows = 1;
};

// 网格几何：把控件矩形换算成 5x4 单元网格，格子大小随控件尺寸自适应
class TileGridMetrics {
public:
    QRect area;
    int columns = 5;
    int rows = 4;
    int spacing = 12;
    int cell = 96;

    QPoint CellAt(const QPoint& pos) const;
    bool ContainsCell(const QPoint& cell_pos) const;
    QRect CellRect(const QPoint& anchor, const TileExtent& extent) const;
    QRect ExpandedCellRect(int column, int row) const;
};

enum class TileLayoutMode {
    AutoFlow,
    FreeGrid,
};

struct TileDropPreview {
    bool valid = false;
    bool inside_grid = false;
    QPoint anchor;
    TileExtent extent;
    QRect target_rect;
    TileCard* swap_card = nullptr;
    QVector<TileCard*> order;
};

// 可插拔策略的 QLayout：自动流式排列或自由网格定位，拖拽只产生预览，落点后才提交
class TileGridLayout : public QLayout {
    Q_OBJECT
    Q_DISABLE_COPY(TileGridLayout)

public:
    explicit TileGridLayout(QWidget* parent = nullptr);
    ~TileGridLayout() override;

    void addItem(QLayoutItem* item) override;
    int count() const override;
    QLayoutItem* itemAt(int index) const override;
    QLayoutItem* takeAt(int index) override;
    Qt::Orientations expandingDirections() const override;
    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;
    QSize sizeHint() const override;
    QSize minimumSize() const override;
    void setGeometry(const QRect& rect) override;

    TileLayoutMode Mode() const;
    void SetMode(TileLayoutMode mode);
    void SetGridShape(int columns, int rows);

    const TileGridMetrics& Metrics() const;
    const QVector<TileCard*>& Cards() const;
    const QHash<TileCard*, QPoint>& Positions() const;

    QRect RectFor(const QPoint& anchor, const TileExtent& extent) const;
    QHash<TileCard*, QPoint> ComputeAutoPositions(const QVector<TileCard*>& order) const;
    void ApplyPositions(const QHash<TileCard*, QPoint>& positions);
    void ReorderCards(const QVector<TileCard*>& order);
    void Relayout();

    TileDropPreview PreviewDrag(TileCard* card, const QPoint& pos);
    bool CommitDrag(TileCard* card, const TileDropPreview& preview);

private:
    void UpdateMetrics();

    QVector<QLayoutItem*> items_;
    QVector<TileCard*> cards_;
    QHash<TileCard*, QPoint> positions_;
    std::unique_ptr<TileLayoutStrategy> strategy_;
    TileGridMetrics metrics_;
    QRect geometry_rect_;
    int grid_columns_ = 5;
    int grid_rows_ = 4;
};

#endif  // QWIDGET_NEW_UI_PAGES_GRID_TILE_GRID_LAYOUT_H_
