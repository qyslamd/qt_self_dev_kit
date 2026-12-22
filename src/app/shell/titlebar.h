#ifndef QWIDGET_NEW_UI_TITLEBAR_H_
#define QWIDGET_NEW_UI_TITLEBAR_H_

#include <QColor>
#include <QFrame>
#include <QPoint>
#include <QString>

class QHBoxLayout;
class QLabel;
class QToolButton;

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
    // 系统菜单入口与右侧窗口按钮显隐：全屏时隐藏但保留标题栏和标签
    void SetSystemControlsVisible(bool visible);
    // 标题色取 palette 里与主色配对的反色（HighlightedText）：
    // 标题栏底色是主色，写死颜色在换主题/换强调色后会糊掉
    void RefreshTitleColor();
    // 左上角应用图标：宿主需要把它登记成可点击区域
    QWidget* icon_widget() const;

    // 标题栏左侧的工具按钮：切换标签布局
    QToolButton* layout_button() const { return layout_button_; }
    // 按当前标签位置换图标与提示
    void SetLayoutPosition(const QString& position);
    // 窗口毛玻璃开启时标题栏透明，文字/图标改用中性墨色
    void SetBackdropActive(bool active);

    QToolButton* pin_button() const { return pin_button_; }
    QToolButton* min_button() const { return min_button_; }
    QToolButton* max_button() const { return max_button_; }
    QToolButton* close_button() const { return close_button_; }

Q_SIGNALS:
    // 点击左上角应用图标：宿主用窗口代理弹原生系统菜单
    void SystemMenuRequested(const QPoint& global_pos);
    void LayoutToggleRequested();
    void PinRequested(bool pin);
    void MinimizeRequested();
    void MaximizeRequested(bool max);
    void CloseRequested();

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

private:
    QToolButton* CreateButton(const QString& object_name);
    QToolButton* CreateBarButton(const QString& object_name, const QString& tooltip);
    QColor TitleColor() const;
    void UpdateLayoutButtonIcon();

    QWidget* host_ = nullptr;
    QHBoxLayout* layout_ = nullptr;
    QHBoxLayout* extra_layout_ = nullptr;
    QLabel* icon_label_ = nullptr;
    QLabel* title_label_ = nullptr;
    QToolButton* layout_button_ = nullptr;
    QToolButton* pin_button_ = nullptr;
    QToolButton* min_button_ = nullptr;
    QToolButton* max_button_ = nullptr;
    QToolButton* close_button_ = nullptr;
    QString layout_position_;
};

#endif  // QWIDGET_NEW_UI_TITLEBAR_H_
