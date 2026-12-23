#include "widgets/time_picker.h"

#include "widgets/picker_panel.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QPushButton>
#include <QStringList>
#include <QStyle>
#include <QVariant>

namespace {

QStringList RangeItems(int first, int last, const QString& suffix = QString(), bool pad = true) {
    QStringList items;
    for (int value = first; value <= last; ++value) {
        const QString number = pad ? QStringLiteral("%1").arg(value, 2, 10, QLatin1Char('0')) : QString::number(value);
        items.append(number + suffix);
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

TimePicker::TimePicker(QWidget* parent, bool show_seconds, bool use_am_pm)
    : QFrame(parent), show_seconds_(show_seconds), am_pm_(use_am_pm) {
    InitUi();
    InitSignals();
}

void TimePicker::InitUi() {
    setObjectName(QStringLiteral("time-picker"));
    setProperty("timePicker", true);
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
        button->setProperty("pickerButton", true);
        button->setMinimumHeight(34);
        return button;
    };
    hour_button_ = make_button(QStringLiteral("time-picker-hour"));
    minute_button_ = make_button(QStringLiteral("time-picker-minute"));
    second_button_ = make_button(QStringLiteral("time-picker-second"));
    period_button_ = make_button(QStringLiteral("time-picker-period"));
    RebuildButtons();
    UpdateDisplay();
}

void TimePicker::InitSignals() {
    for (QPushButton* button : {hour_button_, minute_button_, second_button_, period_button_}) {
        connect(button, &QPushButton::clicked, this, &TimePicker::OpenPanel);
    }
}

void TimePicker::RebuildButtons() {
    while (QLayoutItem* item = layout_->takeAt(0)) {
        delete item;
    }
    QVector<QPushButton*> order = {hour_button_, minute_button_};
    if (show_seconds_) {
        order.append(second_button_);
    }
    if (am_pm_) {
        order.append(period_button_);
    }
    second_button_->setVisible(show_seconds_);
    period_button_->setVisible(am_pm_);
    for (int i = 0; i < order.size(); ++i) {
        layout_->addWidget(order.at(i), 1);
        order.at(i)->setProperty("hasBorder", i + 1 < order.size());
        order.at(i)->style()->unpolish(order.at(i));
        order.at(i)->style()->polish(order.at(i));
    }
}

void TimePicker::ApplyButtonProperty(QPushButton* button, const char* name, bool value) {
    if (button == nullptr || button->property(name).toBool() == value) {
        return;
    }
    button->setProperty(name, value);
    button->style()->unpolish(button);
    button->style()->polish(button);
}

void TimePicker::UpdateDisplay() {
    const bool valid = time_.isValid();
    if (am_pm_) {
        if (valid) {
            const int hour12 = time_.hour() % 12 == 0 ? 12 : time_.hour() % 12;
            hour_button_->setText(QStringLiteral("%1").arg(hour12, 2, 10, QLatin1Char('0')));
            period_button_->setText(time_.hour() < 12 ? QStringLiteral("上午") : QStringLiteral("下午"));
        } else {
            hour_button_->setText(QStringLiteral("时"));
            period_button_->setText(QStringLiteral("时段"));
        }
    } else {
        hour_button_->setText(valid ? QStringLiteral("%1").arg(time_.hour(), 2, 10, QLatin1Char('0'))
                                    : QStringLiteral("时"));
    }
    minute_button_->setText(valid ? QStringLiteral("%1").arg(time_.minute(), 2, 10, QLatin1Char('0'))
                                  : QStringLiteral("分"));
    second_button_->setText(valid ? QStringLiteral("%1").arg(time_.second(), 2, 10, QLatin1Char('0'))
                                  : QStringLiteral("秒"));
    for (QPushButton* button : {hour_button_, minute_button_, second_button_, period_button_}) {
        ApplyButtonProperty(button, "hasValue", valid);
    }
}

QTime TimePicker::Time() const {
    return time_;
}

void TimePicker::SetTime(const QTime& time) {
    if (!time.isValid() || time_ == time) {
        return;
    }
    time_ = time;
    UpdateDisplay();
    emit TimeChanged(time_);
}

void TimePicker::Reset() {
    if (!time_.isValid()) {
        return;
    }
    time_ = QTime();
    UpdateDisplay();
    emit TimeChanged(time_);
}

QString TimePicker::TimeText() const {
    return time_.isValid() ? time_.toString(QStringLiteral("HH:mm:ss")) : QString();
}

void TimePicker::SetTimeText(const QString& text) {
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        Reset();
        return;
    }
    QTime parsed = QTime::fromString(trimmed, QStringLiteral("HH:mm:ss"));
    if (!parsed.isValid()) {
        parsed = QTime::fromString(trimmed, QStringLiteral("HH:mm"));
    }
    if (parsed.isValid()) {
        SetTime(parsed);
    }
}

bool TimePicker::IsSecondVisible() const {
    return show_seconds_;
}

void TimePicker::SetSecondVisible(bool visible) {
    if (show_seconds_ == visible) {
        return;
    }
    show_seconds_ = visible;
    RebuildButtons();
}

bool TimePicker::IsAmPmFormat() const {
    return am_pm_;
}

void TimePicker::SetAmPmFormat(bool enabled) {
    if (am_pm_ == enabled) {
        return;
    }
    am_pm_ = enabled;
    RebuildButtons();
    UpdateDisplay();
}

bool TimePicker::IsResetEnabled() const {
    return reset_enabled_;
}

void TimePicker::SetResetEnabled(bool enabled) {
    reset_enabled_ = enabled;
    if (panel_ != nullptr) {
        panel_->SetResetEnabled(enabled);
    }
}

void TimePicker::OpenPanel() {
    ClosePanel();
    auto* panel = new PickerPanel(window());
    panel->setAttribute(Qt::WA_DeleteOnClose);
    panel->SetResetEnabled(reset_enabled_);
    panel_ = panel;

    hour_column_ = panel->ColumnCount();
    if (am_pm_) {
        panel->AddColumn(RangeItems(1, 12, QString(), true), 62);
    } else {
        panel->AddColumn(RangeItems(0, 23, QString(), true), 62);
    }
    minute_column_ = panel->ColumnCount();
    panel->AddColumn(RangeItems(0, 59, QString(), true), 62);
    second_column_ = -1;
    if (show_seconds_) {
        second_column_ = panel->ColumnCount();
        panel->AddColumn(RangeItems(0, 59, QString(), true), 62);
    }
    period_column_ = -1;
    if (am_pm_) {
        period_column_ = panel->ColumnCount();
        panel->AddColumn(QStringList{QStringLiteral("上午"), QStringLiteral("下午")}, 68);
    }

    const QTime shown = time_.isValid() ? time_ : QTime::currentTime();
    if (am_pm_) {
        const int hour12 = shown.hour() % 12 == 0 ? 12 : shown.hour() % 12;
        panel->SetColumnValue(hour_column_, QStringLiteral("%1").arg(hour12, 2, 10, QLatin1Char('0')));
        panel->SetColumnValue(period_column_, shown.hour() < 12 ? QStringLiteral("上午") : QStringLiteral("下午"));
    } else {
        panel->SetColumnValue(hour_column_, QStringLiteral("%1").arg(shown.hour(), 2, 10, QLatin1Char('0')));
    }
    panel->SetColumnValue(minute_column_, QStringLiteral("%1").arg(shown.minute(), 2, 10, QLatin1Char('0')));
    if (second_column_ >= 0) {
        panel->SetColumnValue(second_column_, QStringLiteral("%1").arg(shown.second(), 2, 10, QLatin1Char('0')));
    }

    connect(panel, &PickerPanel::Confirmed, this, [this](const QStringList& values) {
        if (values.size() <= qMax(hour_column_, minute_column_)) {
            return;
        }
        int hour = ParseNumber(values.at(hour_column_));
        const int minute = ParseNumber(values.at(minute_column_));
        const int second =
            second_column_ >= 0 && second_column_ < values.size() ? ParseNumber(values.at(second_column_)) : 0;
        if (am_pm_ && period_column_ >= 0 && period_column_ < values.size()) {
            const bool afternoon = values.at(period_column_) == QStringLiteral("下午");
            if (hour == 12) {
                hour = 0;
            }
            if (afternoon) {
                hour += 12;
            }
        }
        const QTime picked(hour, minute, second);
        if (picked.isValid()) {
            SetTime(picked);
        }
    });
    connect(panel, &PickerPanel::Resetted, this, [this]() { Reset(); });

    panel->Exec(mapToGlobal(QPoint(width() / 2, height())));
}

void TimePicker::ClosePanel() {
    if (panel_ != nullptr) {
        panel_->close();
        panel_->deleteLater();
        panel_ = nullptr;
    }
}

void TimePicker::changeEvent(QEvent* event) {
    const QEvent::Type type = event->type();
    if (type == QEvent::PaletteChange || type == QEvent::ApplicationPaletteChange) {
        UpdateDisplay();
    }
    QFrame::changeEvent(event);
}
