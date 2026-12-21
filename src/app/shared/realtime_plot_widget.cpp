#include "shared/realtime_plot_widget.h"

#include "shared/design_tokens.h"
#include "shared/theme_style.h"

#include <QEvent>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>
#include <QtMath>
#include <algorithm>
#include <cmath>

namespace {

QString FormatTick(qreal value, qreal step) {
    if (step >= 1.0) {
        return QString::number(value, 'f', 0);
    }
    if (step >= 0.01) {
        return QString::number(value, 'f', 2);
    }
    return QString::number(value, 'f', 3);
}

QString FormatSample(qreal value) {
    return QString::number(value, 'f', 3);
}

qreal NiceStep(qreal range, int ticks) {
    if (range <= 0.0 || ticks <= 0) {
        return 1.0;
    }
    const qreal rough = range / ticks;
    const qreal magnitude = std::pow(10.0, std::floor(std::log10(rough)));
    const qreal normalized = rough / magnitude;
    qreal factor = 1.0;
    if (normalized > 5.0) {
        factor = 10.0;
    } else if (normalized > 2.0) {
        factor = 5.0;
    } else if (normalized > 1.0) {
        factor = 2.0;
    }
    return factor * magnitude;
}

QColor PlotBackground(const theme_style::ThemePalette& theme) {
    if (theme.HasMaterial()) {
        return theme.glass_panel;
    }
    return theme.dark ? QColor(28, 28, 30) : theme.surface;
}

}  // namespace

