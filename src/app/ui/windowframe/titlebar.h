#ifndef QWIDGET_NEW_UI_TITLEBAR_H_
#define QWIDGET_NEW_UI_TITLEBAR_H_

#include <QFrame>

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
    // 标题文字显隐与左侧留白（竖标签模式下给悬在标题栏上的侧栏让位）
    void SetTitleVisible(bool visible);
    void SetLeadingInset(int inset);

    QWK::WindowButton* pin_button() const { return pin_button_; }
    QWK::WindowButton* min_button() const { return min_button_; }
    QWK::WindowButton* max_button() const { return max_button_; }
    QWK::WindowButton* close_button() const { return close_button_; }

Q_SIGNALS:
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
    QLabel* title_label_ = nullptr;
    QWK::WindowButton* pin_button_ = nullptr;
    QWK::WindowButton* min_button_ = nullptr;
    QWK::WindowButton* max_button_ = nullptr;
    QWK::WindowButton* close_button_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_TITLEBAR_H_
