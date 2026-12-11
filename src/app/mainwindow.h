#ifndef QWIDGET_NEW_UI_MAINWINDOW_H_
#define QWIDGET_NEW_UI_MAINWINDOW_H_

#include <QMainWindow>

class QFrame;
class QPushButton;
class QStackedWidget;
class QTabBar;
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

private:
    void InstallWindowAgent();
    void BuildUi();
    void RebuildUi();
    void BuildRestartBar(QWidget* central);
    void LayoutRestartBar();
    void ShowRestartBar();
    void PerformRestart();

    QWK::WidgetWindowAgent* window_agent_ = nullptr;
    TitleBar* title_bar_ = nullptr;
    QWidget* central_ = nullptr;
    QTabBar* tabs_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    int current_page_ = 0;
    QFrame* restart_bar_ = nullptr;
    QPushButton* restart_now_button_ = nullptr;
    QPushButton* restart_later_button_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_MAINWINDOW_H_
