#include "shared/calendar_picker.h"

#include "shared/design_tokens.h"
#include "shared/svg_icon.h"
#include "shared/theme_style.h"

#include <QEvent>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QScreen>
#include <QStackedWidget>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QtMath>

namespace {

void Repolish(QWidget* widget) {
    if (widget != nullptr) {
        widget->style()->unpolish(widget);
        widget->style()->polish(widget);
        widget->update();
    }
}

QFrame* MakeSeparator(QWidget* parent) {
    auto* separator = new QFrame(parent);
    separator->setObjectName(QStringLiteral("calendar-separator"));
    separator->setFixedHeight(1);
    return separator;
}

}  // namespace

CalendarView::CalendarView(QWidget* parent, bool popup)
    : QFrame(parent, popup ? (Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint) : Qt::Widget),
      popup_(popup) {
    InitUi();
    InitSignals();
    SetDate(QDate());
    SwitchToDayView();
}

void CalendarView::InitUi() {
    setObjectName(QStringLiteral("calendar-view"));
    if (popup_) {
        setAttribute(Qt::WA_TranslucentBackground);
    }
    setFocusPolicy(Qt::StrongFocus);

    outer_layout_ = new QVBoxLayout(this);
    outer_layout_->setContentsMargins(popup_ ? 12 : 0, popup_ ? 8 : 0, popup_ ? 12 : 0, popup_ ? 18 : 0);
    outer_layout_->setSpacing(0);

    panel_ = new QFrame(this);
    panel_->setObjectName(QStringLiteral("calendar-panel"));
    panel_->setFixedWidth(316);
    if (popup_) {
        auto* shadow = new QGraphicsDropShadowEffect(panel_);
        shadow->setBlurRadius(28);
        shadow->setOffset(0, 6);
        shadow->setColor(QColor(0, 0, 0, 40));
        panel_->setGraphicsEffect(shadow);
    }
    outer_layout_->addWidget(panel_);

    auto* panel_layout = new QVBoxLayout(panel_);
    panel_layout->setContentsMargins(0, 0, 0, 0);
    panel_layout->setSpacing(0);

    auto* header = new QHBoxLayout();
    header->setContentsMargins(9, 8, 9, 8);
    header->setSpacing(6);

    title_button_ = new QPushButton(panel_);
    title_button_->setObjectName(QStringLiteral("calendar-title"));
    title_button_->setProperty("calendarTitle", true);
    title_button_->setCursor(Qt::PointingHandCursor);
    title_button_->setFlat(true);
    title_button_->setFixedHeight(34);
    title_button_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    header->addWidget(title_button_, 1);

    reset_button_ = MakeNavButton(QStringLiteral("calendar-reset-button"), QStringLiteral(":/icons/picker_reset.svg"),
                                  QStringLiteral("重置"));
    up_button_ = MakeNavButton(QStringLiteral("calendar-prev-button"),
                               QStringLiteral(":/resources/icons/svg/chevron_up.svg"), QStringLiteral("上一页"));
    down_button_ = MakeNavButton(QStringLiteral("calendar-next-button"),
                                 QStringLiteral(":/resources/icons/svg/chevron_down.svg"), QStringLiteral("下一页"));
    header->addWidget(reset_button_);
    header->addWidget(up_button_);
    header->addWidget(down_button_);
    panel_layout->addLayout(header);
    panel_layout->addWidget(MakeSeparator(panel_));

    stack_ = new QStackedWidget(panel_);
    day_page_ = new QWidget(stack_);
    month_page_ = new QWidget(stack_);
    year_page_ = new QWidget(stack_);
    BuildDayPage();
    BuildMonthPage();
    BuildYearPage();
    stack_->addWidget(day_page_);
    stack_->addWidget(month_page_);
    stack_->addWidget(year_page_);
    stack_->setFixedHeight(302);
    panel_layout->addWidget(stack_);

    SetResetEnabled(false);
}

