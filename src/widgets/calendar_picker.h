#ifndef QWIDGET_NEW_UI_SHARED_CALENDAR_PICKER_H_
#define QWIDGET_NEW_UI_SHARED_CALENDAR_PICKER_H_

#include "qt_self_dev_kit_export.h"

#include <QDate>
#include <QFrame>
#include <QLocale>
#include <QPointer>
#include <QPushButton>

class QGridLayout;
class QLabel;
class QStackedWidget;
class Md3IconButton;
class QVBoxLayout;

// 日历面板：日 / 月 / 年三级视图，点标题逐级切换，上下箭头或滚轮翻页。
// 没有用 QCalendarWidget，因为它的选中态、圆角按钮和 Fuw 风格布局都没法用 QSS 精确控制。
class QT_SELF_DEV_KIT_API CalendarView : public QFrame {
    Q_OBJECT
    Q_PROPERTY(QString dateText READ DateText WRITE SetDateText NOTIFY DateChanged)
    Q_PROPERTY(bool resetEnabled READ IsResetEnabled WRITE SetResetEnabled)
public:
    explicit CalendarView(QWidget* parent = nullptr, bool popup = true);

    QDate Date() const;
    void SetDate(const QDate& date);
    void Reset();
    QString DateText() const;
    void SetDateText(const QString& iso);

    bool IsResetEnabled() const;
    void SetResetEnabled(bool enabled);

    void Exec(const QPoint& global_anchor);
    Q_INVOKABLE void ScrollUp();
    Q_INVOKABLE void ScrollDown();
    Q_INVOKABLE void ShowMonthView();
    Q_INVOKABLE void ShowYearView();

signals:
    void DateChanged(const QDate& date);
    void Resetted();

protected:
    void wheelEvent(QWheelEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    enum class ViewMode {
        kDay,
        kMonth,
        kYear,
    };

    void InitUi();
    void InitSignals();
    void BuildDayPage();
    void BuildMonthPage();
    void BuildYearPage();
    QPushButton* MakeGridButton(QWidget* parent, const QString& object_name);
    Md3IconButton* MakeNavButton(const QString& object_name, const QString& icon_path, const QString& tooltip);
    void Refresh();
    void RefreshDayPage();
    void RefreshMonthPage();
    void RefreshYearPage();
    void UpdateTitle();
    void SwitchToDayView();
    void SwitchToMonthView();
    void SwitchToYearView();
    void SelectDay(const QDate& date);
    void SelectMonth(int month);
    void SelectYear(int year);
    void SetButtonFlag(QPushButton* button, const char* name, bool value);
    QPoint ClampedPosition(const QPoint& anchor) const;

    QLocale locale_;
    QDate date_;
    QDate display_month_;
    QDate month_page_date_;
    int year_page_start_ = 0;
    ViewMode view_mode_ = ViewMode::kDay;
    bool popup_ = true;
    bool reset_enabled_ = false;

    QVBoxLayout* outer_layout_ = nullptr;
    QFrame* panel_ = nullptr;
    QPushButton* title_button_ = nullptr;
    Md3IconButton* reset_button_ = nullptr;
    Md3IconButton* up_button_ = nullptr;
    Md3IconButton* down_button_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    QWidget* day_page_ = nullptr;
    QWidget* month_page_ = nullptr;
    QWidget* year_page_ = nullptr;
    QPushButton* day_buttons_[42] = {};
    QPushButton* month_buttons_[12] = {};
    QPushButton* year_buttons_[12] = {};
};

// 日历选择按钮：显示已选日期，点击弹出 CalendarView
class QT_SELF_DEV_KIT_API CalendarPicker : public QPushButton {
    Q_OBJECT
    Q_PROPERTY(QString dateText READ DateText WRITE SetDateText NOTIFY DateChanged)
    Q_PROPERTY(bool resetEnabled READ IsResetEnabled WRITE SetResetEnabled)
public:
    explicit CalendarPicker(QWidget* parent = nullptr);

    QDate Date() const;
    void SetDate(const QDate& date);
    void Reset();
    QString DateText() const;
    void SetDateText(const QString& iso);

    QString DateFormat() const;
    void SetDateFormat(const QString& format);
    bool IsResetEnabled() const;
    void SetResetEnabled(bool enabled);

    Q_INVOKABLE void OpenPopup();

signals:
    void DateChanged(const QDate& date);

protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void InitUi();
    void InitSignals();
    void ShowCalendarPopup();
    void UpdateDateDisplay();
    void SetHasDateProperty(bool has_date);

    QDate date_;
    QString date_format_ = QStringLiteral("yyyy-MM-dd");
    bool reset_enabled_ = false;
    QPointer<CalendarView> popup_;
};

#endif  // QWIDGET_NEW_UI_SHARED_CALENDAR_PICKER_H_
