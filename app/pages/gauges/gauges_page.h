#ifndef QWIDGET_NEW_UI_PAGES_GAUGES_GAUGES_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_GAUGES_GAUGES_PAGE_H_

#include <QWidget>

// 仪表盘与自绘进度条展示页：左侧摆控件，右侧属性面板开放可设置属性。
// 全部控件默认配色跟随当前主题与主题色。
class GaugesPage : public QWidget {
    Q_OBJECT
public:
    explicit GaugesPage(QWidget* parent = nullptr);

private:
    void InitUi();
    void InitSignals();
    QWidget* MakeGaugeCard();
    QWidget* MakeProgressCard();
    QWidget* BuildGaugeInspector(QWidget* parent);
    QWidget* BuildProgressInspector(QWidget* parent);
    void WireGaugeInspector();
    void WireProgressInspector();
    void OnBusyToggled(bool busy);
};

#endif  // QWIDGET_NEW_UI_PAGES_GAUGES_GAUGES_PAGE_H_
