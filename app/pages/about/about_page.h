#ifndef QWIDGET_NEW_UI_PAGES_ABOUT_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_ABOUT_PAGE_H_

#include <QWidget>

// 关于页：应用标识、版本与构建信息、系统信息卡片、本次运行命令行。
class AboutPage : public QWidget {
    Q_OBJECT
public:
    explicit AboutPage(QWidget* parent = nullptr);

private:
    void InitUi();
    QWidget* CreateHeader();
    QWidget* CreateInfoCard();
    QWidget* CreateCommandLineCard();
};

#endif  // QWIDGET_NEW_UI_PAGES_ABOUT_PAGE_H_
