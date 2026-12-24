#include "pages/controls/controls_page.h"

#include "widgets/calendar_picker.h"
#include "widgets/chart_widget.h"
#include "widgets/date_picker.h"
#include "widgets/md3_button.h"
#include "widgets/progress_bar.h"
#include "widgets/realtime_plot_widget.h"
#include "widgets/smooth_scroll_delegate.h"
#include "widgets/time_picker.h"

#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>
#include <QtMath>

namespace {

QLabel* MakeLabel(const QString& text, const QString& object_name, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(object_name);
    return label;
}

QFrame* MakeCard(const QString& object_name, QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setObjectName(object_name);
    return card;
}

QLabel* MakeSectionTitle(const QString& text, QWidget* parent) {
    return MakeLabel(text, QStringLiteral("controls-section-title"), parent);
}

const char* const kChartOptionJson = R"JSON({
  "title": {"text": "月度趋势"},
  "xAxis": {"data": ["1月", "2月", "3月", "4月", "5月", "6月", "7月"]},
  "series": [
    {"name": "访问量", "type": "line", "areaStyle": {}, "data": [120, 200, 150, 280, 320, 260, 410]},
    {"name": "转化量", "type": "line", "data": [60, 90, 80, 140, 160, 150, 210]}
  ]
})JSON";

}  // namespace

ControlsPage::ControlsPage(QWidget* parent) : QWidget(parent) {
    InitUi();
    InitSignals();
}

