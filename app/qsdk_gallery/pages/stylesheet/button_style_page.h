#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_BUTTON_STYLE_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_BUTTON_STYLE_PAGE_H_

#include <QWidget>

// 展示 button.qss 中按钮族控件在当前样式表下的外观
class ButtonStylePage : public QWidget {
public:
    explicit ButtonStylePage(QWidget* parent = nullptr);

private:
    void InitUi();
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_BUTTON_STYLE_PAGE_H_
