#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_WIDGET_STYLE_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_WIDGET_STYLE_PAGE_H_

#include <QWidget>

// 展示 widget.qss 中主窗口分隔条、图形视图与堆叠容器的外观
class WidgetStylePage : public QWidget {
public:
    explicit WidgetStylePage(QWidget* parent = nullptr);

private:
    void InitUi();
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_WIDGET_STYLE_PAGE_H_