void CalendarView::InitSignals() {
    connect(title_button_, &QPushButton::clicked, this, [this]() {
        if (view_mode_ == ViewMode::kDay) {
            SwitchToMonthView();
        } else if (view_mode_ == ViewMode::kMonth) {
            SwitchToYearView();
        }
    });
    connect(reset_button_, &QToolButton::clicked, this, [this]() {
        Reset();
        emit Resetted();
        if (popup_) {
            close();
        }
    });
    connect(up_button_, &QToolButton::clicked, this, &CalendarView::ScrollUp);
    connect(down_button_, &QToolButton::clicked, this, &CalendarView::ScrollDown);
}

QToolButton* CalendarView::MakeNavButton(const QString& object_name, const QString& icon_path, const QString& tooltip) {
    auto* button = new QToolButton(panel_);
    button->setObjectName(object_name);
    button->setProperty("calendarNav", true);
    button->setCursor(Qt::PointingHandCursor);
    button->setFixedSize(32, 32);
    button->setIconSize(QSize(14, 14));
    button->setAutoRaise(true);
    button->setToolTip(tooltip);
    button->setProperty("iconPath", icon_path);
    const QColor ink = theme_style::CurrentThemePalette().ink;
    button->setIcon(MakeSvgIcon(icon_path, ink));
    return button;
}

QPushButton* CalendarView::MakeGridButton(QWidget* parent, const QString& object_name) {
    auto* button = new QPushButton(parent);
    button->setObjectName(object_name);
    button->setProperty("calendarItem", true);
    button->setCursor(Qt::PointingHandCursor);
    button->setFlat(true);
    button->setFixedSize(40, 40);
    button->setFocusPolicy(Qt::TabFocus);
    return button;
}

void CalendarView::BuildDayPage() {
    auto* layout = new QVBoxLayout(day_page_);
    layout->setContentsMargins(8, 6, 8, 6);
    layout->setSpacing(2);

    auto* weekdays = new QHBoxLayout();
    weekdays->setContentsMargins(0, 0, 0, 0);
    weekdays->setSpacing(0);
    const QStringList names = {QStringLiteral("一"), QStringLiteral("二"), QStringLiteral("三"), QStringLiteral("四"),
                               QStringLiteral("五"), QStringLiteral("六"), QStringLiteral("日")};
    for (const QString& name : names) {
        auto* label = new QLabel(name, day_page_);
        label->setProperty("calendarWeekday", true);
        label->setAlignment(Qt::AlignCenter);
        label->setFixedSize(40, 28);
        weekdays->addWidget(label);
    }
    layout->addLayout(weekdays);

    auto* grid = new QGridLayout();
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(0);
    grid->setVerticalSpacing(0);
    for (int i = 0; i < 42; ++i) {
        auto* button = MakeGridButton(day_page_, QStringLiteral("calendar-day"));
        day_buttons_[i] = button;
        grid->addWidget(button, i / 7, i % 7, Qt::AlignCenter);
        connect(button, &QPushButton::clicked, this, [this, i]() {
            const QDate first(display_month_.year(), display_month_.month(), 1);
            const int offset = first.dayOfWeek() - 1;
            SelectDay(first.addDays(-offset + i));
        });
    }
    layout->addLayout(grid);
    layout->addStretch(1);
}

void CalendarView::BuildMonthPage() {
    auto* grid = new QGridLayout(month_page_);
    grid->setContentsMargins(12, 16, 12, 16);
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(8);
    for (int i = 0; i < 12; ++i) {
        auto* button = MakeGridButton(month_page_, QStringLiteral("calendar-month"));
        button->setFixedSize(84, 56);
        month_buttons_[i] = button;
        grid->addWidget(button, i / 4, i % 4);
        button->setText(QStringLiteral("%1月").arg(i + 1));
        connect(button, &QPushButton::clicked, this, [this, i]() { SelectMonth(i + 1); });
    }
}

void CalendarView::BuildYearPage() {
    auto* grid = new QGridLayout(year_page_);
    grid->setContentsMargins(12, 16, 12, 16);
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(8);
    for (int i = 0; i < 12; ++i) {
        auto* button = MakeGridButton(year_page_, QStringLiteral("calendar-year"));
        button->setFixedSize(84, 56);
        year_buttons_[i] = button;
        grid->addWidget(button, i / 4, i % 4);
        connect(button, &QPushButton::clicked, this, [this, i]() { SelectYear(year_page_start_ + i); });
    }
}

QDate CalendarView::Date() const {
    return date_;
}

