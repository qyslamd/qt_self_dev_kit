#include "shared/chart_widget.h"

#include "shared/design_tokens.h"
#include "shared/theme_style.h"

#include <QEasingCurve>
#include <QEvent>
#include <QFontMetrics>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>
#include <QtMath>

namespace {

QJsonObject ObjectAt(const QJsonArray& array, int index) {
    return index >= 0 && index < array.size() ? array.at(index).toObject() : QJsonObject();
}

QJsonObject AxisObject(const QJsonObject& option, const QString& key, int index = 0) {
    const QJsonValue value = option.value(key);
    if (value.isArray()) {
        return ObjectAt(value.toArray(), index);
    }
    return value.toObject();
}

QStringList CategoryLabels(const QJsonObject& axis) {
    QStringList labels;
    for (const QJsonValue& value : axis.value(QStringLiteral("data")).toArray()) {
        if (value.isObject()) {
            labels.append(value.toObject().value(QStringLiteral("value")).toString());
        } else {
            labels.append(value.toVariant().toString());
        }
    }
    return labels;
}

QVector<qreal> NumericValues(const QJsonArray& array) {
    QVector<qreal> values;
    values.reserve(array.size());
    for (const QJsonValue& value : array) {
        if (value.isArray()) {
            const QJsonArray point = value.toArray();
            values.append(point.size() >= 2 ? point.at(1).toDouble() : 0.0);
        } else if (value.isObject()) {
            values.append(value.toObject().value(QStringLiteral("value")).toDouble());
        } else {
            values.append(value.toDouble());
        }
    }
    return values;
}

QVector<QPointF> PointValues(const QJsonArray& array) {
    QVector<QPointF> points;
    points.reserve(array.size());
    for (int i = 0; i < array.size(); ++i) {
        const QJsonValue value = array.at(i);
        if (value.isArray()) {
            const QJsonArray pair = value.toArray();
            if (pair.size() >= 2) {
                points.append(QPointF(pair.at(0).toDouble(), pair.at(1).toDouble()));
            }
        } else if (value.isObject()) {
            const QJsonObject object = value.toObject();
            const QJsonArray pair = object.value(QStringLiteral("value")).toArray();
            points.append(QPointF(pair.at(0).toDouble(), pair.at(1).toDouble()));
        } else {
            points.append(QPointF(i, value.toDouble()));
        }
    }
    return points;
}

QString FormatNumber(qreal value) {
    const qreal abs_value = qAbs(value);
    if (abs_value >= 1000.0) {
        return QString::number(value, 'f', 0);
    }
    if (abs_value >= 10.0) {
        return QString::number(value, 'f', 1);
    }
    return QString::number(value, 'f', 2);
}

qreal NiceStep(qreal range, int target_ticks) {
    if (range <= 0.0 || target_ticks <= 0) {
        return 1.0;
    }
    const qreal rough = range / target_ticks;
    const qreal magnitude = std::pow(10.0, std::floor(std::log10(rough)));
    const qreal normalized = rough / magnitude;
    qreal step = 1.0;
    if (normalized > 5.0) {
        step = 10.0;
    } else if (normalized > 2.0) {
        step = 5.0;
    } else if (normalized > 1.0) {
        step = 2.0;
    }
    return step * magnitude;
}

}  // namespace

ChartWidget::ChartWidget(QWidget* parent) : QWidget(parent) {
    Init();
}

ChartWidget::ChartWidget(const QJsonObject& option, QWidget* parent) : QWidget(parent), option_(option) {
    Init();
    if (!option_.isEmpty()) {
        SetOption(option_);
    }
}

void ChartWidget::Init() {
    setObjectName(QStringLiteral("chart-widget"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(240, 180);
    setMouseTracking(true);
    animation_ = new QVariantAnimation(this);
    animation_->setStartValue(0.0);
    animation_->setEndValue(1.0);
    animation_->setDuration(450);
    animation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        animation_progress_ = value.toReal();
        update();
    });
}

