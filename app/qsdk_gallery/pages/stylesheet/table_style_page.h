#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_TABLE_STYLE_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_TABLE_STYLE_PAGE_H_

#include <QWidget>

class QTableView;
class QTableWidget;

// 展示 QTableWidget 与 QTableView 在当前样式表下的外观
class TableStylePage : public QWidget {
public:
    explicit TableStylePage(QWidget* parent = nullptr);

private:
    void InitUi();
    void PopulateTableWidget();
    void PopulateTableView();

    QTableWidget* table_widget_ = nullptr;
    QTableView* table_view_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_TABLE_STYLE_PAGE_H_
