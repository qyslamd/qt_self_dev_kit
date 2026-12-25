#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_INPUT_STYLE_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_INPUT_STYLE_PAGE_H_

#include <QWidget>

// 展示 input.qss 中输入族控件在当前样式表下的外观
class InputStylePage : public QWidget {
public:
    explicit InputStylePage(QWidget* parent = nullptr);

private:
    void InitUi();
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_INPUT_STYLE_PAGE_H_
