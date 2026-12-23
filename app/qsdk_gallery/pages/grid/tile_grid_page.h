#ifndef QWIDGET_NEW_UI_PAGES_GRID_TILE_GRID_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_GRID_TILE_GRID_PAGE_H_

#include <QWidget>

// 磁贴网格展示页：多尺寸磁贴、自动/自由布局、拖拽重排与调试覆盖层。
class TileGridPage : public QWidget {
    Q_OBJECT

public:
    explicit TileGridPage(QWidget* parent = nullptr);
};

#endif  // QWIDGET_NEW_UI_PAGES_GRID_TILE_GRID_PAGE_H_