RealtimePlotWidget::RealtimePlotWidget(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("realtime-plot"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(260, 180);
    setMouseTracking(true);
    AddSeries(QStringLiteral("Series 1"));
}

QSize RealtimePlotWidget::sizeHint() const {
    return QSize(520, 260);
}

QSize RealtimePlotWidget::minimumSizeHint() const {
    return QSize(260, 180);
}

QColor RealtimePlotWidget::SeriesColorAt(int index) const {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const QVector<QColor> palette = {theme.accent.accent,  QColor(22, 163, 74), QColor(245, 158, 11),
                                     QColor(139, 92, 246), QColor(6, 182, 212), QColor(236, 72, 153)};
    return palette.at(index % palette.size());
}

int RealtimePlotWidget::AddSeries(const QString& name, const QColor& color) {
    Series series;
    series.name = name.isEmpty() ? QStringLiteral("Series %1").arg(series_.size() + 1) : name;
    series.color = color.isValid() ? color : SeriesColorAt(static_cast<int>(series_.size()));
    series_.append(series);
    emit SeriesChanged();
    update();
    return static_cast<int>(series_.size()) - 1;
}

int RealtimePlotWidget::AddNamedSeries(const QString& name) {
    return AddSeries(name, QColor());
}

void RealtimePlotWidget::RemoveSeries(int index) {
    if (index < 0 || index >= series_.size()) {
        return;
    }
    series_.removeAt(index);
    emit SeriesChanged();
    emit SamplesChanged();
    update();
}

void RealtimePlotWidget::ClearSeries() {
    series_.clear();
    emit SeriesChanged();
    emit SamplesChanged();
    update();
}

QString RealtimePlotWidget::SeriesName(int index) const {
    return index >= 0 && index < series_.size() ? series_.at(index).name : QString();
}

QColor RealtimePlotWidget::SeriesColor(int index) const {
    return index >= 0 && index < series_.size() ? series_.at(index).color : QColor();
}

void RealtimePlotWidget::SetSeriesName(int index, const QString& name) {
    if (index < 0 || index >= series_.size()) {
        return;
    }
    series_[index].name = name;
    emit SeriesChanged();
    update();
}

void RealtimePlotWidget::SetSeriesColor(int index, const QColor& color) {
    if (index < 0 || index >= series_.size() || !color.isValid()) {
        return;
    }
    series_[index].color = color;
    emit SeriesChanged();
    update();
}

bool RealtimePlotWidget::IsSeriesVisible(int index) const {
    return index >= 0 && index < series_.size() && series_.at(index).visible;
}

void RealtimePlotWidget::SetSeriesVisible(int index, bool visible) {
    if (index < 0 || index >= series_.size() || series_[index].visible == visible) {
        return;
    }
    series_[index].visible = visible;
    emit SeriesChanged();
    update();
}

void RealtimePlotWidget::PushSample(qreal y) {
    AppendSample(0, y);
}

void RealtimePlotWidget::AppendSample(qreal y) {
    AppendSample(0, y);
}

void RealtimePlotWidget::AppendSample(int series_index, qreal y) {
    if (series_index < 0 || series_index >= series_.size()) {
        return;
    }
    Series& series = series_[series_index];
    AppendPoint(series_index, series.next_x, y);
}

void RealtimePlotWidget::AppendPoint(int series_index, qreal x, qreal y) {
    if (series_index < 0 || series_index >= series_.size()) {
        return;
    }
    Series& series = series_[series_index];
    series.points.append(QPointF(x, y));
    series.next_x = qMax(series.next_x, x + 1.0);
    if (capacity_ > 0 && series.points.size() > capacity_) {
        series.points.remove(0, series.points.size() - capacity_);
    }
    emit SamplesChanged();
    update();
}

void RealtimePlotWidget::ClearData() {
    for (Series& series : series_) {
        series.points.clear();
        series.next_x = 0.0;
    }
    emit SamplesChanged();
    update();
}

int RealtimePlotWidget::Capacity() const {
    return capacity_;
}

void RealtimePlotWidget::SetCapacity(int capacity) {
    const int bounded = qMax(0, capacity);
    if (capacity_ == bounded) {
        return;
    }
    capacity_ = bounded;
    for (Series& series : series_) {
        if (capacity_ > 0 && series.points.size() > capacity_) {
            series.points.remove(0, series.points.size() - capacity_);
        }
    }
    emit CapacityChanged();
    update();
}

int RealtimePlotWidget::SampleCount() const {
    int count = 0;
    for (const Series& series : series_) {
        count = qMax(count, static_cast<int>(series.points.size()));
    }
    return count;
}

int RealtimePlotWidget::SeriesCount() const {
    return static_cast<int>(series_.size());
}

int RealtimePlotWidget::VisibleSeriesCount() const {
    int count = 0;
    for (const Series& series : series_) {
        if (series.visible) {
            ++count;
        }
    }
    return count;
}

int RealtimePlotWidget::MaximumVisiblePoints() const {
    return maximum_visible_points_;
}

void RealtimePlotWidget::SetMaximumVisiblePoints(int count) {
    const int bounded = qMax(2, count);
    if (maximum_visible_points_ == bounded) {
        return;
    }
    maximum_visible_points_ = bounded;
    emit RangeChanged();
    update();
}

bool RealtimePlotWidget::AutoScroll() const {
    return auto_scroll_;
}

void RealtimePlotWidget::SetAutoScroll(bool enabled) {
    if (auto_scroll_ == enabled) {
        return;
    }
    auto_scroll_ = enabled;
    emit RangeChanged();
    update();
}

bool RealtimePlotWidget::AutoYRange() const {
    return auto_y_range_;
}

void RealtimePlotWidget::SetAutoYRange(bool enabled) {
    if (auto_y_range_ == enabled) {
        return;
    }
    auto_y_range_ = enabled;
    emit RangeChanged();
    update();
}

bool RealtimePlotWidget::IsGridVisible() const {
    return grid_visible_;
}

void RealtimePlotWidget::SetGridVisible(bool visible) {
    if (grid_visible_ == visible) {
        return;
    }
    grid_visible_ = visible;
    emit AppearanceChanged();
    update();
}

bool RealtimePlotWidget::IsFillVisible() const {
    return fill_visible_;
}

void RealtimePlotWidget::SetFillVisible(bool visible) {
    if (fill_visible_ == visible) {
        return;
    }
    fill_visible_ = visible;
    emit AppearanceChanged();
    update();
}

bool RealtimePlotWidget::ArePointsVisible() const {
    return points_visible_;
}

void RealtimePlotWidget::SetPointsVisible(bool visible) {
    if (points_visible_ == visible) {
        return;
    }
    points_visible_ = visible;
    emit AppearanceChanged();
    update();
}

bool RealtimePlotWidget::IsCrosshairVisible() const {
    return crosshair_visible_;
}

void RealtimePlotWidget::SetCrosshairVisible(bool visible) {
    if (crosshair_visible_ == visible) {
        return;
    }
    crosshair_visible_ = visible;
    emit AppearanceChanged();
    update();
}

bool RealtimePlotWidget::IsLegendVisible() const {
    return legend_visible_;
}

void RealtimePlotWidget::SetLegendVisible(bool visible) {
    if (legend_visible_ == visible) {
        return;
    }
    legend_visible_ = visible;
    emit AppearanceChanged();
    update();
}

bool RealtimePlotWidget::AreValueTagsVisible() const {
    return value_tags_visible_;
}

void RealtimePlotWidget::SetValueTagsVisible(bool visible) {
    if (value_tags_visible_ == visible) {
        return;
    }
    value_tags_visible_ = visible;
    emit AppearanceChanged();
    update();
}

QColor RealtimePlotWidget::CurveColor() const {
    return curve_color_;
}

void RealtimePlotWidget::SetCurveColor(const QColor& color) {
    curve_color_ = color;
    if (!series_.isEmpty()) {
        series_[0].color = color.isValid() ? color : SeriesColorAt(0);
    }
    emit AppearanceChanged();
    update();
}

void RealtimePlotWidget::SetXRange(qreal minimum, qreal maximum) {
    if (maximum <= minimum) {
        return;
    }
    auto_scroll_ = false;
    manual_x_min_ = minimum;
    manual_x_max_ = maximum;
    emit RangeChanged();
    update();
}

void RealtimePlotWidget::SetYRange(qreal minimum, qreal maximum) {
    if (maximum <= minimum) {
        return;
    }
    auto_y_range_ = false;
    manual_y_min_ = minimum;
    manual_y_max_ = maximum;
    emit RangeChanged();
    update();
}

void RealtimePlotWidget::ResetView() {
    auto_scroll_ = true;
    auto_y_range_ = true;
    emit RangeChanged();
    update();
}

QRectF RealtimePlotWidget::PlotRect() const {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    Q_UNUSED(theme)
    const qreal right_margin = value_tags_visible_ ? 78.0 : 16.0;
    return QRectF(rect()).adjusted(52.0, 12.0, -right_margin, -28.0);
}

void RealtimePlotWidget::CurrentXRange(qreal* minimum, qreal* maximum) const {
    if (!auto_scroll_) {
        *minimum = manual_x_min_;
        *maximum = manual_x_max_;
        return;
    }
    qreal x_min = 1.0e18;
    qreal x_max = -1.0e18;
    bool found = false;
    for (const Series& series : series_) {
        if (!series.visible || series.points.isEmpty()) {
            continue;
        }
        const int count = static_cast<int>(series.points.size());
        const int start = qMax(0, count - maximum_visible_points_);
        x_min = qMin(x_min, series.points.at(start).x());
        x_max = qMax(x_max, series.points.at(count - 1).x());
        found = true;
    }
    if (!found || x_max <= x_min) {
        *minimum = 0.0;
        *maximum = qMax(10.0, static_cast<qreal>(maximum_visible_points_));
        return;
    }
    *minimum = x_min;
    *maximum = x_max;
}

void RealtimePlotWidget::CurrentYRange(qreal x_minimum, qreal x_maximum, qreal* minimum, qreal* maximum) const {
    if (!auto_y_range_) {
        *minimum = manual_y_min_;
        *maximum = manual_y_max_;
        return;
    }
    qreal y_min = 1.0e18;
    qreal y_max = -1.0e18;
    bool found = false;
    for (const Series& series : series_) {
        if (!series.visible) {
            continue;
        }
        for (const QPointF& point : series.points) {
            if (point.x() < x_minimum || point.x() > x_maximum) {
                continue;
            }
            y_min = qMin(y_min, point.y());
            y_max = qMax(y_max, point.y());
            found = true;
        }
    }
    if (!found) {
        *minimum = -1.0;
        *maximum = 1.0;
        return;
    }
    if (qFuzzyCompare(y_min, y_max)) {
        const qreal offset = qMax(1.0, qAbs(y_min) * 0.1);
        y_min -= offset;
        y_max += offset;
    } else {
        const qreal padding = (y_max - y_min) * 0.12;
        y_min -= padding;
        y_max += padding;
    }
    *minimum = y_min;
    *maximum = y_max;
}

void RealtimePlotWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    DrawPlot(painter);
}

