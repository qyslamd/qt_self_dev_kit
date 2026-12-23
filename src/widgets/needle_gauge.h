#ifndef QWIDGET_NEW_UI_SHARED_NEEDLE_GAUGE_H_
#define QWIDGET_NEW_UI_SHARED_NEEDLE_GAUGE_H_

#include "qt_self_dev_kit_export.h"
#include "widgets/gauge_base.h"

#include <QColor>

// 经典指针式仪表盘：外圈刻度 + 270° 轨道弧 + 渐变进度弧 + 指针 + 中心毂 + 数值。
// 通用功能由 GaugeBase 提供。
class QT_SELF_DEV_KIT_API NeedleGauge : public GaugeBase {
    Q_OBJECT
public:
    explicit NeedleGauge(QWidget* parent = nullptr);

    // ---- 刻度 ----
    void SetScaleMajor(int count);
    int ScaleMajor() const;
    void SetScaleMinor(int count);
    int ScaleMinor() const;

    // ---- 角度（从 3 点钟顺时针）----
    void SetStartAngle(int deg);
    int StartAngle() const;
    void SetSweepAngle(int deg);
    int SweepAngle() const;

    // ---- 警戒区 ----
    // 大于该值的刻度与指针头着色为警告色；<= min 时禁用
    void SetWarnFrom(double value);
    double WarnFrom() const;

    // ---- 表盘配色 ----
    void SetTrackColor(const QColor& color);
    QColor TrackColor() const;
    void SetProgressColors(const QColor& from, const QColor& to);
    QColor ProgressFromColor() const;
    QColor ProgressToColor() const;
    void SetScaleColor(const QColor& color);
    QColor ScaleColor() const;
    void SetWarnColor(const QColor& color);
    QColor WarnColor() const;
    void SetNeedleColor(const QColor& color);
    QColor NeedleColor() const;
    void SetHubColor(const QColor& color);
    QColor HubColor() const;
    void SetTextColor(const QColor& color);
    QColor TextColor() const;

protected:
    void DrawGauge(QPainter* painter) override;
    void ApplyPresetColors(Preset preset) override;

    // 可见内容到刻度外沿为止（直径约 176），比基类默认的 200 收紧一圈
    int DesignExtent() const override;

private:
    struct Colors {
        QColor track;
        QColor progress_from;
        QColor progress_to;
        QColor scale;
        QColor warn;
        QColor needle;
        QColor hub;
        QColor text;
    };

    Colors ResolveColors() const;

    void DrawScale(QPainter* painter, const Colors& colors);
    void DrawTrack(QPainter* painter, const Colors& colors);
    void DrawProgress(QPainter* painter, const Colors& colors);
    void DrawNeedle(QPainter* painter, const Colors& colors);
    void DrawHub(QPainter* painter, const Colors& colors);
    void DrawValue(QPainter* painter, const Colors& colors);

    int scale_major_ = 10;
    int scale_minor_ = 10;
    int start_angle_ = 135;
    int sweep_angle_ = 270;
    double warn_from_ = 80.0;

    QColor track_color_;
    QColor progress_from_;
    QColor progress_to_;
    QColor scale_color_;
    QColor warn_color_;
    QColor needle_color_;
    QColor hub_color_;
    QColor text_color_;
};

#endif  // QWIDGET_NEW_UI_SHARED_NEEDLE_GAUGE_H_
