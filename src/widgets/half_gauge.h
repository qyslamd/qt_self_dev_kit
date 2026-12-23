#ifndef QWIDGET_NEW_UI_SHARED_HALF_GAUGE_H_
#define QWIDGET_NEW_UI_SHARED_HALF_GAUGE_H_

#include "qt_self_dev_kit_export.h"
#include "widgets/gauge_base.h"

#include <QColor>

// 工业半圆仪表盘：180° 弧 + 外圈刻度 + 指示点 + 中心数值。
// 起点在 9 点钟方向，顺时针扫到 3 点钟，弧在水平轴上方。通用功能由 GaugeBase 提供。
class QT_SELF_DEV_KIT_API HalfGauge : public GaugeBase {
    Q_OBJECT
public:
    explicit HalfGauge(QWidget* parent = nullptr);

    // ---- 弧几何 ----
    void SetRingRadius(qreal radius);
    qreal RingRadius() const;
    void SetRingWidth(qreal width);
    qreal RingWidth() const;

    // ---- 刻度 ----
    void SetTickCount(int count);
    int TickCount() const;
    void SetTickInnerRadius(qreal radius);
    qreal TickInnerRadius() const;
    void SetTickOuterRadius(qreal radius);
    qreal TickOuterRadius() const;

    // ---- 指示点 ----
    void SetDotRadius(qreal radius);
    qreal DotRadius() const;

    // ---- 中心数值 ----
    void SetValueFontSize(int px);
    int ValueFontSize() const;

    // ---- 发光 ----
    void SetGlowEnabled(bool enabled);
    bool IsGlowEnabled() const;

    // ---- 配色 ----
    void SetTrackColor(const QColor& color);
    QColor TrackColor() const;
    void SetProgressColors(const QColor& from, const QColor& to);
    QColor ProgressFromColor() const;
    QColor ProgressToColor() const;
    void SetTickColor(const QColor& color);
    QColor TickColor() const;
    void SetDotFillColor(const QColor& color);
    QColor DotFillColor() const;
    void SetDotOutlineColor(const QColor& color);
    QColor DotOutlineColor() const;
    void SetTextColor(const QColor& color);
    QColor TextColor() const;

protected:
    void DrawGauge(QPainter* painter) override;
    void ApplyPresetColors(Preset preset) override;

    // 半圆横向占两倍于纵向（约 2:1）：DesignExtent 取纵向跨度，尺寸提示按 2:1 给出。
    int DesignExtent() const override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

private:
    struct Colors {
        QColor track;
        QColor progress_from;
        QColor progress_to;
        QColor tick;
        QColor dot_fill;
        QColor dot_outline;
        QColor text;
    };

    Colors ResolveColors() const;

    void DrawTrack(QPainter* painter, const Colors& colors);
    void DrawProgress(QPainter* painter, const Colors& colors);
    void DrawTicks(QPainter* painter, const Colors& colors);
    void DrawDot(QPainter* painter, const Colors& colors);
    void DrawValue(QPainter* painter, const Colors& colors);

    qreal ring_radius_ = 78.0;
    qreal ring_width_ = 12.0;
    int tick_count_ = 10;
    qreal tick_inner_radius_ = 86.0;
    qreal tick_outer_radius_ = 94.0;
    qreal dot_radius_ = 7.0;
    int value_font_size_ = 34;
    bool glow_enabled_ = true;

    QColor track_color_;
    QColor progress_from_;
    QColor progress_to_;
    QColor tick_color_;
    QColor dot_fill_color_;
    QColor dot_outline_color_;
    QColor text_color_;
};

#endif  // QWIDGET_NEW_UI_SHARED_HALF_GAUGE_H_