void RealtimePlotWidget::DrawPlot(QPainter& painter) {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const QRectF outer = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const QColor background = PlotBackground(theme);
    painter.setPen(QPen(theme.border, 1));
    painter.setBrush(background);
    painter.drawRoundedRect(outer, design_tokens::kRadiusMd, design_tokens::kRadiusMd);

    const QRectF plot = PlotRect();
    if (plot.width() < 20 || plot.height() < 20) {
        return;
    }
    qreal x_min = 0.0;
    qreal x_max = 1.0;
    qreal y_min = -1.0;
    qreal y_max = 1.0;
    CurrentXRange(&x_min, &x_max);
    CurrentYRange(x_min, x_max, &y_min, &y_max);
    if (qFuzzyCompare(x_min, x_max)) {
        x_max = x_min + 1.0;
    }
    if (qFuzzyCompare(y_min, y_max)) {
        y_max = y_min + 1.0;
    }

    if (grid_visible_) {
        DrawGrid(painter, plot, x_min, x_max, y_min, y_max);
    }
    DrawSeries(painter, plot, x_min, x_max, y_min, y_max);
    if (legend_visible_) {
        DrawLegend(painter, QRectF(rect()).adjusted(0, 0, 0, 0));
    }
    if (value_tags_visible_) {
        DrawValueTags(painter, plot, x_min, x_max, y_min, y_max);
    }
    if (has_hover_ && crosshair_visible_ && plot.contains(hover_position_)) {
        DrawCrosshair(painter, plot, x_min, x_max, y_min, y_max);
        DrawTooltip(painter, plot, x_min, x_max, y_min, y_max);
    }
}

