#ifndef QWIDGET_NEW_UI_SHARED_REALTIME_PLOT_WIDGET_H_
#define QWIDGET_NEW_UI_SHARED_REALTIME_PLOT_WIDGET_H_

#include "qt_self_dev_kit_export.h"

#include <QColor>
#include <QPointF>
#include <QString>
#include <QVector>
#include <QWidget>

class QT_SELF_DEV_KIT_API RealtimePlotWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int capacity READ Capacity WRITE SetCapacity NOTIFY CapacityChanged)
    Q_PROPERTY(int sampleCount READ SampleCount NOTIFY SamplesChanged)
    Q_PROPERTY(int seriesCount READ SeriesCount NOTIFY SeriesChanged)
    Q_PROPERTY(int visibleSeriesCount READ VisibleSeriesCount NOTIFY SeriesChanged)
    Q_PROPERTY(int maximumVisiblePoints READ MaximumVisiblePoints WRITE SetMaximumVisiblePoints NOTIFY RangeChanged)
    Q_PROPERTY(bool autoScroll READ AutoScroll WRITE SetAutoScroll NOTIFY RangeChanged)
    Q_PROPERTY(bool autoYRange READ AutoYRange WRITE SetAutoYRange NOTIFY RangeChanged)
    Q_PROPERTY(bool gridVisible READ IsGridVisible WRITE SetGridVisible NOTIFY AppearanceChanged)
    Q_PROPERTY(bool fillVisible READ IsFillVisible WRITE SetFillVisible NOTIFY AppearanceChanged)
    Q_PROPERTY(bool pointsVisible READ ArePointsVisible WRITE SetPointsVisible NOTIFY AppearanceChanged)
    Q_PROPERTY(bool crosshairVisible READ IsCrosshairVisible WRITE SetCrosshairVisible NOTIFY AppearanceChanged)
    Q_PROPERTY(bool legendVisible READ IsLegendVisible WRITE SetLegendVisible NOTIFY AppearanceChanged)
    Q_PROPERTY(bool valueTagsVisible READ AreValueTagsVisible WRITE SetValueTagsVisible NOTIFY AppearanceChanged)
    Q_PROPERTY(QColor curveColor READ CurveColor WRITE SetCurveColor NOTIFY AppearanceChanged)
public:
    explicit RealtimePlotWidget(QWidget* parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

    int AddSeries(const QString& name = QString(), const QColor& color = QColor());
    Q_INVOKABLE int AddNamedSeries(const QString& name);
    void RemoveSeries(int index);
    void ClearSeries();
    QString SeriesName(int index) const;
    QColor SeriesColor(int index) const;
    void SetSeriesName(int index, const QString& name);
    void SetSeriesColor(int index, const QColor& color);
    bool IsSeriesVisible(int index) const;
    void SetSeriesVisible(int index, bool visible);

    Q_INVOKABLE void PushSample(qreal y);
    void AppendSample(qreal y);
    void AppendSample(int series_index, qreal y);
    void AppendPoint(int series_index, qreal x, qreal y);
    void ClearData();

    int Capacity() const;
    void SetCapacity(int capacity);
    int SampleCount() const;
    int SeriesCount() const;
    int VisibleSeriesCount() const;
    int MaximumVisiblePoints() const;
    void SetMaximumVisiblePoints(int count);
    bool AutoScroll() const;
    void SetAutoScroll(bool enabled);
    bool AutoYRange() const;
    void SetAutoYRange(bool enabled);
    bool IsGridVisible() const;
    void SetGridVisible(bool visible);
    bool IsFillVisible() const;
    void SetFillVisible(bool visible);
    bool ArePointsVisible() const;
    void SetPointsVisible(bool visible);
    bool IsCrosshairVisible() const;
    void SetCrosshairVisible(bool visible);
    bool IsLegendVisible() const;
    void SetLegendVisible(bool visible);
    bool AreValueTagsVisible() const;
    void SetValueTagsVisible(bool visible);
    QColor CurveColor() const;
    void SetCurveColor(const QColor& color);
    void SetXRange(qreal minimum, qreal maximum);
    void SetYRange(qreal minimum, qreal maximum);
    Q_INVOKABLE void ResetView();

signals:
    void SamplesChanged();
    void CapacityChanged();
    void SeriesChanged();
    void RangeChanged();
    void AppearanceChanged();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    struct Series {
        QString name;
        QColor color;
        QVector<QPointF> points;
        bool visible = true;
        qreal next_x = 0.0;
    };
    struct LegendHit {
        QRectF rect;
        int series_index = -1;
    };

    QRectF PlotRect() const;
    void CurrentXRange(qreal* minimum, qreal* maximum) const;
    void CurrentYRange(qreal x_minimum, qreal x_maximum, qreal* minimum, qreal* maximum) const;
    QColor SeriesColorAt(int index) const;
    void DrawPlot(QPainter& painter);
    void DrawGrid(QPainter& painter, const QRectF& plot, qreal x_min, qreal x_max, qreal y_min, qreal y_max);
    void DrawSeries(QPainter& painter, const QRectF& plot, qreal x_min, qreal x_max, qreal y_min, qreal y_max);
    void DrawLegend(QPainter& painter, const QRectF& content);
    void DrawValueTags(QPainter& painter, const QRectF& plot, qreal x_min, qreal x_max, qreal y_min, qreal y_max);
    void DrawCrosshair(QPainter& painter, const QRectF& plot, qreal x_min, qreal x_max, qreal y_min, qreal y_max);
    void DrawTooltip(QPainter& painter, const QRectF& plot, qreal x_min, qreal x_max, qreal y_min, qreal y_max);

    QVector<Series> series_;
    QVector<LegendHit> legend_hits_;
    int capacity_ = 100000;
    int maximum_visible_points_ = 1200;
    bool auto_scroll_ = true;
    bool auto_y_range_ = true;
    bool grid_visible_ = true;
    bool fill_visible_ = true;
    bool points_visible_ = false;
    bool crosshair_visible_ = true;
    bool legend_visible_ = true;
    bool value_tags_visible_ = true;
    QColor curve_color_;
    qreal manual_x_min_ = 0.0;
    qreal manual_x_max_ = 100.0;
    qreal manual_y_min_ = -1.0;
    qreal manual_y_max_ = 1.0;
    bool has_hover_ = false;
    QPointF hover_position_;
    bool dragging_ = false;
    QPointF drag_start_position_;
    qreal drag_start_x_min_ = 0.0;
    qreal drag_start_x_max_ = 1.0;
};

#endif  // QWIDGET_NEW_UI_SHARED_REALTIME_PLOT_WIDGET_H_
