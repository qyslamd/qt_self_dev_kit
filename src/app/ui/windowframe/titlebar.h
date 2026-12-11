#ifndef QWIDGET_NEW_UI_TITLEBAR_H_
#define QWIDGET_NEW_UI_TITLEBAR_H_

#include <QFrame>
#include <QPoint>

class QHBoxLayout;
class QLabel;

namespace QWK {
class WindowButton;
}

// 自绘标题栏：左边标题，中间是给业务控件预留的扩展区，右边是系统按钮。
// 扩展区的控件必须经 MainWindow::AddTitleBarWidget() 加入，否则会被标题栏的
// 拖动区域吞掉鼠标事件。
class TitleBar : public QFrame {
    Q_OBJECT
public:
    explicit TitleBar(QWidget* host, QWidget* parent = nullptr);
    ~TitleBar() override;

    void AddExtraWidget(QWidget* widget);
    // 标题文字显隐（水平标签模式下由标签条取代标题文字）
    void SetTitleVisible(bool visible);
    // 左上角应用图标：宿主需要把它登记成可点击区域
    QWidget* icon_widget() const;

    QWK::WindowButton* pin_button() const { return pin_button_; }
    QWK::WindowButton* min_button() const { return min_button_; }
    QWK::WindowButton* max_button() const { return max_button_; }
    QWK::WindowButton* close_button() const { return close_button_; }

Q_SIGNALS:
    // 点击左上角应用图标：宿主用窗口代理弹原生系统菜单
    void SystemMenuRequested(const QPoint& global_pos);
    void PinRequested(bool pin);
    void MinimizeRequested();
    void MaximizeRequested(bool max);
    void CloseRequested();

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

private:
    QWK::WindowButton* CreateButton(const QString& object_name);

    QWidget* host_ = nullptr;
    QHBoxLayout* layout_ = nullptr;
    QHBoxLayout* extra_layout_ = nullptr;
    QLabel* icon_label_ = nullptr;
    QLabel* title_label_ = nullptr;
    QWK::WindowButton* pin_button_ = nullptr;
    QWK::WindowButton* min_button_ = nullptr;
    QWK::WindowButton* max_button_ = nullptr;
    QWK::WindowButton* close_button_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_TITLEBAR_H_
