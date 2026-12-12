#ifndef QWIDGET_NEW_UI_PAGES_ABOUT_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_ABOUT_PAGE_H_

#include <QWidget>

// 关于页：程序名、版本、Qt 版本与一句说明
class AboutPage : public QWidget {
    Q_OBJECT
public:
    explicit AboutPage(QWidget* parent = nullptr);
};

#endif  // QWIDGET_NEW_UI_PAGES_ABOUT_PAGE_H_
