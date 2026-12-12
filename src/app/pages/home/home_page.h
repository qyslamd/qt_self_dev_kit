#ifndef QWIDGET_NEW_UI_HOME_PAGE_H_
#define QWIDGET_NEW_UI_HOME_PAGE_H_

#include <QWidget>

// 首页占位：做正式业务时把内容换进 HomePage 即可，tab 与窗口框架不用动
class HomePage : public QWidget {
    Q_OBJECT
public:
    explicit HomePage(QWidget* parent = nullptr);
};

#endif  // QWIDGET_NEW_UI_HOME_PAGE_H_
