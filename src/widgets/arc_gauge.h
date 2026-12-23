#ifndef QWIDGET_NEW_UI_SHARED_ARC_GAUGE_H_
#define QWIDGET_NEW_UI_SHARED_ARC_GAUGE_H_

#include "qt_self_dev_kit_export.h"
#include "widgets/gauge_base.h"

#include <QColor>

// 模拟圆弧表盘：外圈环 + 弧带 + 刻度盘 + 指针 + 中央数值。
// 通用功能（值/量程/预设/背景边框/动画）由 GaugeBase 提供。
class QT_SELF_DEV_KIT_API ArcGauge : public GaugeBase {
    Q_OBJECT
public:
    enum class PieStyle {
        Three,
        Current,
    };
    Q_ENUM(PieStyle)
    enum class PointerStyle {
        Circle,
        Indicator,
        IndicatorR,
        Triangle,
    };
    Q_ENUM(PointerStyle)

    explicit ArcGauge(QWidget* parent = nullptr);

    // ---- 刻度与角度 ----
    void SetScaleMajor(int scale_major);
    int ScaleMajor() const;
    void SetScaleMinor(int scale_minor);
    int ScaleMinor() const;
    void SetStartAngle(int start_angle);
    int StartAngle() const;
    void SetEndAngle(int end_angle);
    int EndAngle() const;

    // ---- 样式 ----
    void SetPointerStyle(PointerStyle style);
    PointerStyle GetPointerStyle() const;
    void SetPieStyle(PieStyle style);
    PieStyle GetPieStyle() const;

    // ---- 盘面配色 ----
    void SetRingColor(const QColor& color);
    QColor RingColor() const;
    void SetFaceColor(const QColor& color);
    QColor FaceColor() const;
    void SetScaleColor(const QColor& color);
    QColor ScaleColor() const;
    void SetPointerColor(const QColor& color);
    QColor PointerColor() const;
    void SetTextColor(const QColor& color);
    QColor TextColor() const;
    void SetBandColors(const QColor& start, const QColor& mid, const QColor& end);
    QColor BandStartColor() const;
    QColor BandMidColor() const;
    QColor BandEndColor() const;

protected:
    void DrawGauge(QPainter* painter) override;
    void ApplyPresetColors(Preset preset) override;

private:
    struct Colors {
        QColor ring;
        QColor face;
        QColor band_start;
        QColor band_mid;
        QColor band_end;
        QColor scale;
        QColor pointer;
        QColor text;
    };

    Colors ResolveColors() const;

    void DrawOuterCircle(QPainter* painter, const Colors& colors);
    void DrawInnerCircle(QPainter* painter, const Colors& colors);
    void DrawColorPie(QPainter* painter, const Colors& colors);
    void DrawCoverCircle(QPainter* painter, const Colors& colors);
    void DrawScale(QPainter* painter, const Colors& colors);
    void DrawScaleNum(QPainter* painter, const Colors& colors);
    void DrawPointerCircle(QPainter* painter, const Colors& colors);
    void DrawPointerIndicator(QPainter* painter, const Colors& colors);
    void DrawPointerIndicatorR(QPainter* painter, const Colors& colors);
    void DrawPointerTriangle(QPainter* painter, const Colors& colors);
    void DrawRoundCircle(QPainter* painter, const Colors& colors);
    void DrawCenterCircle(QPainter* painter, const Colors& colors);
    void DrawValue(QPainter* painter, const Colors& colors);

    int scale_major_ = 10;
    int scale_minor_ = 10;
    int start_angle_ = 45;
    int end_angle_ = 45;

    PieStyle pie_style_ = PieStyle::Three;
    PointerStyle pointer_style_ = PointerStyle::Indicator;

    // 无效颜色表示跟随当前主题；显式 SetXxxColor 后使用覆盖值
    QColor ring_color_;
    QColor face_color_;
    QColor band_start_;
    QColor band_mid_;
    QColor band_end_;
    QColor scale_color_;
    QColor pointer_color_;
    QColor text_color_;
};

#endif  // QWIDGET_NEW_UI_SHARED_ARC_GAUGE_H_
