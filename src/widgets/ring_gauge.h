#ifndef QWIDGET_NEW_UI_SHARED_RING_GAUGE_H_
#define QWIDGET_NEW_UI_SHARED_RING_GAUGE_H_

#include "qt_self_dev_kit_export.h"
#include "widgets/gauge_base.h"

#include <QColor>
#include <QString>

// 圆环式仪表盘：单圆环轨道 + 双色渐变进度弧 + 中心大数值 + 底部说明文字。
// 起点在 12 点钟方向，顺时针生长。通用功能由 GaugeBase 提供。
class QT_SELF_DEV_KIT_API RingGauge : public GaugeBase {
    Q_OBJECT
public:
    explicit RingGauge(QWidget* parent = nullptr);

    // ---- 环几何 ----
    void SetRingRadius(qreal radius);
    qreal RingRadius() const;
    void SetRingWidth(qreal width);
    qreal RingWidth() const;

    // ---- 中心文字 ----
    void SetCaption(const QString& text);
    QString Caption() const;
    void SetValueFontSize(int px);
    int ValueFontSize() const;
    void SetCaptionFontSize(int px);
    int CaptionFontSize() const;

    // ---- 配色 ----
    void SetTrackColor(const QColor& color);
    QColor TrackColor() const;
    void SetProgressColors(const QColor& from, const QColor& to);
    QColor ProgressFromColor() const;
    QColor ProgressToColor() const;
    void SetTextColor(const QColor& color);
    QColor TextColor() const;
    void SetCaptionColor(const QColor& color);
    QColor CaptionColor() const;

protected:
    void DrawGauge(QPainter* painter) override;
    void ApplyPresetColors(Preset preset) override;

private:
    struct Colors {
        QColor track;
        QColor progress_from;
        QColor progress_to;
        QColor text;
        QColor caption;
    };

    Colors ResolveColors() const;

    void DrawTrack(QPainter* painter, const Colors& colors);
    void DrawProgress(QPainter* painter, const Colors& colors);
    void DrawValue(QPainter* painter, const Colors& colors);
    void DrawCaption(QPainter* painter, const Colors& colors);

    qreal ring_radius_ = 75.0;
    qreal ring_width_ = 14.0;

    QString caption_;
    int value_font_size_ = 42;
    int caption_font_size_ = 11;

    QColor track_color_;
    QColor progress_from_;
    QColor progress_to_;
    QColor text_color_;
    QColor caption_color_;
};

#endif  // QWIDGET_NEW_UI_SHARED_RING_GAUGE_H_
