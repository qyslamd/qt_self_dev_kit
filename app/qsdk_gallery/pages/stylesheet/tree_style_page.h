#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_TREE_STYLE_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_TREE_STYLE_PAGE_H_

#include <QWidget>

class QTreeView;
class QTreeWidget;

// 展示 QTreeWidget 与 QTreeView 在当前样式表下的外观
class TreeStylePage : public QWidget {
public:
    explicit TreeStylePage(QWidget* parent = nullptr);

private:
    void InitUi();
    void PopulateTreeWidget();
    void PopulateTreeView();

    QTreeWidget* tree_widget_ = nullptr;
    QTreeView* tree_view_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_TREE_STYLE_PAGE_H_
