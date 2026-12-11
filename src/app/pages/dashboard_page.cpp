#include "dashboard_page.h"

#include "style/style_sheet.h"
#include "ui/charts/bar_chart.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

QWidget* MakeArrivalRow(QWidget* parent, const QString& initial, const QString& name, const QString& meta,
                        bool approved, const QString& price, const QString& date) {
    auto* row = new QFrame(parent);
    row->setObjectName(QStringLiteral("arrival-row"));

    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(12);

    auto* avatar = new QLabel(initial, row);
    avatar->setObjectName(QStringLiteral("arrival-avatar"));
    avatar->setFixedSize(32, 32);
    avatar->setAlignment(Qt::AlignCenter);

    auto* info = new QVBoxLayout();
    info->setSpacing(2);
    auto* name_label = new QLabel(name, row);
    name_label->setObjectName(QStringLiteral("arrival-name"));
    auto* meta_label = new QLabel(meta, row);
    meta_label->setObjectName(QStringLiteral("arrival-meta"));
    info->addWidget(name_label);
    info->addWidget(meta_label);

    auto* chip = new QLabel(approved ? QStringLiteral("已批准") : QStringLiteral("待处理"), row);
    chip->setObjectName(QStringLiteral("chip"));
    chip->setProperty("status", approved ? QStringLiteral("approved") : QStringLiteral("pending"));
    chip->setAlignment(Qt::AlignCenter);

    auto* price_label = new QLabel(price, row);
    price_label->setObjectName(QStringLiteral("price-label"));
    auto* date_label = new QLabel(date, row);
    date_label->setObjectName(QStringLiteral("date-label"));

    layout->addWidget(avatar);
    layout->addLayout(info, 1);
    layout->addWidget(chip);
    layout->addSpacing(8);
    layout->addWidget(price_label);
    layout->addSpacing(8);
    layout->addWidget(date_label);
    return row;
}

}  // namespace

