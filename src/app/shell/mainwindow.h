#ifndef QWIDGET_NEW_UI_MAINWINDOW_H_
#define QWIDGET_NEW_UI_MAINWINDOW_H_

#include "mainwindow_base.h"

#include <QHash>
#include <QIcon>
#include <QString>
#include <QVector>
#include <functional>

// 本应用的窗口：首页常驻，其余页面由首页卡片按需创建，标签上的叉可以关掉。
// 做业务时照这个写法派生 MainWindowBase 即可
class MainWindow : public MainWindowBase {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private:
    // 一个可打开的页面：id 给首页卡片用，create 负责真正构造
    struct PageSpec {
        QString id;
        QString title;
        QString description;
        QIcon icon;
        std::function<QWidget*()> create;
    };

    void OpenPage(const QString& id);

    QVector<PageSpec> specs_;
    QHash<QString, QWidget*> open_pages_;
};

#endif  // QWIDGET_NEW_UI_MAINWINDOW_H_