void CalendarView::SetDate(const QDate& date) {
    if (date.isValid()) {
        date_ = date;
        display_month_ = QDate(date.year(), date.month(), 1);
        month_page_date_ = QDate(date.year(), date.month(), 1);
        year_page_start_ = date.year() - date.year() % 10;
    } else {
        date_ = QDate();
        const QDate today = QDate::currentDate();
        display_month_ = QDate(today.year(), today.month(), 1);
        month_page_date_ = QDate(today.year(), today.month(), 1);
        year_page_start_ = today.year() - today.year() % 10;
    }
    Refresh();
    emit DateChanged(date_);
}

void CalendarView::Reset() {
    date_ = QDate();
    Refresh();
    emit DateChanged(date_);
}

QString CalendarView::DateText() const {
    return date_.isValid() ? date_.toString(Qt::ISODate) : QString();
}

void CalendarView::SetDateText(const QString& iso) {
    const QDate parsed = QDate::fromString(iso.trimmed(), Qt::ISODate);
    if (parsed.isValid()) {
        SetDate(parsed);
    }
}

bool CalendarView::IsResetEnabled() const {
    return reset_enabled_;
}

void CalendarView::SetResetEnabled(bool enabled) {
    reset_enabled_ = enabled;
    if (reset_button_ != nullptr) {
        reset_button_->setVisible(enabled);
    }
}

void CalendarView::Exec(const QPoint& global_anchor) {
    adjustSize();
    move(ClampedPosition(global_anchor));
    show();
    raise();
    setFocus(Qt::PopupFocusReason);
}

QPoint CalendarView::ClampedPosition(const QPoint& anchor) const {
    QScreen* screen = QGuiApplication::screenAt(anchor);
    if (screen == nullptr) {
        screen = QGuiApplication::primaryScreen();
    }
    if (screen == nullptr) {
        return anchor;
    }
    const QRect available = screen->availableGeometry();
    QPoint pos = anchor;
    if (pos.y() + height() > available.bottom() - 4) {
        pos.setY(available.bottom() - height() - 4);
    }
    pos.setX(qBound(available.left() + 4, pos.x(), available.right() - width() - 4));
    pos.setY(qBound(available.top() + 4, pos.y(), available.bottom() - height() - 4));
    return pos;
}

void CalendarView::ScrollUp() {
    if (view_mode_ == ViewMode::kDay) {
        display_month_ = display_month_.addMonths(-1);
    } else if (view_mode_ == ViewMode::kMonth) {
        month_page_date_ = month_page_date_.addYears(-1);
    } else {
        year_page_start_ -= 10;
    }
    Refresh();
}

void CalendarView::ScrollDown() {
    if (view_mode_ == ViewMode::kDay) {
        display_month_ = display_month_.addMonths(1);
    } else if (view_mode_ == ViewMode::kMonth) {
        month_page_date_ = month_page_date_.addYears(1);
    } else {
        year_page_start_ += 10;
    }
    Refresh();
}

void CalendarView::wheelEvent(QWheelEvent* event) {
    const int delta = event->angleDelta().y();
    if (delta == 0) {
        event->ignore();
        return;
    }
    if (delta < 0) {
        ScrollDown();
    } else {
        ScrollUp();
    }
    event->accept();
}

void CalendarView::ShowMonthView() {
    SwitchToMonthView();
}

void CalendarView::ShowYearView() {
    SwitchToYearView();
}

void CalendarView::SwitchToDayView() {
    view_mode_ = ViewMode::kDay;
    stack_->setCurrentWidget(day_page_);
    Refresh();
}

void CalendarView::SwitchToMonthView() {
    view_mode_ = ViewMode::kMonth;
    if (!month_page_date_.isValid()) {
        month_page_date_ = display_month_;
    }
    stack_->setCurrentWidget(month_page_);
    Refresh();
}

void CalendarView::SwitchToYearView() {
    view_mode_ = ViewMode::kYear;
    year_page_start_ = display_month_.year() - display_month_.year() % 10;
    stack_->setCurrentWidget(year_page_);
    Refresh();
}