DashboardPage::DashboardPage(QWidget* parent)
    : QWidget(parent), icon_dir_(IsDarkTheme() ? QStringLiteral(":/icons/dark") : QStringLiteral(":/icons/light")) {
    setObjectName(QStringLiteral("dashboard"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(16);

    root->addWidget(BuildHeader());
    root->addWidget(BuildTitleRow());
    root->addWidget(BuildChartCard(), 1);

    auto* bottom = new QHBoxLayout();
    bottom->setSpacing(16);
    bottom->addWidget(BuildArrivals(), 1);
    bottom->addWidget(BuildLowOccupancyCard());
    root->addLayout(bottom);
}

QWidget* DashboardPage::BuildHeader() {
    auto* header = new QWidget(this);
    auto* layout = new QHBoxLayout(header);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    auto* search = new QLineEdit(header);
    search->setObjectName(QStringLiteral("search-box"));
    search->setPlaceholderText(QStringLiteral("搜索…"));
    search->setFixedWidth(320);
    search->addAction(QIcon(icon_dir_ + QStringLiteral("/search.svg")), QLineEdit::LeadingPosition);

    auto* user = new QLabel(QStringLiteral("王小明"), header);
    user->setObjectName(QStringLiteral("user-name"));

    auto* avatar = new QLabel(QStringLiteral("王"), header);
    avatar->setObjectName(QStringLiteral("avatar"));
    avatar->setFixedSize(32, 32);
    avatar->setAlignment(Qt::AlignCenter);

    auto* bell = new QToolButton(header);
    bell->setObjectName(QStringLiteral("icon-button"));
    bell->setIcon(QIcon(icon_dir_ + QStringLiteral("/bell.svg")));
    bell->setIconSize(QSize(18, 18));
    bell->setCursor(Qt::PointingHandCursor);
    bell->setAutoRaise(true);

    layout->addWidget(search);
    layout->addStretch(1);
    layout->addWidget(user);
    layout->addWidget(avatar);
    layout->addWidget(bell);
    return header;
}

QWidget* DashboardPage::BuildTitleRow() {
    auto* row = new QWidget(this);
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* title = new QLabel(QStringLiteral("我的预订"), row);
    title->setObjectName(QStringLiteral("page-title"));

    auto* download =
        new QPushButton(QIcon(icon_dir_ + QStringLiteral("/download.svg")), QStringLiteral("下载报告"), row);
    download->setObjectName(QStringLiteral("primary-button"));
    download->setIconSize(QSize(14, 14));
    download->setCursor(Qt::PointingHandCursor);

    layout->addWidget(title);
    layout->addStretch(1);
    layout->addWidget(download);
    return row;
}

QWidget* DashboardPage::BuildChartCard() {
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("card"));

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(10);

    auto* period_row = new QHBoxLayout();
    auto* period = new QPushButton(QIcon(icon_dir_ + QStringLiteral("/calendar.svg")),
                                   QStringLiteral("3 月 1 日 - 3 月 16 日"), card);
    period->setObjectName(QStringLiteral("period-button"));
    period->setIconSize(QSize(14, 14));
    period->setCursor(Qt::PointingHandCursor);

    auto* legend_today = new QLabel(QStringLiteral("今日"), card);
    legend_today->setObjectName(QStringLiteral("legend-label"));
    auto* legend_done = new QLabel(QStringLiteral("已完成"), card);
    legend_done->setObjectName(QStringLiteral("legend-label"));

    period_row->addWidget(period);
    period_row->addStretch(1);
    period_row->addWidget(legend_today);
    period_row->addSpacing(16);
    period_row->addWidget(legend_done);

    auto* chart = new BarChart(card);
    chart->SetValues({3100, 4500, 5500, 5000, 5700, 4000, 4800, 4900, 6200, 3800, 5500, 7500, 6000, 3800}, 11);

    layout->addLayout(period_row);
    layout->addWidget(chart, 1);
    return card;
}

QWidget* DashboardPage::BuildArrivals() {
    auto* column = new QWidget(this);
    auto* layout = new QVBoxLayout(column);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto* header = new QHBoxLayout();
    auto* title = new QLabel(QStringLiteral("今日抵达"), column);
    title->setObjectName(QStringLiteral("section-title"));
    auto* show_all = new QPushButton(QStringLiteral("查看全部"), column);
    show_all->setObjectName(QStringLiteral("show-all-button"));
    show_all->setCursor(Qt::PointingHandCursor);
    header->addWidget(title);
    header->addStretch(1);
    header->addWidget(show_all);
    layout->addLayout(header);

    layout->addWidget(MakeArrivalRow(column, QStringLiteral("V"), QStringLiteral("Valencia apartment"),
                                     QStringLiteral("2 位客人"), true, QStringLiteral("$980"),
                                     QStringLiteral("3 月 8 日 12:00")));
    layout->addWidget(MakeArrivalRow(column, QStringLiteral("N"), QStringLiteral("Night swimmingpool"),
                                     QStringLiteral("1 位客人"), false, QStringLiteral("$1,000"),
                                     QStringLiteral("3 月 8 日 22:00")));
    layout->addWidget(MakeArrivalRow(column, QStringLiteral("U"), QStringLiteral("Unique & Cozy studio"),
                                     QStringLiteral("2 位客人"), true, QStringLiteral("$1,664"),
                                     QStringLiteral("3 月 8 日 14:00")));
    layout->addStretch(1);
    return column;
}

QWidget* DashboardPage::BuildLowOccupancyCard() {
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("low-occupancy-card"));
    card->setFixedWidth(240);

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(8);

    auto* title = new QLabel(QStringLiteral("入住率偏低！"), card);
    title->setObjectName(QStringLiteral("low-occupancy-title"));
    auto* text = new QLabel(QStringLiteral("创建限时促销，提升本月入住率。"), card);
    text->setObjectName(QStringLiteral("low-occupancy-text"));
    text->setWordWrap(true);
    auto* button = new QPushButton(QStringLiteral("立即创建"), card);
    button->setObjectName(QStringLiteral("low-occupancy-button"));
    button->setCursor(Qt::PointingHandCursor);

    layout->addWidget(title);
    layout->addWidget(text);
    layout->addStretch(1);
    layout->addWidget(button);
    return card;
}
