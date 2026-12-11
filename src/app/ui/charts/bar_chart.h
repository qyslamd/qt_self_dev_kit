#ifndef QWIDGET_NEW_UI_UI_CHARTS_BAR_CHART_H_
#define QWIDGET_NEW_UI_UI_CHARTS_BAR_CHART_H_

#include <QVector>
#include <QWidget>

// 简易柱状图：浅色柱 + 单根强调柱 + 顶部数值气泡。
// 颜色取自当前 accent 调色板，换强调色时自动跟着变。
class BarChart : public QWidget {
    Q_OBJECT
public:
    explicit BarChart(QWidget* parent = nullptr);

    void SetValues(const QVector<qreal>& values, int highlight_index);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QVector<qreal> values_;
    int highlight_index_ = -1;
};

#endif  // QWIDGET_NEW_UI_UI_CHARTS_BAR_CHART_H_
