#ifndef QWIDGET_NEW_UI_SHARED_PROGRESS_BASE_H_
#define QWIDGET_NEW_UI_SHARED_PROGRESS_BASE_H_

#include "qt_self_dev_kit_export.h"

#include <QWidget>

class QHideEvent;
class QShowEvent;
class QTimer;

// 自绘进度条控件的公共基类：提供 value / minimum / maximum / textVisible
// 以及归一化进度 Ratio()；定时器只在控件可见且 IsAnimated() 为真时运行，
// 子类实现 Tick() 推进自己的相位即可。
// 忙碌态沿用 QProgressBar 的约定：minimum 与 maximum 同为 0（SetRange(0, 0)）。
class QT_SELF_DEV_KIT_API ProgressBase : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int value READ Value WRITE SetValue NOTIFY ValueChanged)
    Q_PROPERTY(int minimum READ Minimum WRITE SetMinimum)
    Q_PROPERTY(int maximum READ Maximum WRITE SetMaximum)
    Q_PROPERTY(bool textVisible READ TextVisible WRITE SetTextVisible)
    Q_PROPERTY(bool busy READ IsBusy)
public:
    explicit ProgressBase(QWidget* parent = nullptr);
    ~ProgressBase() override;

    int Value() const { return value_; }
    int Minimum() const { return minimum_; }
    int Maximum() const { return maximum_; }
    bool TextVisible() const { return text_visible_; }

    // 归一化进度：0.0 ~ 1.0
    qreal Ratio() const;

    // 忙碌态：minimum 与 maximum 同为 0
    bool IsBusy() const { return minimum_ == 0 && maximum_ == 0; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

    void SetValue(int value);
    void SetMinimum(int minimum);
    void SetMaximum(int maximum);
    void SetRange(int minimum, int maximum);
    void SetTextVisible(bool visible);

signals:
    void ValueChanged(int value);

protected:
    // 返回 true 时基类启动逐帧定时器驱动本控件
    virtual bool IsAnimated() const { return false; }
    // 每帧调用一次，子类在此推进自己的相位
    virtual void Tick() {}

    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void changeEvent(QEvent* event) override;

    int value_ = 0;
    int minimum_ = 0;
    int maximum_ = 100;
    bool text_visible_ = true;

private:
    void UpdateTimerState();

    QTimer* timer_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_SHARED_PROGRESS_BASE_H_
