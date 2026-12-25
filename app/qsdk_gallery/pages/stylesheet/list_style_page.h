#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_LIST_STYLE_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_LIST_STYLE_PAGE_H_

#include <QWidget>

// 展示 QListView 与 QListWidget 在 itemview.qss 下的外观
class ListStylePage : public QWidget {
public:
    explicit ListStylePage(QWidget* parent = nullptr);

private:
    void InitUi();
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_LIST_STYLE_PAGE_H_
