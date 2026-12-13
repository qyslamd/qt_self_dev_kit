#ifndef QWIDGET_NEW_UI_MAINWINDOW_BASE_H_
#define QWIDGET_NEW_UI_MAINWINDOW_BASE_H_

#include <QIcon>
#include <QMainWindow>
#include <QString>
#include <QVariant>
#include <QVector>

class QFrame;
class QLabel;
class QPushButton;
class QStackedWidget;
class QTabBar;
class QToolButton;
class QVariantAnimation;
class TabScrollFrame;
class TitleBar;

namespace QWK {
class WidgetWindowAgent;
}

// 无边框主窗口基类：窗口代理、标题栏、标签页、侧栏抽屉与重启提示都由这里管，
// 业务只负责用 AddPage 登记页面、需要时往标题栏塞控件
class MainWindowBase : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindowBase(QWidget* parent = nullptr);
    ~MainWindowBase() override;

    // 业务页面：按调用顺序进标签条；page 交给本窗口管理
    void AddPage(const QString& title, QWidget* page, const QIcon& icon = QIcon());
    int PageCount() const;
    QWidget* PageAt(int index) const;
    int CurrentPage() const;
    void SetCurrentPage(int index);

    // 标题栏：扩展区里的控件会放行鼠标事件，可以直接放业务按钮
    void AddTitleBarWidget(QWidget* widget);
    void SetTitleVisible(bool visible);

    // 标签条与页面栈：确需自定义时再动，常规扩展走 AddPage 即可
    QTabBar* TabBar() const;
    // 外部驱动（演示脚本）用：第 index 个标签在标签条里的矩形，标签条局部坐标
    Q_INVOKABLE QVariant TabRect(const QVariant& index) const;
    QStackedWidget* PageStack() const;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;

    // 重建标签条与布局（标签位置切换时自动调用），页面本身不重建
    void RebuildUi();

private:
    struct PageEntry {
        QString title;
        QIcon icon;
        QWidget* widget = nullptr;
        // 页面外面套的滚动容器：页面最小高度不再撑住整个窗口
        QWidget* scroll = nullptr;
    };

    void InstallWindowAgent();
    void BuildUi();
    void BuildRestartBar(QWidget* central);
    void LayoutRestartBar();
    void ShowRestartBar();
    void PerformRestart();
    void LayoutSidePanel();
    void AnimateSidePanel(int target_width);
    void ToggleTabPosition();
    void ToggleSidePanel();
    // 显式传标签条：重建期间成员 tabs_ 还指着旧对象/为空，不能依赖它
    void UpdateTabIcons(QTabBar* bar = nullptr);
    // 内容区顶部的调试提示条：服务端开着 / 已被外部接管
    void UpdateFunqNotice();
    // 按当前配置重套样式表，并刷新依赖配色的位图
    void ApplyAppearance();

    QWK::WidgetWindowAgent* window_agent_ = nullptr;
    TitleBar* title_bar_ = nullptr;
    QWidget* central_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    QTabBar* tabs_ = nullptr;
    TabScrollFrame* tab_scroll_ = nullptr;
    QLabel* funq_notice_ = nullptr;
    int automation_client_count_ = 0;
    QVector<PageEntry> pages_;
    int current_page_ = 0;
    QWidget* side_panel_ = nullptr;
    QWidget* side_spacer_ = nullptr;
    QVariantAnimation* side_animation_ = nullptr;
    bool side_pinned_ = true;
    // 动画期间是否让布局占位跟着面板走：固定展开/收起时跟，悬停抽屉时不跟
    bool side_reserving_ = false;
    QFrame* restart_bar_ = nullptr;
    QPushButton* restart_now_button_ = nullptr;
    QPushButton* restart_later_button_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_MAINWINDOW_BASE_H_
