#ifndef QWIDGET_NEW_UI_TITLEBAR_H_
#define QWIDGET_NEW_UI_TITLEBAR_H_

#include <QFrame>
#include <QPoint>

class QHBoxLayout;
class QLabel;
class QToolButton;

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
    // 标题文字显隐（默认隐藏：左侧区域让给布局/侧栏按钮）
    void SetTitleVisible(bool visible);
    // 标题色取 palette 里与主色配对的反色（HighlightedText）：
    // 标题栏底色是主色，写死颜色在换主题/换强调色后会糊掉
    void RefreshTitleColor();
    // 左上角应用图标：宿主需要把它登记成可点击区域
    QWidget* icon_widget() const;

    // 标题栏左侧的两个工具按钮：切换标签布局、收起/展开侧栏
    QToolButton* layout_button() const { return layout_button_; }
    QToolButton* side_toggle_button() const { return side_button_; }
    // 按当前标签位置换图标与提示
    void SetLayoutAtLeft(bool at_left);
    // 侧栏按钮只在左侧标签模式下出现
    void SetSideToggleVisible(bool visible);
    // 侧栏固定收起/展开时换左右箭头
    void SetSideCollapsed(bool collapsed);

    QWK::WindowButton* pin_button() const { return pin_button_; }
    QWK::WindowButton* min_button() const { return min_button_; }
    QWK::WindowButton* max_button() const { return max_button_; }
    QWK::WindowButton* close_button() const { return close_button_; }

Q_SIGNALS:
    // 点击左上角应用图标：宿主用窗口代理弹原生系统菜单
    void SystemMenuRequested(const QPoint& global_pos);
    void LayoutToggleRequested();
    void SideToggleRequested();
    void PinRequested(bool pin);
    void MinimizeRequested();
    void MaximizeRequested(bool max);
    void CloseRequested();

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

private:
    QWK::WindowButton* CreateButton(const QString& object_name);
    QToolButton* CreateBarButton(const QString& object_name, const QString& tooltip);

    QWidget* host_ = nullptr;
    QHBoxLayout* layout_ = nullptr;
    QHBoxLayout* extra_layout_ = nullptr;
    QLabel* icon_label_ = nullptr;
    QLabel* title_label_ = nullptr;
    QToolButton* layout_button_ = nullptr;
    QToolButton* side_button_ = nullptr;
    QWK::WindowButton* pin_button_ = nullptr;
    QWK::WindowButton* min_button_ = nullptr;
    QWK::WindowButton* max_button_ = nullptr;
    QWK::WindowButton* close_button_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_TITLEBAR_H_
