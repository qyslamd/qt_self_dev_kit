#ifndef QWIDGET_NEW_UI_SHARED_CLICK_RIPPLE_H_
#define QWIDGET_NEW_UI_SHARED_CLICK_RIPPLE_H_

#include <QElapsedTimer>
#include <QVector>
#include <QWidget>

class QTimer;

// 外部驱动点击的可视化：在事件落点上画一圈黄色涟漪。
//
// funq 的点击是 qApp->postEvent 投递的普通 QMouseEvent，事件里带 globalPos，
// 所以应用侧装一个事件过滤器就能看见，不需要给 funq 打补丁。
// 只对 spontaneous() 为假的事件出圈：真人点在窗口系统里来，不该满屏涟漪。
//
// 载体是宿主窗口里的一个透明子控件，不新建顶层窗口：点击都发生在窗口内部，
// 跟着窗口走、不抢焦点、不进 Alt+Tab。
class ClickRipple : public QWidget {
    Q_OBJECT
public:
    // 在宿主窗口上装一层，并挂应用级事件过滤器；重复调用返回同一份
    static ClickRipple* Install(QWidget* host);

    static bool IsEnabled();
    static void SetEnabled(bool enabled);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    explicit ClickRipple(QWidget* host);

    void AddRipple(const QPoint& local_position);
    void Tick();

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
};

#endif  // QWIDGET_NEW_UI_SHARED_CLICK_RIPPLE_H_
