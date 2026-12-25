#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_TAB_STYLE_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_TAB_STYLE_PAGE_H_

#include <QWidget>

// 展示 tab.qss 中 QTabWidget 与内部 QTabBar 的外观
class TabStylePage : public QWidget {
public:
    explicit TabStylePage(QWidget* parent = nullptr);

private:
    void InitUi();
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_TAB_STYLE_PAGE_H_
