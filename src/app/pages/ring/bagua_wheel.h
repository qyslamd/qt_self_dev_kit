#ifndef QWIDGET_NEW_UI_PAGES_RING_BAGUA_WHEEL_H_
#define QWIDGET_NEW_UI_PAGES_RING_BAGUA_WHEEL_H_

#include <QElapsedTimer>
#include <QSize>
#include <QWidget>

class QEvent;
class QHideEvent;
class QPainter;
class QShowEvent;
class QTimer;

// 八卦罗盘绘制示例：先把坐标系平移到圆心，再按扇区角度 rotate，
// 在统一的顶部局部坐标里绘制弧线、文字和刻度。
class BaguaWheel : public QWidget {
    Q_OBJECT
    Q_PROPERTY(bool autoRotate READ AutoRotate WRITE SetAutoRotate)
    Q_PROPERTY(qreal rotationSpeed READ RotationSpeed WRITE SetRotationSpeed)
    Q_PROPERTY(bool showSolarTerms READ ShowSolarTerms WRITE SetShowSolarTerms)
    Q_PROPERTY(bool showTrigrams READ ShowTrigrams WRITE SetShowTrigrams)
    Q_PROPERTY(bool useTraditionalColors READ UseTraditionalColors WRITE SetUseTraditionalColors)
    Q_PROPERTY(bool earlierHeaven READ IsEarlierHeaven WRITE SetEarlierHeaven)
    Q_PROPERTY(qreal rotationDegrees READ RotationDegrees)
    Q_DISABLE_COPY(BaguaWheel)

public:
    explicit BaguaWheel(QWidget* parent = nullptr);
    ~BaguaWheel() override;

    QSize sizeHint() const override;

    bool AutoRotate() const;
    void SetAutoRotate(bool enabled);
    qreal RotationSpeed() const;  // 度/秒
    void SetRotationSpeed(qreal degrees_per_second);
    bool ShowSolarTerms() const;
    void SetShowSolarTerms(bool visible);
    bool ShowTrigrams() const;
    void SetShowTrigrams(bool visible);
    bool UseTraditionalColors() const;
    void SetUseTraditionalColors(bool enabled);
    bool IsEarlierHeaven() const;
    void SetEarlierHeaven(bool earlier_heaven);
    qreal RotationDegrees() const;

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void DrawWheel(QPainter& painter) const;
    void DrawScale(QPainter& painter, qreal outer_radius, qreal inner_radius) const;
    void DrawSolarTerms(QPainter& painter, qreal outer_radius, qreal inner_radius) const;
    void DrawTrigrams(QPainter& painter, qreal outer_radius, qreal inner_radius) const;
    void DrawYinYang(QPainter& painter, qreal radius) const;
    void DrawDividers(QPainter& painter, qreal inner_radius, qreal outer_radius, int count, qreal offset_deg) const;
    void RestartTimer();

    QTimer* timer_ = nullptr;
    QElapsedTimer elapsed_;
    qreal angle_deg_ = 0.0;
    qreal rotation_speed_ = 12.0;
    bool auto_rotate_ = true;
    bool show_solar_terms_ = true;
    bool show_trigrams_ = true;
    bool use_traditional_colors_ = false;
    bool earlier_heaven_ = false;
};

#endif  // QWIDGET_NEW_UI_PAGES_RING_BAGUA_WHEEL_H_
