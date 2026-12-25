#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_CHECK_STYLE_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_CHECK_STYLE_PAGE_H_

#include <QWidget>

// 展示 button.qss 中 QCheckBox / QRadioButton 的外观与状态
class CheckStylePage : public QWidget {
public:
    explicit CheckStylePage(QWidget* parent = nullptr);

private:
    void InitUi();
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_CHECK_STYLE_PAGE_H_