void ControlsPage::InitUi() {
    setObjectName(QStringLiteral("controls-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(14);

    root->addWidget(MakeLabel(QStringLiteral("Fluent 控件"), QStringLiteral("controls-title"), this));
    auto* desc = MakeLabel(QStringLiteral("进度条、日期时间选择器、图表与平滑滚动。配色与样式按本仓主题令牌重新实现，"
                                          "换主题/主题色即时跟随。"),
                           QStringLiteral("controls-desc"), this);
    desc->setWordWrap(true);
    root->addWidget(desc);

    root->addWidget(MakeProgressCard());
    root->addWidget(MakeDateTimeCard());
    root->addWidget(MakeChartCard());
    root->addWidget(MakeScrollCard());
    root->addStretch(1);
}

void ControlsPage::InitSignals() {
    UpdateDateTimeLabel();
}

QWidget* ControlsPage::MakeProgressCard() {
    auto* card = MakeCard(QStringLiteral("controls-progress-card"), this);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);
    layout->addWidget(MakeSectionTitle(QStringLiteral("进度指示"), card));

    auto* bar = new ProgressBar(card);
    bar->setObjectName(QStringLiteral("controls-progress-bar"));
    bar->setRange(0, 100);
    bar->setFixedWidth(320);
    bar->setValue(45);
    layout->addWidget(bar);

    auto* indeterminate = new IndeterminateProgressBar(card, true);
    indeterminate->setObjectName(QStringLiteral("controls-progress-indeterminate"));
    indeterminate->setFixedWidth(320);
    layout->addWidget(indeterminate);

    auto* rings = new QHBoxLayout();
    rings->setContentsMargins(0, 0, 0, 0);
    rings->setSpacing(18);

    auto* ring = new ProgressRing(card);
    ring->setObjectName(QStringLiteral("controls-progress-ring"));
    ring->setFixedSize(92, 92);
    ring->setRange(0, 100);
    ring->SetStrokeWidth(7);
    ring->SetShowText(true);
    ring->setValue(68);
    rings->addWidget(ring);

    auto* busy_ring = new IndeterminateProgressRing(card, true);
    busy_ring->setObjectName(QStringLiteral("controls-progress-ring-indeterminate"));
    busy_ring->setFixedSize(64, 64);
    busy_ring->SetStrokeWidth(5);
    rings->addWidget(busy_ring);

    auto* note = MakeLabel(QStringLiteral("数值变化走 150ms 补间；不确定态在控件隐藏时暂停动画。"),
                           QStringLiteral("controls-note"), card);
    note->setWordWrap(true);
    rings->addWidget(note, 1);
    layout->addLayout(rings);
    return card;
}

QWidget* ControlsPage::MakeDateTimeCard() {
    auto* card = MakeCard(QStringLiteral("controls-datetime-card"), this);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);
    layout->addWidget(MakeSectionTitle(QStringLiteral("日期与时间"), card));

    auto* row = new QHBoxLayout();
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(10);
    date_picker_ = new DatePicker(card);
    date_picker_->setObjectName(QStringLiteral("controls-date-picker"));
    date_picker_->SetDate(QDate::currentDate());
    row->addWidget(date_picker_);

    time_picker_ = new TimePicker(card);
    time_picker_->setObjectName(QStringLiteral("controls-time-picker"));
    time_picker_->SetTime(QTime(9, 30, 0));
    row->addWidget(time_picker_);
    row->addStretch(1);
    layout->addLayout(row);

    auto* row2 = new QHBoxLayout();
    row2->setContentsMargins(0, 0, 0, 0);
    row2->setSpacing(10);
    auto* ymd_picker = new DatePicker(card, DatePicker::Format::kYearMonthDay);
    ymd_picker->setObjectName(QStringLiteral("controls-date-picker-ymd"));
    ymd_picker->SetDate(QDate::currentDate());
    ymd_picker->SetResetEnabled(true);
    row2->addWidget(ymd_picker);

    auto* extended_time = new TimePicker(card, true, true);
    extended_time->setObjectName(QStringLiteral("controls-time-picker-extended"));
    extended_time->SetTime(QTime(14, 5, 9));
    extended_time->SetResetEnabled(true);
    row2->addWidget(extended_time);

    calendar_picker_ = new CalendarPicker(card);
    calendar_picker_->setObjectName(QStringLiteral("controls-calendar-picker"));
    calendar_picker_->SetDate(QDate::currentDate());
    calendar_picker_->SetResetEnabled(true);
    row2->addWidget(calendar_picker_);

    auto* open_button = new Md3Button(QStringLiteral("打开日历"), card);
    open_button->setObjectName(QStringLiteral("controls-open-calendar"));
    open_button->SetVariant(Md3Button::Variant::Filled);
    row2->addWidget(open_button);
    row2->addStretch(1);
    layout->addLayout(row2);

    datetime_label_ = MakeLabel(QString(), QStringLiteral("controls-datetime-label"), card);
    datetime_label_->setObjectName(QStringLiteral("controls-datetime-label"));
    layout->addWidget(datetime_label_);

    connect(date_picker_, &DatePicker::DateChanged, this, [this](const QDate&) { UpdateDateTimeLabel(); });
    connect(time_picker_, &TimePicker::TimeChanged, this, [this](const QTime&) { UpdateDateTimeLabel(); });
    connect(calendar_picker_, &CalendarPicker::DateChanged, this, [this](const QDate&) { UpdateDateTimeLabel(); });
    connect(ymd_picker, &DatePicker::DateChanged, this, [this](const QDate&) { UpdateDateTimeLabel(); });
    connect(extended_time, &TimePicker::TimeChanged, this, [this](const QTime&) { UpdateDateTimeLabel(); });
    connect(open_button, &QAbstractButton::clicked, calendar_picker_, &CalendarPicker::OpenPopup);
    return card;
}

QWidget* ControlsPage::MakeChartCard() {
    auto* card = MakeCard(QStringLiteral("controls-chart-card"), this);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);
    layout->addWidget(MakeSectionTitle(QStringLiteral("图表"), card));

    auto* chart = new ChartWidget(card);
    chart->setObjectName(QStringLiteral("controls-chart"));
    chart->setMinimumHeight(240);
    chart->SetOptionJson(QString::fromUtf8(kChartOptionJson));
    layout->addWidget(chart);

    auto* plot = new RealtimePlotWidget(card);
    plot->setObjectName(QStringLiteral("controls-realtime-plot"));
    plot->setMinimumHeight(240);
    plot->SetSeriesName(0, QStringLiteral("正弦"));
    plot->AddSeries(QStringLiteral("余弦"), QColor(22, 163, 74));
    layout->addWidget(plot);

    realtime_timer_ = new QTimer(this);
    realtime_timer_->setInterval(60);
    connect(realtime_timer_, &QTimer::timeout, this, &ControlsPage::OnRealtimeTick);
    return card;
}

