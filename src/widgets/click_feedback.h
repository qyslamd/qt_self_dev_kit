#ifndef QWIDGET_NEW_UI_SHARED_CLICK_RIPPLE_H_
#define QWIDGET_NEW_UI_SHARED_CLICK_RIPPLE_H_

#include "qt_self_dev_kit_export.h"

#include <QPoint>
#include <QPointer>
#include <QVector>
#include <QWidget>

class QEvent;

// 外部驱动点击的可视化：在点击坐标上闪一帧实心圆圈。
//
// 触发入口是 ClickFeedback::Show()：funq 服务端在投递模拟鼠标事件前
// 通过点击反馈钩子调用它，这里先把圆圈画出来并保持一小段时间，然后隐藏并返回，
// 服务端再投递点击，保证视觉上先有反馈再发生控件动作。真人点击不走这里。
//
// 载体是独立无边框顶层窗口，不依附于主窗口：点击落在对话框上时，浮层会换到
// 该对话框的宿主窗口并置顶，盖住模态/非模态对话框；点击穿透不抢焦点。
class QT_SELF_DEV_KIT_API ClickFeedback : public QWidget {
    Q_OBJECT
    // funq 探针据此观察反馈状态：活动数为 0 表示当前没有正在显示的圆圈
    Q_PROPERTY(bool feedbackEnabled READ FeedbackEnabled)
    Q_PROPERTY(int activeCount READ ActiveCount)
    // 点击命令在服务端已经等圆圈显示完才返回，客户端不需要再补一次等待
    Q_PROPERTY(bool preClickWait READ PreClickWait)

public:
    // 由 funq_embed::Server::Start() 自动安装；也可手动调用（测试/自定义接入），
    // 重复调用返回同一份。默认固定启用；仅当环境变量
    // QSDK_CLICK_FEEDBACK=0/false/off 时关闭（给追求测试速度的开发者用）
    static ClickFeedback* Install();
    // 在目标控件所在顶层窗口的 global_pos 处显示实心圆圈，保持一小段时间后隐藏并返回
    static void Show(QWidget* target, const QPoint& global_pos);

    static bool IsEnabled();
    bool FeedbackEnabled() const;
    int ActiveCount() const;
    bool PreClickWait() const;

signals:
    void firstFramePainted();
    void feedbackFinished();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    explicit ClickFeedback(QWidget* parent = nullptr);

    void AddFeedback(const QPoint& local_position);
    void ClearFeedback();
    void RetargetHost(QWidget* window);
    void SyncHostGeometry();
    void RaiseOverHost();
    void HandleHostEvent(QEvent* event);

    struct Feedback {
        QPoint position;
        bool painted = false;
    };

    QVector<Feedback> feedbacks_;
    // 当前浮层跟随的顶层宿主窗口（主窗口或对话框）
    QPointer<QWidget> host_;
};

#endif  // QWIDGET_NEW_UI_SHARED_CLICK_RIPPLE_H_
