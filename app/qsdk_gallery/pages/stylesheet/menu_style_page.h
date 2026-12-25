#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_MENU_STYLE_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_MENU_STYLE_PAGE_H_

#include <QWidget>

// 展示 menu.qss 中菜单栏、菜单、工具栏、状态栏与工具提示的外观
class MenuStylePage : public QWidget {
public:
    explicit MenuStylePage(QWidget* parent = nullptr);

private:
    void InitUi();
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_MENU_STYLE_PAGE_H_
