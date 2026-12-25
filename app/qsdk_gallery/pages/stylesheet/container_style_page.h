#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_CONTAINER_STYLE_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_CONTAINER_STYLE_PAGE_H_

#include <QWidget>

// 展示 container.qss 中分组框、滚动区、分割器、信息卡片与横幅的外观
class ContainerStylePage : public QWidget {
public:
    explicit ContainerStylePage(QWidget* parent = nullptr);

private:
    void InitUi();
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_CONTAINER_STYLE_PAGE_H_
