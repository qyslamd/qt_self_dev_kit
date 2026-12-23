#ifndef QWIDGET_NEW_UI_SHARED_TOOLTIP_BUBBLE_H_
#define QWIDGET_NEW_UI_SHARED_TOOLTIP_BUBBLE_H_

#include "qt_self_dev_kit_export.h"

#include <QRect>
#include <QScopedPointer>
#include <QString>
#include <QWidget>

class TooltipBubblePrivate;

// 自绘提示气泡：圆角块 + 一枚指向锚点的平滑尾巴，带细边框与柔和投影。
//
// 文案仍然来自控件的 setToolTip()：在应用级事件过滤器里拦下 QEvent::ToolTip，
// 读到文本就自己画、并把原生提示吃掉。配置关掉时什么都不拦，回退到 Qt 默认。
//
// 做成单实例：同一时刻只该有一个气泡，换锚点就原地更新。
class QT_SELF_DEV_KIT_API TooltipBubble : public QWidget {
    Q_OBJECT
    // 当前显示的文字：外部工具（funq）用它断言气泡内容
    Q_PROPERTY(QString text READ Text)
public:
    // 在 qApp 上装一次事件过滤器；重复调用无副作用
    static void Install();

    ~TooltipBubble() override;

    QString Text() const;

    // funq 用：向指定 objectName 的控件投递真实 ToolTip 事件，走完整拦截/回退路径
    Q_INVOKABLE QVariant TriggerFor(const QVariant& target_name);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    TooltipBubble();

    static TooltipBubble* Instance();

    // anchor_rect 为空时整块控件作为锚点；QTabBar 这类按子区域出提示的控件传标签矩形
    void ShowFor(QWidget* anchor, const QString& text, const QRect& anchor_rect = QRect());
    void HideBubble();
    TooltipBubblePrivate* d_func() const;

    QScopedPointer<TooltipBubblePrivate> d_ptr;
};

#endif  // QWIDGET_NEW_UI_SHARED_TOOLTIP_BUBBLE_H_
