#ifndef QWIDGET_NEW_UI_MAINWINDOW_H_
#define QWIDGET_NEW_UI_MAINWINDOW_H_

#include "shell/mainwindow_base.h"
#include "util/window_size_tracker.h"

#include <QHash>
#include <QIcon>
#include <QSize>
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
    // 当前连着的 funq 客户端数：供测试断言连接事件与提示条切换
    Q_PROPERTY(int automationClientCount READ AutomationClientCount)
    // 控件拾取模式是否生效：供测试断言设置开关与运行时状态一致
    Q_PROPERTY(bool pickModeActive READ PickModeActive)
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    // 引导演示用：切到指定页面并返回页面实例（页面不存在就按工厂创建）；
    // id 为 "home" 时切回首页。目标控件都按 objectName 定位，不持有页面指针
    QWidget* EnsurePageForTour(const QString& id);
    void ShowLogsPage();

    // 设置页「窗口大小」预设：写配置并立即调整窗口
    void SetWindowSize(const QSize& size);
    int AutomationClientCount() const { return automation_client_count_; }
    bool PickModeActive() const;
    // funq 用：按宽高恢复窗口尺寸（自定义尺寸不在预设里时也能还原）
    Q_INVOKABLE QVariant ApplyWindowSize(const QVariant& params);

Q_SIGNALS:
    // 窗口被手动拖拽或按预设调整时发出，设置页据此同步「窗口大小」下拉
    void WindowSizeChanged(const QSize& size);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    // 一个可打开的页面：id 给首页卡片用，create 负责真正构造
    struct PageSpec {
        QString id;
        QString title;
        QString description;
        QIcon icon;
        std::function<QWidget*()> create;
        bool wrap_scroll = true;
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
    WindowSizeTracker window_size_tracker_;
    int automation_client_count_ = 0;
    // AddTestPages 的页名序列：重复调用也不会撞名
    int test_page_serial_ = 0;
};

#endif  // QWIDGET_NEW_UI_MAINWINDOW_H_
