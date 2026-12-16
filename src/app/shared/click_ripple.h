#ifndef QWIDGET_NEW_UI_SHARED_CLICK_RIPPLE_H_
#define QWIDGET_NEW_UI_SHARED_CLICK_RIPPLE_H_

#include <QElapsedTimer>
#include <QPointer>
#include <QVector>
#include <QWidget>

class QEvent;
class QTimer;

// 外部驱动点击的可视化：在事件落点上画一圈黄色涟漪。
//
// funq 的点击是 qApp->postEvent 投递的普通 QMouseEvent，事件里带 globalPos，
// 所以应用侧装一个应用级事件过滤器就能看见，不需要给 funq 打补丁。
// 只对 spontaneous() 为假的事件出圈：真人点在窗口系统里来，不该满屏涟漪。
//
// 载体是独立无边框顶层窗口，不依附于主窗口：点击落在对话框上时，浮层会换到
// 该对话框的宿主窗口并置顶，盖住模态/非模态对话框；点击穿透不抢焦点。
class ClickRipple : public QWidget {
    Q_OBJECT
    // funq 探针据此等待点击反馈结束：开关关闭时不等待，活动数为 0 表示涟漪已结束
    Q_PROPERTY(bool rippleEnabled READ RippleEnabled)
    Q_PROPERTY(int activeCount READ ActiveCount)

public:
    // 启动时调用一次；重复调用返回同一份
    static ClickRipple* Install();

    static bool IsEnabled();
    static void SetEnabled(bool enabled);
    bool RippleEnabled() const;
    int ActiveCount() const;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    explicit ClickRipple(QWidget* parent = nullptr);

    void AddRipple(const QPoint& local_position);
    void Tick();
    void ClearRipples();
    void RetargetHost(QWidget* window);
    void SyncHostGeometry();
    void RaiseOverHost();
    void HandleHostEvent(QEvent* event);

    struct Ripple {
        QPoint position;
        qint64 start_ms = 0;
    };

    QTimer* tick_ = nullptr;
    QElapsedTimer clock_;
    // 用来识别"真人点击沿父链传播出来的副本"，见 eventFilter
    QElapsedTimer spontaneous_clock_;
    QPoint last_spontaneous_pos_;
    QVector<Ripple> ripples_;
    // 当前浮层跟随的顶层宿主窗口（主窗口或对话框）
    QPointer<QWidget> host_;
};

#endif  // QWIDGET_NEW_UI_SHARED_CLICK_RIPPLE_H_
