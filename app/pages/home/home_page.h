#ifndef QWIDGET_NEW_UI_PAGES_HOME_HOME_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_HOME_HOME_PAGE_H_

#include <QIcon>
#include <QList>
#include <QString>
#include <QWidget>

// 首页卡片要展示的一项：id 交给窗口去建页面，标题与说明只用于显示
struct HomePageEntry {
    QString id;
    QString title;
    QString description;
    QIcon icon;
};

// 首页：把"有哪些页面"变成多尺寸磁贴网格。点磁贴不带页面，只发 id，
// 建不建、建哪个由窗口决定——首页不需要知道别的页面怎么构造。
class HomePage : public QWidget {
    Q_OBJECT
public:
    explicit HomePage(const QList<HomePageEntry>& entries, QWidget* parent = nullptr);

signals:
    void PageRequested(const QString& id);
};

#endif  // QWIDGET_NEW_UI_PAGES_HOME_HOME_PAGE_H_
