#ifndef QWIDGET_NEW_UI_PAGES_DASHBOARD_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_DASHBOARD_PAGE_H_

#include <QString>
#include <QWidget>

// 预订仪表盘：页头（搜索/用户/通知）、标题行、柱状图卡片、今日抵达列表、
// 右下角促销卡。颜色全部走 QSS 的 @accent-* 占位符。
class DashboardPage : public QWidget {
    Q_OBJECT
public:
    explicit DashboardPage(QWidget* parent = nullptr);

private:
    QWidget* BuildHeader();
    QWidget* BuildTitleRow();
    QWidget* BuildChartCard();
    QWidget* BuildArrivals();
    QWidget* BuildLowOccupancyCard();

    QString icon_dir_;
};

#endif  // QWIDGET_NEW_UI_PAGES_DASHBOARD_PAGE_H_
