#ifndef QWIDGET_NEW_UI_PAGES_GRID_TILE_GRID_WIDGET_H_
#define QWIDGET_NEW_UI_PAGES_GRID_TILE_GRID_WIDGET_H_

#include "pages/grid/tile_grid_layout.h"

#include <QHash>
#include <QPixmap>
#include <QPoint>
#include <QString>
#include <QWidget>

class QEvent;
class QPainter;
class QResizeEvent;
class TileCard;
class TileGridOverlay;

// 磁贴网格画布：管理拖拽状态与调试覆盖层；真正的几何计算交给 TileGridLayout
class TileGridWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(bool editEnabled READ EditEnabled WRITE SetEditEnabled)
    Q_PROPERTY(bool autoLayout READ AutoLayout WRITE SetAutoLayout)
    Q_PROPERTY(bool showBaseGrid READ ShowBaseGrid WRITE SetShowBaseGrid)
    Q_PROPERTY(bool showJudgeGrid READ ShowJudgeGrid WRITE SetShowJudgeGrid)
    Q_PROPERTY(bool showOccupiedGrid READ ShowOccupiedGrid WRITE SetShowOccupiedGrid)
    Q_PROPERTY(int dropStyle READ DropStyleValue WRITE SetDropStyle)
    Q_PROPERTY(int tileCount READ TileCount)
    Q_DISABLE_COPY(TileGridWidget)

public:
    enum class DropStyle {
        Fill,
        Outline,
        Ghost,
    };
    Q_ENUM(DropStyle)

    explicit TileGridWidget(QWidget* parent = nullptr);
    ~TileGridWidget() override;

    void AddTile(TileCard* card);
    void SetGridShape(int columns, int rows);

    bool EditEnabled() const;
    void SetEditEnabled(bool enabled);
    bool AutoLayout() const;
    void SetAutoLayout(bool auto_layout);
    bool ShowBaseGrid() const;
    void SetShowBaseGrid(bool show);
    bool ShowJudgeGrid() const;
    void SetShowJudgeGrid(bool show);
    bool ShowOccupiedGrid() const;
    void SetShowOccupiedGrid(bool show);
    int DropStyleValue() const;
    void SetDropStyle(int style);
    int TileCount() const;

signals:
    void TileClicked(const QString& title);
    void TileMoved(const QString& title, bool moved);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    friend class TileGridOverlay;
    void PaintBaseGrid(QPainter& painter) const;
    void PaintOverlay(QPainter& painter) const;

    TileGridLayout* layout_ = nullptr;
    TileGridOverlay* overlay_ = nullptr;
    QHash<QString, TileCard*> cards_by_id_;

    TileCard* press_card_ = nullptr;
    QPoint press_canvas_pos_;
    bool dragging_ = false;
    TileCard* drag_card_ = nullptr;
    QPixmap drag_pixmap_;
    TileDropPreview preview_;

    bool edit_enabled_ = true;
    bool show_base_grid_ = true;
    bool show_judge_grid_ = false;
    bool show_occupied_grid_ = false;
    DropStyle drop_style_ = DropStyle::Fill;
};

#endif  // QWIDGET_NEW_UI_PAGES_GRID_TILE_GRID_WIDGET_H_
