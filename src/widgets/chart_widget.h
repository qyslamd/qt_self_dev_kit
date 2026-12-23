#ifndef QWIDGET_NEW_UI_SHARED_CHART_WIDGET_H_
#define QWIDGET_NEW_UI_SHARED_CHART_WIDGET_H_

#include "qt_self_dev_kit_export.h"

#include <QJsonObject>
#include <QPointF>
#include <QString>
#include <QVector>
#include <QWidget>

class QVariantAnimation;

// 轻量图表控件：接收类 ECharts 的 JSON option，支持折线/柱状/散点/饼图/雷达/仪表盘/热力图。
// 不引入脚本引擎，全部在 paintEvent 里用 QPainter 画；配色跟随主题调色板。
class QT_SELF_DEV_KIT_API ChartWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString optionJson READ OptionJson WRITE SetOptionJson NOTIFY OptionChanged)
    Q_PROPERTY(QString chartTheme READ ChartTheme WRITE SetChartTheme NOTIFY ChartThemeChanged)
public:
    explicit ChartWidget(QWidget* parent = nullptr);
    explicit ChartWidget(const QJsonObject& option, QWidget* parent = nullptr);

    QJsonObject Option() const;
    void SetOption(const QJsonObject& option);

    QString OptionJson() const;
    void SetOptionJson(const QString& json);

    QString ChartTheme() const;
    void SetChartTheme(const QString& theme);

    QSize sizeHint() const override;

signals:
    void OptionChanged();
    void ChartThemeChanged();
    void LoadFinished(bool ok);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    struct SeriesData {
        QString name;
        QString type;
        QVector<qreal> values;
        QVector<QPointF> points;
        bool area = false;
    };
    struct HoverRegion {
        QRectF rect;
        QStringList lines;
    };
    struct ParsedData {
        QString title;
        QStringList categories;
        QVector<SeriesData> series;
        QString radarAxisKey;
        QStringList radarIndicators;
        QVector<qreal> radarMaximums;
    };

    void Init();
    ParsedData ParseOption() const;
    void Render(QPainter& painter, const ParsedData& data, qreal progress);
    void DrawAxisChart(QPainter& painter, const QRectF& plot, const ParsedData& data, qreal progress);
    void DrawPieChart(QPainter& painter, const QRectF& plot, const ParsedData& data, qreal progress);
    void DrawRadarChart(QPainter& painter, const QRectF& plot, const ParsedData& data, qreal progress);
    void DrawGauge(QPainter& painter, const QRectF& plot, const ParsedData& data, qreal progress);
    void DrawHeatmap(QPainter& painter, const QRectF& plot, const ParsedData& data, qreal progress);
    void DrawTooltip(QPainter& painter, const QStringList& lines, const QPointF& anchor) const;
    QStringList PaletteColors() const;
    bool IsDark() const;
    QColor AccentColor() const;

    QJsonObject option_;
    QString chart_theme_ = QStringLiteral("auto");
    QVariantAnimation* animation_ = nullptr;
    qreal animation_progress_ = 1.0;
    bool has_hover_ = false;
    QPointF hover_position_;
    QVector<HoverRegion> hover_regions_;
};

#endif  // QWIDGET_NEW_UI_SHARED_CHART_WIDGET_H_
