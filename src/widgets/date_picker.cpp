#include "widgets/date_picker.h"

#include "theme/svg_icon.h"
#include "theme/theme_style.h"
#include "widgets/picker_panel.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QPushButton>
#include <QStringList>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVariant>

namespace {

QStringList MonthItems() {
    QStringList items;
    for (int month = 1; month <= 12; ++month) {
        items.append(QStringLiteral("%1月").arg(month));
    }
    return items;
}

QStringList DayItems(int year, int month) {
    const int days = QDate(year, month, 1).daysInMonth();
    QStringList items;
    items.reserve(qMax(1, days));
    for (int day = 1; day <= days; ++day) {
        items.append(QStringLiteral("%1日").arg(day));
    }
    return items;
}

QStringList YearItems() {
    QStringList items;
    for (int year = 1900; year <= 2100; ++year) {
        items.append(QStringLiteral("%1年").arg(year));
    }
    return items;
}

int ParseNumber(const QString& text) {
    QString digits;
    for (const QChar ch : text) {
        if (ch.isDigit()) {
            digits.append(ch);
        }
    }
    return digits.toInt();
}

}  // namespace

DatePicker::DatePicker(QWidget* parent, Format format) : QFrame(parent), format_(format) {
    InitUi();
    InitSignals();
}

