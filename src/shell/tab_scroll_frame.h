#ifndef QWIDGET_NEW_UI_TAB_SCROLL_FRAME_H_
#define QWIDGET_NEW_UI_TAB_SCROLL_FRAME_H_

#include "qt_self_dev_kit_export.h"

#include <QColor>
#include <QFrame>
#include <QString>

class QTabBar;
class QToolButton;

// 给标签条套一层可滚动容器：两端按钮由本类提供，标签条自身不画滚动按钮。
// QTabBar 内建滚动按钮会和标签绘制区域打架，外层容器还能顺带固定按钮样式。
class QT_SELF_DEV_KIT_API TabScrollFrame : public QFrame {
    Q_OBJECT
public:
    explicit TabScrollFrame(Qt::Orientation orientation, QWidget* parent = nullptr);

    // 接管标签条：重设父控件并把可见区域交给容器滚动
    void SetTabBar(QTabBar* bar);
    QTabBar* TabBar() const;

    // 标签增删后调用：重算内容尺寸、滚动范围与箭头状态
    void Refresh();
    // 箭头图标染色；无效颜色表示保持原图（白色线稿）
    void SetIconTint(const QColor& color);

    // 标题栏只放行这些控件：可见的标签区域与两端箭头，其余空白仍可拖动窗口
    QWidget* HitTestArea() const;
    QToolButton* PrevButton() const;
    QToolButton* NextButton() const;

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void ApplyOffset();
    void UpdateButtons();
    void UpdateButtonIcons();
    void ScrollBy(int delta);
    void EnsureTabVisible(int index);
    int ViewLength() const;
    int ContentLength() const;
    int MaxOffset() const;

    Qt::Orientation orientation_;
    QWidget* view_ = nullptr;
    // 覆盖在可见标签上方的透明控件：只用于标题栏命中测试，不吃鼠标事件
    QWidget* hit_area_ = nullptr;
    QToolButton* prev_ = nullptr;
    QToolButton* next_ = nullptr;
    QTabBar* bar_ = nullptr;
    int offset_ = 0;
    QString prev_icon_path_;
    QString next_icon_path_;
    QColor icon_tint_;
};

#endif  // QWIDGET_NEW_UI_TAB_SCROLL_FRAME_H_
