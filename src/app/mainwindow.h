#ifndef QWIDGET_NEW_UI_MAINWINDOW_H_
#define QWIDGET_NEW_UI_MAINWINDOW_H_

#include <QMainWindow>

class QFrame;
class QPushButton;
class QStackedWidget;
class QTabBar;
class QToolButton;
class QVariantAnimation;
class TitleBar;

namespace QWK {
class WidgetWindowAgent;
}

// 无边框主窗口：拖动/缩放/双击最大化由 QWindowKit 的原生窗口代理接管
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    // 把控件加进标题栏扩展区；内部同时放行鼠标事件，避免点击被标题栏拖动吞掉
    void AddTitleBarWidget(QWidget* widget);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    void InstallWindowAgent();
    void BuildUi();
    void RebuildUi();
    void BuildRestartBar(QWidget* central);
    void LayoutRestartBar();
    void ShowRestartBar();
    void PerformRestart();
    void LayoutSidePanel();
    void AnimateSidePanel(int target_width);

    QWK::WidgetWindowAgent* window_agent_ = nullptr;
    TitleBar* title_bar_ = nullptr;
    QWidget* central_ = nullptr;
    QTabBar* tabs_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    int current_page_ = 0;
    QWidget* side_panel_ = nullptr;
    QWidget* side_spacer_ = nullptr;
    QToolButton* side_toggle_ = nullptr;
    QVariantAnimation* side_animation_ = nullptr;
    bool side_pinned_ = true;
    // 动画期间是否让布局占位跟着面板走：固定展开/收起时跟，悬停抽屉时不跟
    bool side_reserving_ = false;
    QFrame* restart_bar_ = nullptr;
    QPushButton* restart_now_button_ = nullptr;
    QPushButton* restart_later_button_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_MAINWINDOW_H_