QWidget* ControlsPage::MakeScrollCard() {
    auto* card = MakeCard(QStringLiteral("controls-scroll-card"), this);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);
    layout->addWidget(MakeSectionTitle(QStringLiteral("平滑滚动"), card));

    auto* scroll = new QScrollArea(card);
    scroll->setObjectName(QStringLiteral("controls-scroll-area"));
    scroll->setWidgetResizable(true);
    scroll->setFixedHeight(150);
    scroll->setFrameShape(QFrame::NoFrame);

    auto* content = new QWidget(scroll);
    content->setObjectName(QStringLiteral("controls-scroll-content"));
    auto* content_layout = new QVBoxLayout(content);
    content_layout->setContentsMargins(12, 8, 12, 8);
    content_layout->setSpacing(6);
    for (int i = 1; i <= 30; ++i) {
        content_layout->addWidget(
            MakeLabel(QStringLiteral("第 %1 行：滚轮在这些条目上按平滑曲线滚动").arg(i, 2, 10, QLatin1Char('0')),
                      QStringLiteral("controls-scroll-row"), content));
    }
    content_layout->addStretch(1);
    scroll->setWidget(content);
    layout->addWidget(scroll);

    smooth_scroll_ = new SmoothScrollDelegate(scroll, this);
    smooth_scroll_->SetMode(::SmoothScrollMode::kLinear);
    smooth_scroll_->SetDurationMs(360);

    auto* note = MakeLabel(QStringLiteral("平滑滚动直接驱动原生滚动条，不替换滚动条控件，原有 QSS 继续生效。"),
                           QStringLiteral("controls-note"), card);
    note->setWordWrap(true);
    layout->addWidget(note);
    return card;
}

int ControlsPage::SmoothScrollModeIndex() const {
    return smooth_scroll_ != nullptr ? smooth_scroll_->ModeIndex() : 0;
}

void ControlsPage::SetSmoothScrollModeIndex(int mode) {
    if (smooth_scroll_ == nullptr || smooth_scroll_->ModeIndex() == mode) {
        return;
    }
    smooth_scroll_->SetModeIndex(mode);
    emit SmoothScrollChanged();
}

int ControlsPage::SmoothScrollDurationMs() const {
    return smooth_scroll_ != nullptr ? smooth_scroll_->DurationMs() : 0;
}

void ControlsPage::SetSmoothScrollDurationMs(int duration_ms) {
    if (smooth_scroll_ == nullptr || smooth_scroll_->DurationMs() == duration_ms) {
        return;
    }
    smooth_scroll_->SetDurationMs(duration_ms);
    emit SmoothScrollChanged();
}

void ControlsPage::UpdateDateTimeLabel() {
    if (datetime_label_ == nullptr) {
        return;
    }
    const QString date_text = date_picker_ != nullptr && date_picker_->Date().isValid()
                                  ? date_picker_->Date().toString(QStringLiteral("yyyy-MM-dd"))
                                  : QStringLiteral("未选");
    const QString time_text = time_picker_ != nullptr && time_picker_->Time().isValid()
                                  ? time_picker_->Time().toString(QStringLiteral("HH:mm"))
                                  : QStringLiteral("未选");
    const QString calendar_text = calendar_picker_ != nullptr && calendar_picker_->Date().isValid()
                                      ? calendar_picker_->Date().toString(QStringLiteral("yyyy-MM-dd"))
                                      : QStringLiteral("未选");
    datetime_label_->setText(
        QStringLiteral("日期：%1    时间：%2    日历：%3").arg(date_text, time_text, calendar_text));
}

void ControlsPage::OnRealtimeTick() {
    auto* plot = findChild<RealtimePlotWidget*>(QStringLiteral("controls-realtime-plot"));
    if (plot == nullptr) {
        return;
    }
    const qreal sine = std::sin(sample_phase_);
    const qreal cosine = std::cos(sample_phase_) * 0.7;
    plot->AppendSample(0, sine);
    plot->AppendSample(1, cosine);
    sample_phase_ += 0.12;
}

void ControlsPage::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (realtime_timer_ != nullptr && !realtime_timer_->isActive()) {
        realtime_timer_->start();
    }
}

void ControlsPage::hideEvent(QHideEvent* event) {
    if (realtime_timer_ != nullptr) {
        realtime_timer_->stop();
    }
    QWidget::hideEvent(event);
}