void CalendarView::SelectDay(const QDate& date) {
    if (!date.isValid()) {
        return;
    }
    date_ = date;
    display_month_ = QDate(date.year(), date.month(), 1);
    Refresh();
    emit DateChanged(date_);
    if (popup_) {
        close();
    }
}

void CalendarView::SelectMonth(int month) {
    const int year = month_page_date_.isValid() ? month_page_date_.year() : display_month_.year();
    display_month_ = QDate(year, month, 1);
    SwitchToDayView();
}

void CalendarView::SelectYear(int year) {
    const int month = month_page_date_.isValid() ? month_page_date_.month() : display_month_.month();
    month_page_date_ = QDate(year, month, 1);
    display_month_ = QDate(year, month, 1);
    SwitchToMonthView();
}

void CalendarView::Refresh() {
    RefreshDayPage();
    RefreshMonthPage();
    RefreshYearPage();
    UpdateTitle();
    const QColor ink = theme_style::CurrentThemePalette().ink;
    if (reset_button_ != nullptr) {
        reset_button_->setIcon(MakeSvgIcon(reset_button_->property("iconPath").toString(), ink));
    }
    if (up_button_ != nullptr) {
        up_button_->setIcon(MakeSvgIcon(up_button_->property("iconPath").toString(), ink));
    }
    if (down_button_ != nullptr) {
        down_button_->setIcon(MakeSvgIcon(down_button_->property("iconPath").toString(), ink));
    }
}

void CalendarView::RefreshDayPage() {
    const QDate first(display_month_.year(), display_month_.month(), 1);
    const int offset = first.dayOfWeek() - 1;
    const QDate start = first.addDays(-offset);
    const QDate today = QDate::currentDate();
    for (int i = 0; i < 42; ++i) {
        const QDate day = start.addDays(i);
        QPushButton* button = day_buttons_[i];
        button->setText(QString::number(day.day()));
        SetButtonFlag(button, "outOfMonth", day.month() != display_month_.month());
        SetButtonFlag(button, "today", day == today);
        SetButtonFlag(button, "selected", date_.isValid() && day == date_);
    }
}

void CalendarView::RefreshMonthPage() {
    const int current_year = month_page_date_.isValid() ? month_page_date_.year() : display_month_.year();
    const int current_month = month_page_date_.isValid() ? month_page_date_.month() : display_month_.month();
    for (int i = 0; i < 12; ++i) {
        SetButtonFlag(month_buttons_[i], "selected", i + 1 == current_month);
        SetButtonFlag(month_buttons_[i], "outOfMonth", false);
        Q_UNUSED(current_year)
    }
}

void CalendarView::RefreshYearPage() {
    const int current_year = month_page_date_.isValid() ? month_page_date_.year() : display_month_.year();
    for (int i = 0; i < 12; ++i) {
        const int year = year_page_start_ + i;
        year_buttons_[i]->setText(QStringLiteral("%1").arg(year));
        SetButtonFlag(year_buttons_[i], "selected", year == current_year);
        SetButtonFlag(year_buttons_[i], "outOfMonth", false);
    }
}

void CalendarView::UpdateTitle() {
    if (view_mode_ == ViewMode::kDay) {
        title_button_->setText(QStringLiteral("%1年%2月").arg(display_month_.year()).arg(display_month_.month()));
    } else if (view_mode_ == ViewMode::kMonth) {
        title_button_->setText(
            QStringLiteral("%1年").arg(month_page_date_.isValid() ? month_page_date_.year() : display_month_.year()));
    } else {
        title_button_->setText(QStringLiteral("%1 - %2").arg(year_page_start_).arg(year_page_start_ + 11));
    }
}

void CalendarView::SetButtonFlag(QPushButton* button, const char* name, bool value) {
    if (button == nullptr) {
        return;
    }
    if (button->property(name).toBool() == value) {
        return;
    }
    button->setProperty(name, value);
    Repolish(button);
}

void CalendarView::changeEvent(QEvent* event) {
    const QEvent::Type type = event->type();
    if (type == QEvent::PaletteChange || type == QEvent::ApplicationPaletteChange) {
        Refresh();
    }
    QFrame::changeEvent(event);
}

// ============================ CalendarPicker ============================

CalendarPicker::CalendarPicker(QWidget* parent) : QPushButton(parent) {
    InitUi();
    InitSignals();
    UpdateDateDisplay();
}

