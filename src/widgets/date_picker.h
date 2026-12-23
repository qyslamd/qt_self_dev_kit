#ifndef QWIDGET_NEW_UI_SHARED_DATE_PICKER_H_
#define QWIDGET_NEW_UI_SHARED_DATE_PICKER_H_

#include "qt_self_dev_kit_export.h"

#include <QDate>
#include <QFrame>
#include <QPointer>

class QHBoxLayout;
class QPushButton;
class PickerPanel;

// 日期选择器：年/月/日三段平铺按钮，点击弹出滚轮面板。
// 未选值时显示占位文案；dateText 用 ISO 格式（yyyy-MM-dd）方便配置与探针读写。
class QT_SELF_DEV_KIT_API DatePicker : public QFrame {
    Q_OBJECT
    Q_PROPERTY(QString dateText READ DateText WRITE SetDateText NOTIFY DateChanged)
    Q_PROPERTY(QString dateFormat READ FormatName WRITE SetFormatName)
    Q_PROPERTY(bool resetEnabled READ IsResetEnabled WRITE SetResetEnabled)
public:
    enum class Format {
        kMonthDayYear = 0,
        kYearMonthDay = 1,
    };

    explicit DatePicker(QWidget* parent = nullptr, Format format = Format::kMonthDayYear);

    QDate Date() const;
    void SetDate(const QDate& date);
    void Reset();

    Format GetFormat() const;
    void SetFormat(Format format);
    QString FormatName() const;
    void SetFormatName(const QString& name);

    QString DateText() const;
    void SetDateText(const QString& iso);

    bool IsResetEnabled() const;
    void SetResetEnabled(bool enabled);

    Q_INVOKABLE void OpenPanel();
    Q_INVOKABLE void ClosePanel();

signals:
    void DateChanged(const QDate& date);

protected:
    void changeEvent(QEvent* event) override;

private:
    void InitUi();
    void InitSignals();
    void RebuildButtons();
    void UpdateDisplay();
    void RefreshPanelDayColumn();
    void ApplyButtonProperty(QPushButton* button, const char* name, bool value);

    Format format_ = Format::kMonthDayYear;
    QDate date_;
    bool reset_enabled_ = false;
    QHBoxLayout* layout_ = nullptr;
    QPushButton* month_button_ = nullptr;
    QPushButton* day_button_ = nullptr;
    QPushButton* year_button_ = nullptr;
    QPointer<PickerPanel> panel_;
    int month_column_ = 0;
    int day_column_ = 1;
    int year_column_ = 2;
};

#endif  // QWIDGET_NEW_UI_SHARED_DATE_PICKER_H_