void RealtimePlotWidget::DrawGrid(QPainter& painter, const QRectF& plot, qreal x_min, qreal x_max, qreal y_min,
                                  qreal y_max) {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    QColor grid = theme.border;
    grid.setAlpha(theme.dark ? 110 : 150);
    QFont tick_font = font();
    tick_font.setPixelSize(design_tokens::kFontCaption);
    painter.setFont(tick_font);

    const qreal y_step = NiceStep(y_max - y_min, 4);
    for (qreal tick = std::ceil(y_min / y_step) * y_step; tick <= y_max + y_step * 0.25; tick += y_step) {
        const qreal ratio = (tick - y_min) / (y_max - y_min);
        const qreal y = plot.bottom() - ratio * plot.height();
        painter.setPen(QPen(grid, 1));
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        painter.setPen(theme.ink_muted);
        painter.drawText(QRectF(4, y - 8, plot.left() - 10, 16), Qt::AlignRight | Qt::AlignVCenter,
                         FormatTick(tick, y_step));
    }
    const qreal x_step = NiceStep(x_max - x_min, 4);
    for (qreal tick = std::ceil(x_min / x_step) * x_step; tick <= x_max + x_step * 0.25; tick += x_step) {
        const qreal ratio = (tick - x_min) / (x_max - x_min);
        const qreal x = plot.left() + ratio * plot.width();
        painter.setPen(QPen(grid, 1, Qt::DotLine));
        painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
        painter.setPen(theme.ink_muted);
        painter.drawText(QRectF(x - 36, plot.bottom() + 6, 72, 16), Qt::AlignCenter, FormatTick(tick, x_step));
    }
}