void DatePicker::InitUi() {
    setObjectName(QStringLiteral("date-picker"));
    setProperty("datePicker", true);
    setCursor(Qt::PointingHandCursor);
    setMinimumHeight(36);
    layout_ = new QHBoxLayout(this);
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(0);

    const auto make_button = [this](const QString& object_name) {
        auto* button = new QPushButton(this);
        button->setObjectName(object_name);
        button->setFlat(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setFocusPolicy(Qt::StrongFocus);
        button->setProperty("pickerButton", true);
        button->setMinimumHeight(34);
        return button;
    };
    month_button_ = make_button(QStringLiteral("date-picker-month"));
    day_button_ = make_button(QStringLiteral("date-picker-day"));
    year_button_ = make_button(QStringLiteral("date-picker-year"));
    RebuildButtons();
    UpdateDisplay();
}

void DatePicker::InitSignals() {
    for (QPushButton* button : {month_button_, day_button_, year_button_}) {
        connect(button, &QPushButton::clicked, this, &DatePicker::OpenPanel);
    }
}

void DatePicker::RebuildButtons() {
    while (QLayoutItem* item = layout_->takeAt(0)) {
        delete item;
    }
    QVector<QPushButton*> order;
    if (format_ == Format::kYearMonthDay) {
        order = {year_button_, month_button_, day_button_};
    } else {
        order = {month_button_, day_button_, year_button_};
    }
    for (int i = 0; i < order.size(); ++i) {
        layout_->addWidget(order.at(i), 1);
        order.at(i)->setProperty("hasBorder", i + 1 < order.size());
        order.at(i)->style()->unpolish(order.at(i));
        order.at(i)->style()->polish(order.at(i));
    }
    month_column_ = format_ == Format::kYearMonthDay ? 1 : 0;
    day_column_ = format_ == Format::kYearMonthDay ? 2 : 1;
    year_column_ = format_ == Format::kYearMonthDay ? 0 : 2;
}

void DatePicker::ApplyButtonProperty(QPushButton* button, const char* name, bool value) {
    if (button == nullptr || button->property(name).toBool() == value) {
        return;
    }
    button->setProperty(name, value);
    button->style()->unpolish(button);
    button->style()->polish(button);
}

void DatePicker::UpdateDisplay() {
    const bool valid = date_.isValid();
    month_button_->setText(valid ? QStringLiteral("%1月").arg(date_.month()) : QStringLiteral("月"));
    day_button_->setText(valid ? QStringLiteral("%1日").arg(date_.day()) : QStringLiteral("日"));
    year_button_->setText(valid ? QStringLiteral("%1年").arg(date_.year()) : QStringLiteral("年"));
    for (QPushButton* button : {month_button_, day_button_, year_button_}) {
        ApplyButtonProperty(button, "hasValue", valid);
    }
}

QDate DatePicker::Date() const {
    return date_;
}

void DatePicker::SetDate(const QDate& date) {
    if (!date.isValid() || date_ == date) {
        return;
    }
    date_ = date;
    UpdateDisplay();
    emit DateChanged(date_);
}

void DatePicker::Reset() {
    if (!date_.isValid()) {
        return;
    }
    const QDate previous = date_;
    date_ = QDate();
    UpdateDisplay();
    emit DateChanged(date_);
    Q_UNUSED(previous)
}

DatePicker::Format DatePicker::GetFormat() const {
    return format_;
}

void DatePicker::SetFormat(Format format) {
    if (format_ == format) {
        return;
    }
    format_ = format;
    RebuildButtons();
}

QString DatePicker::FormatName() const {
    return format_ == Format::kYearMonthDay ? QStringLiteral("ymd") : QStringLiteral("mdy");
}

void DatePicker::SetFormatName(const QString& name) {
    SetFormat(name == QLatin1String("ymd") ? Format::kYearMonthDay : Format::kMonthDayYear);
}

QString DatePicker::DateText() const {
    return date_.isValid() ? date_.toString(Qt::ISODate) : QString();
}

void DatePicker::SetDateText(const QString& iso) {
    if (iso.trimmed().isEmpty()) {
        Reset();
        return;
    }
    const QDate parsed = QDate::fromString(iso.trimmed(), Qt::ISODate);
    if (parsed.isValid()) {
        SetDate(parsed);
    }
}

bool DatePicker::IsResetEnabled() const {
    return reset_enabled_;
}

void DatePicker::SetResetEnabled(bool enabled) {
    reset_enabled_ = enabled;
    if (panel_ != nullptr) {
        panel_->SetResetEnabled(enabled);
    }
}

void DatePicker::OpenPanel() {
    ClosePanel();
    auto* panel = new PickerPanel(window());
    panel->setAttribute(Qt::WA_DeleteOnClose);
    panel->SetResetEnabled(reset_enabled_);
    panel_ = panel;

    if (format_ == Format::kYearMonthDay) {
        panel->AddColumn(YearItems(), 82);
        panel->AddColumn(MonthItems(), 78);
        panel->AddColumn(DayItems(QDate::currentDate().year(), QDate::currentDate().month()), 74);
    } else {
        panel->AddColumn(MonthItems(), 78);
        panel->AddColumn(DayItems(QDate::currentDate().year(), QDate::currentDate().month()), 74);
        panel->AddColumn(YearItems(), 82);
    }

    const QDate shown = date_.isValid() ? date_ : QDate::currentDate();
    panel->SetColumnValue(year_column_, QStringLiteral("%1年").arg(shown.year()));
    panel->SetColumnValue(month_column_, QStringLiteral("%1月").arg(shown.month()));
    // 先用选中年月的天数刷新日列，再定位到具体日期
    RefreshPanelDayColumn();
    panel->SetColumnValue(day_column_, QStringLiteral("%1日").arg(shown.day()));

    connect(panel, &PickerPanel::ColumnValueChanged, this, [this](int index, const QString&) {
        if (index != day_column_) {
            RefreshPanelDayColumn();
        }
    });
    connect(panel, &PickerPanel::Confirmed, this, [this](const QStringList& values) {
        if (values.size() <= qMax(year_column_, qMax(month_column_, day_column_))) {
            return;
        }
        const int year = ParseNumber(values.at(year_column_));
        const int month = ParseNumber(values.at(month_column_));
        const int day = ParseNumber(values.at(day_column_));
        const QDate picked(year, month, day);
        if (picked.isValid()) {
            SetDate(picked);
        }
    });
    connect(panel, &PickerPanel::Resetted, this, [this]() { Reset(); });

    panel->Exec(mapToGlobal(QPoint(width() / 2, height())));
}

void DatePicker::ClosePanel() {
    if (panel_ != nullptr) {
        panel_->close();
        panel_->deleteLater();
        panel_ = nullptr;
    }
}

void DatePicker::RefreshPanelDayColumn() {
    if (panel_ == nullptr) {
        return;
    }
    const int year = ParseNumber(panel_->ColumnValue(year_column_));
    const int month = ParseNumber(panel_->ColumnValue(month_column_));
    if (year > 0 && month > 0) {
        panel_->SetColumnItems(day_column_, DayItems(year, month));
    }
}

void DatePicker::changeEvent(QEvent* event) {
    const QEvent::Type type = event->type();
    if (type == QEvent::PaletteChange || type == QEvent::ApplicationPaletteChange) {
        UpdateDisplay();
    }
    QFrame::changeEvent(event);
}