QSize ChartWidget::sizeHint() const {
    return QSize(420, 260);
}

QJsonObject ChartWidget::Option() const {
    return option_;
}

void ChartWidget::SetOption(const QJsonObject& option) {
    option_ = option;
    hover_regions_.clear();
    animation_->stop();
    animation_progress_ = 0.0;
    animation_->start();
    emit OptionChanged();
    update();
}

QString ChartWidget::OptionJson() const {
    return QString::fromUtf8(QJsonDocument(option_).toJson(QJsonDocument::Compact));
}

void ChartWidget::SetOptionJson(const QString& json) {
    if (json.trimmed().isEmpty()) {
        SetOption(QJsonObject());
        emit LoadFinished(true);
        return;
    }
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(json.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        emit LoadFinished(false);
        return;
    }
    SetOption(document.object());
    emit LoadFinished(true);
}

QString ChartWidget::ChartTheme() const {
    return chart_theme_;
}

void ChartWidget::SetChartTheme(const QString& theme) {
    const QString normalized = theme.trimmed().toLower();
    const QString value = normalized == QLatin1String("light") || normalized == QLatin1String("dark")
                              ? normalized
                              : QStringLiteral("auto");
    if (chart_theme_ == value) {
        return;
    }
    chart_theme_ = value;
    emit ChartThemeChanged();
    update();
}

bool ChartWidget::IsDark() const {
    if (chart_theme_ == QLatin1String("dark")) {
        return true;
    }
    if (chart_theme_ == QLatin1String("light")) {
        return false;
    }
    return theme_style::CurrentThemePalette().dark;
}

QColor ChartWidget::AccentColor() const {
    return theme_style::CurrentThemePalette().accent.accent;
}

QStringList ChartWidget::PaletteColors() const {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    return {theme.accent.accent.name(),  QColor(22, 163, 74).name(), QColor(245, 158, 11).name(),
            QColor(139, 92, 246).name(), QColor(6, 182, 212).name(), QColor(236, 72, 153).name(),
            QColor(234, 88, 12).name(),  QColor(59, 130, 246).name()};
}

ChartWidget::ParsedData ChartWidget::ParseOption() const {
    ParsedData data;
    data.title = option_.value(QStringLiteral("title")).toObject().value(QStringLiteral("text")).toString();
    data.categories = CategoryLabels(AxisObject(option_, QStringLiteral("xAxis")));
    const QJsonArray series_array = option_.value(QStringLiteral("series")).toArray();
    for (const QJsonValue& value : series_array) {
        const QJsonObject object = value.toObject();
        SeriesData series;
        series.name = object.value(QStringLiteral("name")).toString();
        series.type = object.value(QStringLiteral("type")).toString(QStringLiteral("line"));
        series.area = object.contains(QStringLiteral("areaStyle"));
        const QJsonArray raw = object.value(QStringLiteral("data")).toArray();
        series.values = NumericValues(raw);
        series.points = PointValues(raw);
        data.series.append(series);
    }
    const QJsonObject radar = option_.value(QStringLiteral("radar")).toObject();
    for (const QJsonValue& value : radar.value(QStringLiteral("indicator")).toArray()) {
        const QJsonObject indicator = value.toObject();
        data.radarIndicators.append(indicator.value(QStringLiteral("name")).toString());
        data.radarMaximums.append(qMax(0.001, indicator.value(QStringLiteral("max")).toDouble()));
    }
    return data;
}

void ChartWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    hover_regions_.clear();

    const ParsedData data = ParseOption();
    const int margin = 14;
    QRectF content = QRectF(rect()).adjusted(margin, margin, -margin, -margin);
    if (!data.title.isEmpty()) {
        QFont title_font = font();
        title_font.setPixelSize(design_tokens::kFontTitle);
        title_font.setWeight(QFont::DemiBold);
        painter.setFont(title_font);
        painter.setPen(theme_style::CurrentThemePalette().ink);
        painter.drawText(content.adjusted(0, 0, 0, -content.height() + 26), Qt::AlignLeft | Qt::AlignVCenter,
                         data.title);
        content.adjust(0, 30, 0, 0);
    }
    if (data.series.isEmpty()) {
        painter.setPen(theme_style::CurrentThemePalette().ink_muted);
        painter.drawText(content, Qt::AlignCenter, QStringLiteral("暂无图表数据"));
        return;
    }
    Render(painter, data, animation_progress_);

    if (has_hover_) {
        for (const HoverRegion& region : hover_regions_) {
            if (region.rect.contains(hover_position_)) {
                DrawTooltip(painter, region.lines, hover_position_);
                break;
            }
        }
    }
}

void ChartWidget::Render(QPainter& painter, const ParsedData& data, qreal progress) {
    const int margin = 14;
    QRectF content = QRectF(rect()).adjusted(margin, margin, -margin, -margin);
    if (!data.title.isEmpty()) {
        content.adjust(0, 30, 0, 0);
    }
    if (content.height() < 80 || content.width() < 80) {
        return;
    }
    const QString type = data.series.constFirst().type;
    if (type == QLatin1String("pie")) {
        DrawPieChart(painter, content, data, progress);
    } else if (type == QLatin1String("radar")) {
        DrawRadarChart(painter, content, data, progress);
    } else if (type == QLatin1String("gauge")) {
        DrawGauge(painter, content, data, progress);
    } else if (type == QLatin1String("heatmap")) {
        DrawHeatmap(painter, content, data, progress);
    } else {
        DrawAxisChart(painter, content, data, progress);
    }
}

