#ifndef QWIDGET_NEW_UI_MAINWINDOW_H_
#define QWIDGET_NEW_UI_MAINWINDOW_H_

#include "mainwindow_base.h"

#include <QHash>
#include <QIcon>
#include <QString>
#include <QVector>
#include <functional>
#include <memory>

// 本应用的窗口：首页常驻，其余页面由首页卡片按需创建，标签上的叉可以关掉。
// 做业务时照这个写法派生 MainWindowBase 即可
class TourBridge;
class TourController;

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
    // funq 用：按页面 id 或标题开页（页面只能由应用层工厂构造），返回是否开了
    Q_INVOKABLE QVariant OpenPage(const QVariant& id);
    // 自动化测试用：批量造普通页面走 AddPage，返回它们的 objectName。
    // 用来验证标签条、关闭按钮在几十个标签下的行为，UI 上没有入口
    Q_INVOKABLE QVariant AddTestPages(const QVariant& count);
    // 调试服务的状态横幅：服务端开着/被控制时把横幅加进来，关掉就移除
    void UpdateFunqBanner();

    void InitUi();
    void InitHomePage();
    void InitFunqSignals();

    void InitSignals();

private:
    QVector<PageSpec> specs_;
    QHash<QString, QWidget*> open_pages_;
    TourController* tour_controller_ = nullptr;
    std::unique_ptr<TourBridge> tour_bridge_;
    int automation_client_count_ = 0;
    // AddTestPages 的页名序列：重复调用也不会撞名
    int test_page_serial_ = 0;
};

#endif  // QWIDGET_NEW_UI_MAINWINDOW_H_
