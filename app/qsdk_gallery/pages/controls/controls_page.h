#ifndef QWIDGET_NEW_UI_PAGES_CONTROLS_CONTROLS_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_CONTROLS_CONTROLS_PAGE_H_

#include <QWidget>

class CalendarPicker;
class DatePicker;
class QLabel;
class QTimer;
class SmoothScrollDelegate;
class TimePicker;

// Fluent 控件演示页：进度条、日期时间选择器、图表与平滑滚动。
// 所有控件都在 shared/ 下独立可用，这里只做并排展示并用标签回显状态。
class ControlsPage : public QWidget {
    Q_OBJECT
    // 平滑滚动委托不是 QWidget，funq 走不到；页面代理它的参数方便探针读写
    Q_PROPERTY(
        int smoothScrollMode READ SmoothScrollModeIndex WRITE SetSmoothScrollModeIndex NOTIFY SmoothScrollChanged)
    Q_PROPERTY(int smoothScrollDurationMs READ SmoothScrollDurationMs WRITE SetSmoothScrollDurationMs NOTIFY
                   SmoothScrollChanged)
public:
    explicit ControlsPage(QWidget* parent = nullptr);

    int SmoothScrollModeIndex() const;
    void SetSmoothScrollModeIndex(int mode);
    int SmoothScrollDurationMs() const;
    void SetSmoothScrollDurationMs(int duration_ms);

signals:
    void SmoothScrollChanged();

protected:
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void InitUi();
    void InitSignals();
    QWidget* MakeProgressCard();
    QWidget* MakeDateTimeCard();
    QWidget* MakeChartCard();
    QWidget* MakeScrollCard();
    void UpdateDateTimeLabel();
    void OnRealtimeTick();

    SmoothScrollDelegate* smooth_scroll_ = nullptr;
    QTimer* realtime_timer_ = nullptr;
    DatePicker* date_picker_ = nullptr;
    TimePicker* time_picker_ = nullptr;
    CalendarPicker* calendar_picker_ = nullptr;
    QLabel* datetime_label_ = nullptr;
    qreal sample_phase_ = 0.0;
};

#endif  // QWIDGET_NEW_UI_PAGES_CONTROLS_CONTROLS_PAGE_H_
