#ifndef QWIDGET_NEW_UI_SHARED_TIME_PICKER_H_
#define QWIDGET_NEW_UI_SHARED_TIME_PICKER_H_

#include "qt_self_dev_kit_export.h"

#include <QFrame>
#include <QPointer>
#include <QTime>

class QHBoxLayout;
class QPushButton;
class PickerPanel;

// 时间选择器：时/分（可选秒与上午/下午）按钮，点击弹出滚轮面板。
// timeText 用 HH:mm:ss（24 小时制），方便配置与探针读写。
class QT_SELF_DEV_KIT_API TimePicker : public QFrame {
    Q_OBJECT
    Q_PROPERTY(QString timeText READ TimeText WRITE SetTimeText NOTIFY TimeChanged)
    Q_PROPERTY(bool showSeconds READ IsSecondVisible WRITE SetSecondVisible)
    Q_PROPERTY(bool amPmFormat READ IsAmPmFormat WRITE SetAmPmFormat)
    Q_PROPERTY(bool resetEnabled READ IsResetEnabled WRITE SetResetEnabled)
public:
    explicit TimePicker(QWidget* parent = nullptr, bool show_seconds = false, bool use_am_pm = false);

    QTime Time() const;
    void SetTime(const QTime& time);
    void Reset();

    QString TimeText() const;
    void SetTimeText(const QString& text);

    bool IsSecondVisible() const;
    void SetSecondVisible(bool visible);
    bool IsAmPmFormat() const;
    void SetAmPmFormat(bool enabled);
    bool IsResetEnabled() const;
    void SetResetEnabled(bool enabled);

    Q_INVOKABLE void OpenPanel();
    Q_INVOKABLE void ClosePanel();

signals:
    void TimeChanged(const QTime& time);

protected:
    void changeEvent(QEvent* event) override;

private:
    void InitUi();
    void InitSignals();
    void RebuildButtons();
    void UpdateDisplay();
    void ApplyButtonProperty(QPushButton* button, const char* name, bool value);

    QTime time_;
    bool show_seconds_ = false;
    bool am_pm_ = false;
    bool reset_enabled_ = false;
    QHBoxLayout* layout_ = nullptr;
    QPushButton* hour_button_ = nullptr;
    QPushButton* minute_button_ = nullptr;
    QPushButton* second_button_ = nullptr;
    QPushButton* period_button_ = nullptr;
    QPointer<PickerPanel> panel_;
    int hour_column_ = 0;
    int minute_column_ = 1;
    int second_column_ = 2;
    int period_column_ = 3;
};

#endif  // QWIDGET_NEW_UI_SHARED_TIME_PICKER_H_
