#include "bar_chart.h"

#include "style/style_sheet.h"

#include <QLocale>
#include <QPainter>
#include <QPainterPath>

namespace {

constexpr qreal kAxisMax = 8000.0;
constexpr int kLeftMargin = 52;
constexpr int kRightMargin = 8;
constexpr int kTopMargin = 26;
constexpr int kBottomMargin = 22;

}  // namespace

BarChart::BarChart(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(220);
}

void BarChart::SetValues(const QVector<qreal>& values, int highlight_index) {
    values_ = values;
    highlight_index_ = highlight_index;
    update();
}

void BarChart::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    if (values_.isEmpty()) {
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QPalette pal = palette();
    const QColor text_color = pal.color(QPalette::Text);
    QColor grid_color = pal.color(QPalette::Mid);
    grid_color.setAlpha(110);
    const AccentPalette accent = CurrentAccentPalette();

    const QRectF plot(kLeftMargin, kTopMargin, width() - kLeftMargin - kRightMargin,
                      height() - kTopMargin - kBottomMargin);
    if (plot.width() <= 0 || plot.height() <= 0) {
        return;
    }

    // 水平网格 + 纵轴刻度
    QFont axis_font = painter.font();
    axis_font.setPointSizeF(8.0);
    painter.setFont(axis_font);
    for (int i = 0; i <= 4; ++i) {
        const qreal y = plot.bottom() - plot.height() * i / 4.0;
        painter.setPen(QPen(grid_color, 1));
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        painter.setPen(text_color);
        const QString label = QStringLiteral("$%1").arg(QLocale().toString(static_cast<qlonglong>(kAxisMax * i / 4.0)));
        painter.drawText(QRectF(0, y - 9, kLeftMargin - 10, 18), Qt::AlignRight | Qt::AlignVCenter, label);
    }

    // 柱体与横轴序号
    const int count = values_.size();
    const qreal slot = plot.width() / count;
    const qreal bar_width = qMin<qreal>(30.0, slot * 0.55);
    QColor base_color = accent.accent;
    base_color.setAlpha(70);

    for (int i = 0; i < count; ++i) {
        const qreal value = qBound<qreal>(0.0, values_[i], kAxisMax);
        const qreal bar_height = plot.height() * value / kAxisMax;
        const QRectF bar(plot.left() + slot * i + (slot - bar_width) / 2.0, plot.bottom() - bar_height, bar_width,
                         bar_height);

        painter.setPen(Qt::NoPen);
        painter.setBrush(i == highlight_index_ ? QBrush(accent.accent) : QBrush(base_color));
        painter.drawRoundedRect(bar, 4, 4);

        painter.setPen(text_color);
        painter.drawText(QRectF(plot.left() + slot * i, plot.bottom() + 4, slot, kBottomMargin - 4),
                         Qt::AlignHCenter | Qt::AlignTop, QString::number(i + 1));
    }

    // 高亮柱顶部的数值气泡
    if (highlight_index_ >= 0 && highlight_index_ < count) {
        const qreal bar_height = plot.height() * qBound<qreal>(0.0, values_[highlight_index_], kAxisMax) / kAxisMax;
        const qreal center_x = plot.left() + slot * highlight_index_ + slot / 2.0;
        const QString text =
            QStringLiteral("$%1").arg(QLocale().toString(static_cast<qlonglong>(values_[highlight_index_])));
        const qreal bubble_width = painter.fontMetrics().horizontalAdvance(text) + 20;
        const qreal bubble_height = 22;
        const qreal bubble_y = qMax<qreal>(0.0, plot.bottom() - bar_height - bubble_height - 6);
        const QRectF bubble(center_x - bubble_width / 2.0, bubble_y, bubble_width, bubble_height);

        QPainterPath path;
        path.addRoundedRect(bubble, 6, 6);
        painter.setPen(Qt::NoPen);
        painter.setBrush(accent.accent);
        painter.drawPath(path);

        painter.setPen(accent.text);
        painter.drawText(bubble, Qt::AlignCenter, text);
    }
}
