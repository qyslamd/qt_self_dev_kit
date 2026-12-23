#ifndef QWIDGET_NEW_UI_SHARED_GAUGE_BASE_H_
#define QWIDGET_NEW_UI_SHARED_GAUGE_BASE_H_

#include "qt_self_dev_kit_export.h"

#include <QColor>
#include <QSize>
#include <QString>
#include <QWidget>

class QPainter;
class QPaintEvent;
class QVariantAnimation;

// 仪表盘基类：统一管理数值/量程、设计坐标系缩放、控件背景边框、
// 内置配色预设、值动画。派生类只需实现：
//   DrawGauge          —— 在设计坐标系下绘制表盘
//   ApplyPresetColors  —— 把 Preset 映射到本类配色成员
//
// 设计坐标系：以控件中心为原点，设计直径 DesignExtent()（默认 200）。
// 派生类在 DrawGauge 中以 [-extent/2, +extent/2] 为有效绘制区。
// Preset::Default 会清空具体配色，由绘制时从当前主题令牌解析。
class QT_SELF_DEV_KIT_API GaugeBase : public QWidget {
    Q_OBJECT
    Q_PROPERTY(double value READ Value WRITE SetValue NOTIFY ValueChanged)
    Q_PROPERTY(int animationDuration READ AnimationDuration WRITE SetAnimationDuration)
    Q_PROPERTY(bool animationEnabled READ IsAnimationEnabled WRITE SetAnimationEnabled)
public:
    // 内置风格预设。Default 跟随当前主题；其余为独立配色风格。
    enum class Preset {
        Default,
        SoftLight,
        DarkSlate,
        NeonNight,
        FlameOrange,
        ElectricBlue,
        CyberPink,
        WarningYellow,
        VenomGreen,
    };
    Q_ENUM(Preset)

    explicit GaugeBase(QWidget* parent = nullptr);
    ~GaugeBase() override;

    // ---- 数值与量程 ----
    void SetValue(double value);
    double Value() const;
    void ResetValue();
    void SetRange(double min_value, double max_value);
    double Minimum() const;
    double Maximum() const;

    // ---- 显示 ----
    void SetPrecision(int precision);
    int Precision() const;
    void SetSuffix(const QString& suffix);
    QString Suffix() const;

    // ---- 预设风格 ----
    void SetPreset(Preset preset);
    Preset GetPreset() const;

    // ---- 控件背景与边框 ----
    void SetBackgroundColor(const QColor& color);
    QColor BackgroundColor() const;
    void SetBorderColor(const QColor& color);
    QColor BorderColor() const;
    void SetBorderWidth(qreal width);
    qreal BorderWidth() const;
    // 圆角半径；负值表示自动（取短边的一半，胶囊形）
    void SetCornerRadius(qreal radius);
    qreal CornerRadius() const;

    // ---- 值动画 ----
    void SetAnimationEnabled(bool enabled);
    bool IsAnimationEnabled() const;
    void SetAnimationDuration(int ms);
    int AnimationDuration() const;

signals:
    void ValueChanged(double value);

protected:
    // 统一绘制入口：处理背景/边框、坐标系缩放，然后调用 DrawGauge
    void paintEvent(QPaintEvent* event) override final;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    void changeEvent(QEvent* event) override;

    // ---- 派生类必须实现 ----
    // 在中心坐标系下绘制表盘
    virtual void DrawGauge(QPainter* painter) = 0;
    // 应用预设中表盘特有的配色（不含背景/边框，那是基类的事）
    virtual void ApplyPresetColors(Preset preset) = 0;

    // ---- 派生类可覆盖 ----
    // 设计直径；默认 200
    virtual int DesignExtent() const;

    // ---- 工具 ----
    qreal ResolvedCornerRadius() const;
    double DisplayValue() const;     // 动画驱动的当前显示值
    double NormalizedValue() const;  // [0,1]，用 DisplayValue 计算

    // ---- 数据成员（protected 供派生类访问） ----
    double min_value_ = 0.0;
    double max_value_ = 100.0;
    double target_value_ = 0.0;
    double display_value_ = 0.0;
    int precision_ = 0;
    QString suffix_;

    Preset preset_ = Preset::Default;

    QColor background_color_ = Qt::transparent;
    QColor border_color_ = Qt::transparent;
    qreal border_width_ = 0.0;
    qreal corner_radius_ = 6.0;

    QVariantAnimation* value_animation_ = nullptr;
    bool animation_enabled_ = false;
    int animation_duration_ = 280;

private:
    void ApplyPresetChrome(Preset preset);  // 通用部分：背景、边框、圆角
    void StartValueAnimation();
};

#endif  // QWIDGET_NEW_UI_SHARED_GAUGE_BASE_H_
