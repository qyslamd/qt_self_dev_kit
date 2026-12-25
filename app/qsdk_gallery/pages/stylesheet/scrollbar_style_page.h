#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_SCROLLBAR_STYLE_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_SCROLLBAR_STYLE_PAGE_H_

#include <QWidget>

// 展示 scrollbar.qss 中垂直与水平滚动条的外观
class ScrollBarStylePage : public QWidget {
public:
    explicit ScrollBarStylePage(QWidget* parent = nullptr);

private:
    void InitUi();
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_SCROLLBAR_STYLE_PAGE_H_