void ChartWidget::DrawAxisChart(QPainter& painter, const QRectF& content, const ParsedData& data, qreal progress) {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const QStringList colors = PaletteColors();
    const bool has_legend = data.series.size() > 1;
    QRectF plot = content.adjusted(44, has_legend ? 26 : 8, -12, -24);

    qreal max_value = 0.0;
    qreal min_value = 0.0;
    for (const SeriesData& series : data.series) {
        bool is_scatter = series.type == QLatin1String("scatter");
        const int count = is_scatter ? series.points.size() : series.values.size();
        for (int i = 0; i < count; ++i) {
            const qreal value = is_scatter ? series.points.at(i).y() : series.values.at(i);
            max_value = qMax(max_value, value);
            min_value = qMin(min_value, value);
        }
    }
    if (qFuzzyCompare(max_value, min_value)) {
        max_value += 1.0;
        min_value -= 1.0;
    }
    const qreal padding = (max_value - min_value) * 0.12;
    max_value += padding;
    const bool bar_chart = data.series.constFirst().type == QLatin1String("bar");
    if (bar_chart && min_value >= 0.0) {
        min_value = 0.0;
    } else {
        min_value -= padding;
    }
    const qreal range = qMax(1e-9, max_value - min_value);

    // 图例
    if (has_legend) {
        qreal legend_x = content.left();
        QFont legend_font = font();
        legend_font.setPixelSize(design_tokens::kFontCaption);
        painter.setFont(legend_font);
        const QFontMetrics metrics(legend_font);
        for (int i = 0; i < data.series.size(); ++i) {
            const QString name =
                data.series.at(i).name.isEmpty() ? QStringLiteral("Series %1").arg(i + 1) : data.series.at(i).name;
            const QColor color(colors.at(i % colors.size()));
            const qreal width = 16 + metrics.horizontalAdvance(name) + 14;
            if (legend_x + width > content.right()) {
                break;
            }
            painter.setPen(Qt::NoPen);
            painter.setBrush(color);
            painter.drawEllipse(QPointF(legend_x + 5, content.top() + 8), 4.0, 4.0);
            painter.setPen(theme.ink_muted);
            painter.drawText(QRectF(legend_x + 14, content.top(), width - 14, 16), Qt::AlignLeft | Qt::AlignVCenter,
                             name);
            legend_x += width;
        }
    }

    // 网格与 Y 轴刻度
    QFont tick_font = font();
    tick_font.setPixelSize(design_tokens::kFontCaption);
    painter.setFont(tick_font);
    const qreal step = NiceStep(range, 4);
    const qreal first_tick = std::floor(min_value / step) * step;
    QColor grid_color = theme.border;
    grid_color.setAlpha(theme.dark ? 120 : 170);
    for (qreal tick = first_tick; tick <= max_value + step * 0.5; tick += step) {
        const qreal ratio = (tick - min_value) / range;
        const qreal y = plot.bottom() - ratio * plot.height();
        if (y < plot.top() - 1) {
            continue;
        }
        painter.setPen(QPen(grid_color, 1));
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        painter.setPen(theme.ink_muted);
        painter.drawText(QRectF(content.left(), y - 8, 40, 16), Qt::AlignRight | Qt::AlignVCenter, FormatNumber(tick));
    }

    const int category_count = data.categories.isEmpty() ? qMax(1, data.series.constFirst().values.size())
                                                         : static_cast<int>(data.categories.size());
    const qreal slot_width = plot.width() / qMax(1, category_count);
    const qreal base_y = plot.bottom() - (0.0 - min_value) / range * plot.height();
    const int visible_categories = qMin(category_count, 12);
    const int label_step = qMax(1, category_count / qMax(1, visible_categories));
    for (int i = 0; i < category_count; ++i) {
        if (i % label_step != 0) {
            continue;
        }
        const qreal center_x = plot.left() + (i + 0.5) * slot_width;
        const QString label = data.categories.isEmpty() ? QString::number(i) : data.categories.value(i);
        painter.setPen(theme.ink_muted);
        painter.drawText(QRectF(center_x - slot_width, plot.bottom() + 4, slot_width * 2, 18), Qt::AlignCenter, label);
    }

    const int series_count = static_cast<int>(data.series.size());
    for (int series_index = 0; series_index < series_count; ++series_index) {
        const SeriesData& series = data.series.at(series_index);
        const QColor color(colors.at(series_index % colors.size()));
        if (series.type == QLatin1String("bar")) {
            const qreal group_width = slot_width * 0.62;
            const qreal bar_width = group_width / qMax(1, series_count);
            for (int i = 0; i < series.values.size() && i < category_count; ++i) {
                const qreal value = series.values.at(i) * progress;
                const qreal x =
                    plot.left() + i * slot_width + (slot_width - group_width) / 2.0 + series_index * bar_width;
                const qreal y = plot.bottom() - (value - min_value) / range * plot.height();
                const QRectF bar_rect(x + 1, qMin(y, base_y), qMax(2.0, bar_width - 2.0), qAbs(base_y - y));
                painter.setPen(Qt::NoPen);
                painter.setBrush(color);
                painter.drawRoundedRect(bar_rect, 3.0, 3.0);
                hover_regions_.append(HoverRegion{
                    bar_rect,
                    {series.name.isEmpty() ? QStringLiteral("值") : series.name, FormatNumber(series.values.at(i))}});
            }
            continue;
        }

        QVector<QPointF> screen_points;
        if (series.type == QLatin1String("scatter")) {
            qreal min_x = 1.0e18;
            qreal max_x = -1.0e18;
            for (const QPointF& point : series.points) {
                min_x = qMin(min_x, point.x());
                max_x = qMax(max_x, point.x());
            }
            if (series.points.isEmpty()) {
                continue;
            }
            const qreal x_span = qMax(1e-9, max_x - min_x);
            for (const QPointF& point : series.points) {
                const qreal x = plot.left() + (point.x() - min_x) / x_span * plot.width();
                const qreal y = plot.bottom() - (point.y() * progress - min_value) / range * plot.height();
                const QPointF screen(x, y);
                painter.setPen(Qt::NoPen);
                painter.setBrush(color);
                painter.drawEllipse(screen, 4.0, 4.0);
                hover_regions_.append(
                    HoverRegion{QRectF(screen.x() - 7, screen.y() - 7, 14, 14),
                                {series.name.isEmpty() ? QStringLiteral("点") : series.name, FormatNumber(point.y())}});
            }
            continue;
        }

        for (int i = 0; i < series.values.size() && i < category_count; ++i) {
            const qreal x = plot.left() + (i + 0.5) * slot_width;
            const qreal y = plot.bottom() - (series.values.at(i) * progress - min_value) / range * plot.height();
            screen_points.append(QPointF(x, y));
        }
        if (screen_points.isEmpty()) {
            continue;
        }
        if (series.area || QLatin1String("line") == series.type) {
            if (series.area) {
                QPainterPath fill_path;
                fill_path.moveTo(screen_points.constFirst().x(), base_y);
                for (const QPointF& point : screen_points) {
                    fill_path.lineTo(point.x(), point.y());
                }
                fill_path.lineTo(screen_points.constLast().x(), base_y);
                fill_path.closeSubpath();
                QColor fill = color;
                fill.setAlpha(46);
                painter.setPen(Qt::NoPen);
                painter.setBrush(fill);
                painter.drawPath(fill_path);
            }
        }
        QPainterPath line_path;
        line_path.moveTo(screen_points.constFirst());
        for (int i = 1; i < screen_points.size(); ++i) {
            line_path.lineTo(screen_points.at(i));
        }
        painter.setPen(QPen(color, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(line_path);
        for (int i = 0; i < screen_points.size(); ++i) {
            const QPointF point = screen_points.at(i);
            if (series.points.size() > 0) {
                painter.setPen(Qt::NoPen);
                painter.setBrush(color);
                painter.drawEllipse(point, 3.4, 3.4);
            }
            hover_regions_.append(HoverRegion{
                QRectF(point.x() - 8, point.y() - 8, 16, 16),
                {series.name.isEmpty() ? QStringLiteral("值") : series.name, FormatNumber(series.values.at(i))}});
        }
    }
}

void ChartWidget::DrawPieChart(QPainter& painter, const QRectF& content, const ParsedData& data, qreal progress) {
    const SeriesData& series = data.series.constFirst();
    const QJsonArray raw =
        option_.value(QStringLiteral("series")).toArray().at(0).toObject().value(QStringLiteral("data")).toArray();
    struct Slice {
        QString name;
        qreal value = 0.0;
    };
    QVector<Slice> slices;
    qreal total = 0.0;
    for (int i = 0; i < raw.size(); ++i) {
        Slice slice;
        if (raw.at(i).isObject()) {
            slice.name = raw.at(i).toObject().value(QStringLiteral("name")).toString();
            slice.value = raw.at(i).toObject().value(QStringLiteral("value")).toDouble();
        } else {
            slice.name = data.categories.value(i, QStringLiteral("项 %1").arg(i + 1));
            slice.value = raw.at(i).toDouble();
        }
        total += slice.value;
        slices.append(slice);
    }
    if (total <= 0.0) {
        return;
    }
    const QStringList colors = PaletteColors();
    const qreal side = qMin(content.width() * 0.62, content.height());
    const QRectF pie_rect(content.left() + (content.width() * 0.62 - side) / 2.0, content.center().y() - side / 2.0,
                          side, side);
    const QRectF arc_rect = pie_rect.adjusted(4, 4, -4, -4);

    qreal start_angle = 90.0;
    for (int i = 0; i < slices.size(); ++i) {
        const qreal span = slices.at(i).value / total * 360.0 * progress;
        if (span <= 0.01) {
            continue;
        }
        const QColor color(colors.at(i % colors.size()));
        QPainterPath slice_path;
        slice_path.moveTo(arc_rect.center());
        slice_path.arcTo(arc_rect, start_angle, -span);
        slice_path.closeSubpath();
        painter.setPen(QPen(theme_style::CurrentThemePalette().surface, 1.5));
        painter.setBrush(color);
        painter.drawPath(slice_path);
        hover_regions_.append(HoverRegion{slice_path.boundingRect(),
                                          {slices.at(i).name, FormatNumber(slices.at(i).value),
                                           QStringLiteral("%1%").arg(slices.at(i).value / total * 100.0, 0, 'f', 1)}});
        start_angle -= span;
    }
    // 圆环镂空
    const qreal hole = side * 0.26;
    painter.setPen(Qt::NoPen);
    painter.setBrush(IsDark() ? QColor(32, 32, 32) : QColor(255, 255, 255));
    painter.drawEllipse(pie_rect.center(), hole, hole);

    // 右侧图例
    const qreal legend_left = content.left() + content.width() * 0.64;
    QFont legend_font = font();
    legend_font.setPixelSize(design_tokens::kFontCaption);
    painter.setFont(legend_font);
    const qreal row_height = 24.0;
    const qreal top = content.center().y() - slices.size() * row_height / 2.0;
    for (int i = 0; i < slices.size(); ++i) {
        const QColor color(colors.at(i % colors.size()));
        const qreal y = top + i * row_height;
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawEllipse(QPointF(legend_left + 5, y + row_height / 2.0), 4.5, 4.5);
        painter.setPen(theme_style::CurrentThemePalette().ink);
        painter.drawText(QRectF(legend_left + 16, y, content.right() - legend_left - 16, row_height),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral("%1  %2").arg(slices.at(i).name, FormatNumber(slices.at(i).value)));
    }
}

void ChartWidget::DrawRadarChart(QPainter& painter, const QRectF& content, const ParsedData& data, qreal progress) {
    if (data.radarIndicators.isEmpty()) {
        return;
    }
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const QStringList colors = PaletteColors();
    const qreal side = qMin(content.width(), content.height()) * 0.74;
    const QPointF center = content.center();
    const int axes = static_cast<int>(data.radarIndicators.size());
    const auto point_at = [center, side, axes](int index, qreal ratio) {
        const qreal angle = -M_PI / 2.0 + index * 2.0 * M_PI / axes;
        return QPointF(center.x() + std::cos(angle) * side / 2.0 * ratio,
                       center.y() + std::sin(angle) * side / 2.0 * ratio);
    };
    QColor grid = theme.border;
    for (int ring = 1; ring <= 4; ++ring) {
        QPolygonF polygon;
        for (int i = 0; i < axes; ++i) {
            polygon << point_at(i, ring / 4.0);
        }
        painter.setPen(QPen(grid, 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawPolygon(polygon);
    }
    QFont label_font = font();
    label_font.setPixelSize(design_tokens::kFontCaption);
    painter.setFont(label_font);
    for (int i = 0; i < axes; ++i) {
        painter.setPen(QPen(grid, 1));
        painter.drawLine(center, point_at(i, 1.0));
        painter.setPen(theme.ink_muted);
        const QPointF label_point = point_at(i, 1.14);
        const QRectF label_rect(label_point.x() - 36, label_point.y() - 10, 72, 20);
        painter.drawText(label_rect, Qt::AlignCenter, data.radarIndicators.at(i));
    }
    for (int series_index = 0; series_index < data.series.size(); ++series_index) {
        const SeriesData& series = data.series.at(series_index);
        const QColor color(colors.at(series_index % colors.size()));
        QPolygonF polygon;
        for (int i = 0; i < axes; ++i) {
            const qreal max_value = data.radarMaximums.value(i, 1.0);
            const qreal value = series.values.value(i) * progress;
            polygon << point_at(i, qBound<qreal>(0.0, value / max_value, 1.0));
        }
        QColor fill = color;
        fill.setAlpha(56);
        painter.setPen(QPen(color, 2));
        painter.setBrush(fill);
        painter.drawPolygon(polygon);
    }
}

void ChartWidget::DrawGauge(QPainter& painter, const QRectF& content, const ParsedData& data, qreal progress) {
    const QJsonArray data_array =
        option_.value(QStringLiteral("series")).toArray().at(0).toObject().value(QStringLiteral("data")).toArray();
    const QJsonValue first_value = data_array.isEmpty() ? QJsonValue() : data_array.at(0);
    const qreal value = first_value.isObject() ? first_value.toObject().value(QStringLiteral("value")).toDouble()
                                               : first_value.toDouble();
    qreal maximum = 100.0;
    if (option_.value(QStringLiteral("series")).toArray().size() > 0) {
        const QJsonObject series_obj = option_.value(QStringLiteral("series")).toArray().at(0).toObject();
        if (series_obj.contains(QStringLiteral("max"))) {
            maximum = qMax(0.001, series_obj.value(QStringLiteral("max")).toDouble());
        }
    }
    const qreal side = qMin(content.width(), content.height()) * 0.82;
    const QRectF arc_rect(content.center().x() - side / 2.0, content.center().y() - side / 2.0, side, side);
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const QColor track = theme.dark ? QColor(255, 255, 255, 38) : QColor(0, 0, 0, 28);
    const qreal pen_width = qMax(8.0, side * 0.08);
    painter.setPen(QPen(track, pen_width, Qt::SolidLine, Qt::RoundCap));
    painter.setBrush(Qt::NoBrush);
    painter.drawArc(arc_rect.adjusted(pen_width, pen_width, -pen_width, -pen_width), 210 * 16, -240 * 16);
    const qreal ratio = qBound<qreal>(0.0, value / maximum, 1.0) * progress;
    painter.setPen(QPen(AccentColor(), pen_width, Qt::SolidLine, Qt::RoundCap));
    painter.drawArc(arc_rect.adjusted(pen_width, pen_width, -pen_width, -pen_width), 210 * 16,
                    qRound(-240.0 * ratio * 16));
    QFont value_font = font();
    value_font.setPixelSize(design_tokens::kFontHeading);
    value_font.setWeight(QFont::DemiBold);
    painter.setFont(value_font);
    painter.setPen(theme.ink);
    painter.drawText(content, Qt::AlignCenter, FormatNumber(value * progress));
}

void ChartWidget::DrawHeatmap(QPainter& painter, const QRectF& content, const ParsedData& data, qreal progress) {
    const QStringList colors = PaletteColors();
    const QJsonArray raw =
        option_.value(QStringLiteral("series")).toArray().at(0).toObject().value(QStringLiteral("data")).toArray();
    if (raw.isEmpty()) {
        return;
    }
    int max_x = 0;
    int max_y = 0;
    qreal max_value = 0.0;
    for (const QJsonValue& value : raw) {
        const QJsonArray cell = value.toArray();
        if (cell.size() >= 3) {
            max_x = qMax(max_x, cell.at(0).toInt());
            max_y = qMax(max_y, cell.at(1).toInt());
            max_value = qMax(max_value, cell.at(2).toDouble());
        }
    }
    const int columns = qMax(1, data.categories.size() > 0 ? static_cast<int>(data.categories.size()) : max_x + 1);
    const int rows = qMax(1, max_y + 1);
    const QRectF plot = content.adjusted(30, 8, -8, -22);
    const qreal cell_w = plot.width() / columns;
    const qreal cell_h = plot.height() / rows;
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const QColor accent = AccentColor();
    for (const QJsonValue& value : raw) {
        const QJsonArray cell = value.toArray();
        if (cell.size() < 3) {
            continue;
        }
        const int x = cell.at(0).toInt();
        const int y = cell.at(1).toInt();
        const qreal ratio = max_value > 0.0 ? qBound<qreal>(0.0, cell.at(2).toDouble() / max_value, 1.0) : 0.0;
        QColor color = accent;
        color.setAlpha(qRound(30.0 + ratio * 200.0 * progress));
        const QRectF rect(plot.left() + x * cell_w + 1, plot.top() + y * cell_h + 1, cell_w - 2, cell_h - 2);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawRoundedRect(rect, 3, 3);
        hover_regions_.append(
            HoverRegion{rect, {QStringLiteral("%1, %2").arg(x).arg(y), FormatNumber(cell.at(2).toDouble())}});
    }
    QFont tick_font = font();
    tick_font.setPixelSize(design_tokens::kFontCaption);
    painter.setFont(tick_font);
    painter.setPen(theme.ink_muted);
    for (int x = 0; x < columns; ++x) {
        const QString label = data.categories.isEmpty() ? QString::number(x) : data.categories.value(x);
        painter.drawText(QRectF(plot.left() + x * cell_w, plot.bottom() + 3, cell_w, 18), Qt::AlignCenter, label);
    }
    for (int y = 0; y < rows; ++y) {
        painter.drawText(QRectF(content.left(), plot.top() + y * cell_h, 26, cell_h), Qt::AlignRight | Qt::AlignVCenter,
                         QString::number(y));
    }
}

void ChartWidget::DrawTooltip(QPainter& painter, const QStringList& lines, const QPointF& anchor) const {
    if (lines.isEmpty()) {
        return;
    }
    QFont tooltip_font = font();
    tooltip_font.setPixelSize(design_tokens::kFontCaption);
    painter.setFont(tooltip_font);
    const QFontMetrics metrics(tooltip_font);
    int box_width = 0;
    for (const QString& line : lines) {
        box_width = qMax(box_width, metrics.horizontalAdvance(line));
    }
    const int padding = 8;
    const int line_height = metrics.height() + 2;
    const QSizeF box_size(box_width + padding * 2, lines.size() * line_height + padding * 2);
    QPointF top_left(anchor.x() + 12, anchor.y() - box_size.height() - 8);
    if (top_left.x() + box_size.width() > width() - 6) {
        top_left.setX(width() - box_size.width() - 6);
    }
    if (top_left.y() < 6) {
        top_left.setY(anchor.y() + 16);
    }
    top_left.setX(qMax(6.0, top_left.x()));
    const QRectF box(top_left, box_size);
    const bool dark = IsDark();
    QColor background = dark ? QColor(45, 45, 48, 238) : QColor(255, 255, 255, 242);
    painter.setPen(QPen(theme_style::CurrentThemePalette().border, 1));
    painter.setBrush(background);
    painter.drawRoundedRect(box, design_tokens::kRadiusSm, design_tokens::kRadiusSm);
    painter.setPen(dark ? QColor(240, 240, 240) : QColor(31, 31, 31));
    qreal y = top_left.y() + padding;
    for (const QString& line : lines) {
        painter.drawText(QRectF(top_left.x() + padding, y, box_width, line_height), Qt::AlignLeft | Qt::AlignVCenter,
                         line);
        y += line_height;
    }
}

void ChartWidget::mouseMoveEvent(QMouseEvent* event) {
    hover_position_ = event->pos();
    has_hover_ = true;
    update();
    QWidget::mouseMoveEvent(event);
}

void ChartWidget::leaveEvent(QEvent* event) {
    has_hover_ = false;
    update();
    QWidget::leaveEvent(event);
}

void ChartWidget::changeEvent(QEvent* event) {
    const QEvent::Type type = event->type();
    if (type == QEvent::PaletteChange || type == QEvent::ApplicationPaletteChange) {
        update();
    }
    QWidget::changeEvent(event);
}