void CalendarPicker::InitUi() {
    setObjectName(QStringLiteral("calendar-picker"));
    setProperty("calendarPicker", true);
    setProperty("hasDate", false);
    setCursor(Qt::PointingHandCursor);
    setMinimumHeight(36);
    setMinimumWidth(150);
}

void CalendarPicker::InitSignals() {
    connect(this, &QPushButton::clicked, this, &CalendarPicker::ShowCalendarPopup);
}

QDate CalendarPicker::Date() const {
    return date_;
}

void CalendarPicker::SetDate(const QDate& date) {
    if (!date.isValid()) {
        Reset();
        return;
    }
    if (date_ == date) {
        return;
    }
    date_ = date;
    UpdateDateDisplay();
    emit DateChanged(date_);
}

void CalendarPicker::Reset() {
    if (!date_.isValid()) {
        return;
    }
    date_ = QDate();
    UpdateDateDisplay();
    emit DateChanged(date_);
}

QString CalendarPicker::DateText() const {
    return date_.isValid() ? date_.toString(Qt::ISODate) : QString();
}

void CalendarPicker::SetDateText(const QString& iso) {
    if (iso.trimmed().isEmpty()) {
        Reset();
        return;
    }
    const QDate parsed = QDate::fromString(iso.trimmed(), Qt::ISODate);
    if (parsed.isValid()) {
        SetDate(parsed);
    }
}

QString CalendarPicker::DateFormat() const {
    return date_format_;
}

void CalendarPicker::SetDateFormat(const QString& format) {
    if (format.trimmed().isEmpty() || date_format_ == format) {
        return;
    }
    date_format_ = format;
    UpdateDateDisplay();
}

bool CalendarPicker::IsResetEnabled() const {
    return reset_enabled_;
}

void CalendarPicker::SetResetEnabled(bool enabled) {
    reset_enabled_ = enabled;
}

void CalendarPicker::OpenPopup() {
    ShowCalendarPopup();
}

void CalendarPicker::ShowCalendarPopup() {
    if (popup_ != nullptr) {
        popup_->close();
        popup_->deleteLater();
        popup_ = nullptr;
    }
    auto* view = new CalendarView(window());
    view->setAttribute(Qt::WA_DeleteOnClose);
    popup_ = view;
    view->SetResetEnabled(reset_enabled_);
    if (date_.isValid()) {
        view->SetDate(date_);
    }
    connect(view, &CalendarView::DateChanged, this, [this](const QDate& date) {
        if (date.isValid()) {
            SetDate(date);
        }
    });
    connect(view, &CalendarView::Resetted, this, [this]() { Reset(); });
    view->adjustSize();
    const QPoint anchor = mapToGlobal(QPoint((width() - view->width()) / 2, height() + 4));
    view->Exec(anchor);
}

void CalendarPicker::UpdateDateDisplay() {
    setText(date_.isValid() ? date_.toString(date_format_) : QStringLiteral("选择日期"));
    SetHasDateProperty(date_.isValid());
    update();
}

void CalendarPicker::SetHasDateProperty(bool has_date) {
    if (property("hasDate").toBool() == has_date) {
        return;
    }
    setProperty("hasDate", has_date);
    Repolish(this);
}

void CalendarPicker::paintEvent(QPaintEvent* event) {
    QPushButton::paintEvent(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    const bool has_date = date_.isValid();
    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    QColor color = has_date ? palette.ink_muted : palette.ink_faint;
    if (!isEnabled()) {
        color.setAlpha(120);
    }
    const int icon_size = 14;
    const QPixmap pixmap =
        RenderSvgIcon(QStringLiteral(":/icons/calendar.svg"), QSize(icon_size, icon_size), devicePixelRatioF(), color);
    if (!pixmap.isNull()) {
        const QPointF top_left(width() - 12 - icon_size, (height() - icon_size) / 2.0);
        painter.drawPixmap(top_left, pixmap);
    }
}

void CalendarPicker::changeEvent(QEvent* event) {
    const QEvent::Type type = event->type();
    if (type == QEvent::PaletteChange || type == QEvent::ApplicationPaletteChange) {
        update();
    }
    QPushButton::changeEvent(event);
}