void RealtimePlotWidget::DrawSeries(QPainter& painter, const QRectF& plot, qreal x_min, qreal x_max, qreal y_min,
                                    qreal y_max) {
    painter.save();
    painter.setClipRect(plot.adjusted(-1, -1, 1, 1));
    const qreal x_span = qMax(1e-9, x_max - x_min);
    const qreal y_span = qMax(1e-9, y_max - y_min);
    const auto map_point = [plot, x_min, x_max, y_min, y_max, x_span, y_span](const QPointF& point) {
        return QPointF(plot.left() + (point.x() - x_min) / x_span * plot.width(),
                       plot.bottom() - (point.y() - y_min) / y_span * plot.height());
    };
    const qreal baseline = plot.bottom() - (0.0 - y_min) / y_span * plot.height();
    const qreal y_zero = qBound(plot.top(), baseline, plot.bottom());

    for (const Series& series : series_) {
        if (!series.visible || series.points.isEmpty()) {
            continue;
        }
        QVector<QPointF> visible;
        visible.reserve(series.points.size());
        for (const QPointF& point : series.points) {
            if (point.x() < x_min - 1.0 || point.x() > x_max + 1.0) {
                continue;
            }
            visible.append(map_point(point));
        }
        if (visible.isEmpty()) {
            continue;
        }
        int stride = 1;
        if (visible.size() > static_cast<int>(plot.width() * 2.0)) {
            stride = qMax(1, static_cast<int>(std::ceil(visible.size() / (plot.width() * 2.0))));
        }
        QVector<QPointF> sampled;
        sampled.reserve(visible.size() / stride + 1);
        for (int i = 0; i < visible.size(); i += stride) {
            sampled.append(visible.at(i));
        }
        if (!sampled.isEmpty() && sampled.constLast() != visible.constLast()) {
            sampled.append(visible.constLast());
        }

        if (fill_visible_ && sampled.size() >= 2) {
            QPainterPath fill_path;
            fill_path.moveTo(sampled.constFirst().x(), y_zero);
            for (const QPointF& point : sampled) {
                fill_path.lineTo(point.x(), point.y());
            }
            fill_path.lineTo(sampled.constLast().x(), y_zero);
            fill_path.closeSubpath();
            QLinearGradient gradient(0, plot.top(), 0, plot.bottom());
            QColor top_color = series.color;
            top_color.setAlpha(70);
            QColor bottom_color = series.color;
            bottom_color.setAlpha(8);
            gradient.setColorAt(0.0, top_color);
            gradient.setColorAt(1.0, bottom_color);
            painter.setPen(Qt::NoPen);
            painter.setBrush(gradient);
            painter.drawPath(fill_path);
        }

        QPainterPath line_path;
        line_path.moveTo(sampled.constFirst());
        for (int i = 1; i < sampled.size(); ++i) {
            line_path.lineTo(sampled.at(i));
        }
        painter.setPen(QPen(series.color, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(line_path);

        if (points_visible_ || visible.size() <= 16) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(series.color);
            for (const QPointF& point : sampled) {
                painter.drawEllipse(point, 2.6, 2.6);
            }
        }
    }
    painter.restore();
}

void RealtimePlotWidget::DrawLegend(QPainter& painter, const QRectF& content) {
    legend_hits_.clear();
    if (series_.isEmpty()) {
        return;
    }
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    QFont legend_font = font();
    legend_font.setPixelSize(design_tokens::kFontCaption);
    painter.setFont(legend_font);
    const QFontMetrics metrics(legend_font);
    qreal x = content.left() + 12.0;
    const qreal y = content.top() + 6.0;
    const qreal row_height = 18.0;
    for (int i = 0; i < series_.size(); ++i) {
        const Series& series = series_.at(i);
        const qreal width = 16.0 + metrics.horizontalAdvance(series.name) + 12.0;
        if (x + width > content.right() - 80.0) {
            break;
        }
        const QRectF item_rect(x, y, width, row_height);
        legend_hits_.append(LegendHit{item_rect, i});
        QColor color = series.color;
        if (!series.visible) {
            color.setAlpha(90);
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawEllipse(QPointF(x + 5.0, y + row_height / 2.0), 4.0, 4.0);
        QColor text_color = series.visible ? theme.ink : theme.ink_faint;
        painter.setPen(text_color);
        painter.drawText(QRectF(x + 14.0, y, width - 14.0, row_height), Qt::AlignLeft | Qt::AlignVCenter, series.name);
        x += width;
    }
}

void RealtimePlotWidget::DrawValueTags(QPainter& painter, const QRectF& plot, qreal x_min, qreal x_max, qreal y_min,
                                       qreal y_max) {
    Q_UNUSED(x_min)
    Q_UNUSED(x_max)
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    QFont tag_font = font();
    tag_font.setPixelSize(design_tokens::kFontCaption);
    painter.setFont(tag_font);
    const qreal y_span = qMax(1e-9, y_max - y_min);
    qreal last_y = -1000.0;
    for (const Series& series : series_) {
        if (!series.visible || series.points.isEmpty()) {
            continue;
        }
        const QPointF& last = series.points.constLast();
        qreal y = plot.bottom() - (last.y() - y_min) / y_span * plot.height();
        y = qBound(plot.top() + 8.0, y, plot.bottom() - 8.0);
        if (y - last_y < 16.0) {
            y = last_y + 16.0;
        }
        last_y = y;
        painter.setPen(Qt::NoPen);
        painter.setBrush(series.color);
        painter.drawEllipse(QPointF(plot.right() + 10.0, y), 3.5, 3.5);
        painter.setPen(theme.ink_muted);
        painter.drawText(QRectF(plot.right() + 16.0, y - 8.0, 60.0, 16.0), Qt::AlignLeft | Qt::AlignVCenter,
                         FormatSample(last.y()));
    }
}

void RealtimePlotWidget::DrawCrosshair(QPainter& painter, const QRectF& plot, qreal x_min, qreal x_max, qreal y_min,
                                       qreal y_max) {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const qreal ratio = qBound<qreal>(0.0, (hover_position_.x() - plot.left()) / plot.width(), 1.0);
    const qreal data_x = x_min + ratio * (x_max - x_min);
    QColor line_color = theme.ink_muted;
    line_color.setAlpha(150);
    painter.setPen(QPen(line_color, 1, Qt::DashLine));
    painter.drawLine(QPointF(hover_position_.x(), plot.top()), QPointF(hover_position_.x(), plot.bottom()));
    const qreal x_span = qMax(1e-9, x_max - x_min);
    const qreal y_span = qMax(1e-9, y_max - y_min);
    for (const Series& series : series_) {
        if (!series.visible || series.points.isEmpty()) {
            continue;
        }
        // 按 x 最近邻找样本点
        const QPointF* nearest = nullptr;
        qreal best_distance = 1.0e18;
        for (const QPointF& point : series.points) {
            const qreal distance = qAbs(point.x() - data_x);
            if (distance < best_distance) {
                best_distance = distance;
                nearest = &point;
            }
        }
        if (nearest == nullptr) {
            continue;
        }
        const qreal px = plot.left() + (nearest->x() - x_min) / x_span * plot.width();
        const qreal py = plot.bottom() - (nearest->y() - y_min) / y_span * plot.height();
        painter.setPen(QPen(series.color, 1.5));
        painter.setBrush(PlotBackground(theme));
        painter.drawEllipse(QPointF(px, py), 4.0, 4.0);
    }
}

void RealtimePlotWidget::DrawTooltip(QPainter& painter, const QRectF& plot, qreal x_min, qreal x_max, qreal y_min,
                                     qreal y_max) {
    if (series_.isEmpty()) {
        return;
    }
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const qreal ratio = qBound<qreal>(0.0, (hover_position_.x() - plot.left()) / plot.width(), 1.0);
    const qreal data_x = x_min + ratio * (x_max - x_min);
    QStringList lines;
    lines.append(QStringLiteral("x = %1").arg(FormatSample(data_x)));
    for (const Series& series : series_) {
        if (!series.visible || series.points.isEmpty()) {
            continue;
        }
        const QPointF* nearest = nullptr;
        qreal best_distance = 1.0e18;
        for (const QPointF& point : series.points) {
            const qreal distance = qAbs(point.x() - data_x);
            if (distance < best_distance) {
                best_distance = distance;
                nearest = &point;
            }
        }
        if (nearest != nullptr && best_distance <= (x_max - x_min) * 0.05 + 1e-9) {
            lines.append(QStringLiteral("%1  %2").arg(series.name, FormatSample(nearest->y())));
        }
    }
    Q_UNUSED(y_min)
    Q_UNUSED(y_max)
    QFont tooltip_font = font();
    tooltip_font.setPixelSize(design_tokens::kFontCaption);
    painter.setFont(tooltip_font);
    const QFontMetrics metrics(tooltip_font);
    int box_width = 0;
    for (const QString& line : lines) {
        box_width = qMax(box_width, metrics.horizontalAdvance(line));
    }
    const int padding = 7;
    const int line_height = metrics.height() + 2;
    const QSizeF box_size(box_width + padding * 2, lines.size() * line_height + padding * 2);
    QPointF top_left(hover_position_.x() + 12.0, hover_position_.y() - box_size.height() - 8.0);
    if (top_left.x() + box_size.width() > width() - 6.0) {
        top_left.setX(hover_position_.x() - box_size.width() - 12.0);
    }
    if (top_left.y() < 6.0) {
        top_left.setY(hover_position_.y() + 14.0);
    }
    top_left.setX(qMax(6.0, top_left.x()));
    const QRectF box(top_left, box_size);
    painter.setPen(QPen(theme.border, 1));
    painter.setBrush(theme.dark ? QColor(45, 45, 48, 238) : QColor(255, 255, 255, 242));
    painter.drawRoundedRect(box, design_tokens::kRadiusSm, design_tokens::kRadiusSm);
    painter.setPen(theme.dark ? QColor(240, 240, 240) : QColor(31, 31, 31));
    qreal y = top_left.y() + padding;
    for (const QString& line : lines) {
        painter.drawText(QRectF(top_left.x() + padding, y, box_width, line_height), Qt::AlignLeft | Qt::AlignVCenter,
                         line);
        y += line_height;
    }
}

void RealtimePlotWidget::mouseMoveEvent(QMouseEvent* event) {
    const QRectF plot = PlotRect();
    if (dragging_ && !auto_scroll_) {
        const qreal x_span = drag_start_x_max_ - drag_start_x_min_;
        const qreal dx = event->pos().x() - drag_start_position_.x();
        const qreal shift = -dx / qMax(1.0, plot.width()) * x_span;
        manual_x_min_ = drag_start_x_min_ + shift;
        manual_x_max_ = drag_start_x_max_ + shift;
        emit RangeChanged();
        update();
        event->accept();
        return;
    }
    if (plot.contains(event->pos())) {
        has_hover_ = true;
        hover_position_ = event->pos();
    } else {
        has_hover_ = false;
    }
    update();
    QWidget::mouseMoveEvent(event);
}

void RealtimePlotWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    for (const LegendHit& hit : legend_hits_) {
        if (hit.rect.contains(event->pos()) && hit.series_index >= 0 && hit.series_index < series_.size()) {
            SetSeriesVisible(hit.series_index, !series_.at(hit.series_index).visible);
            event->accept();
            return;
        }
    }
    const QRectF plot = PlotRect();
    if (plot.contains(event->pos())) {
        qreal x_min = 0.0;
        qreal x_max = 1.0;
        CurrentXRange(&x_min, &x_max);
        drag_start_x_min_ = x_min;
        drag_start_x_max_ = x_max;
        drag_start_position_ = event->pos();
        dragging_ = true;
        if (auto_scroll_) {
            auto_scroll_ = false;
            manual_x_min_ = x_min;
            manual_x_max_ = x_max;
        }
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void RealtimePlotWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (dragging_) {
        dragging_ = false;
        unsetCursor();
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void RealtimePlotWidget::mouseDoubleClickEvent(QMouseEvent* event) {
    ResetView();
    event->accept();
}

void RealtimePlotWidget::wheelEvent(QWheelEvent* event) {
    const QRectF plot = PlotRect();
    if (!plot.contains(event->pos()) || event->angleDelta().y() == 0) {
        QWidget::wheelEvent(event);
        return;
    }
    qreal x_min = 0.0;
    qreal x_max = 1.0;
    CurrentXRange(&x_min, &x_max);
    const qreal ratio = qBound<qreal>(0.0, (event->pos().x() - plot.left()) / plot.width(), 1.0);
    const qreal pivot = x_min + ratio * (x_max - x_min);
    const qreal factor = event->angleDelta().y() > 0 ? 0.85 : 1.0 / 0.85;
    qreal new_min = pivot - (pivot - x_min) * factor;
    qreal new_max = pivot + (x_max - pivot) * factor;
    if (new_max - new_min < 1e-3) {
        new_max = new_min + 1e-3;
    }
    SetXRange(new_min, new_max);
    event->accept();
}

void RealtimePlotWidget::leaveEvent(QEvent* event) {
    has_hover_ = false;
    dragging_ = false;
    unsetCursor();
    update();
    QWidget::leaveEvent(event);
}

void RealtimePlotWidget::changeEvent(QEvent* event) {
    const QEvent::Type type = event->type();
    if (type == QEvent::PaletteChange || type == QEvent::ApplicationPaletteChange || type == QEvent::StyleChange) {
        update();
    }
    QWidget::changeEvent(event);
}
