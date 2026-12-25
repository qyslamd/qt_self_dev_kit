#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_LABEL_STYLE_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_LABEL_STYLE_PAGE_H_

#include <QWidget>

// 展示 label.qss 中 QLabel 的基础态与动态角色态
class LabelStylePage : public QWidget {
public:
    explicit LabelStylePage(QWidget* parent = nullptr);

private:
    void InitUi();
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_LABEL_STYLE_PAGE_H_
