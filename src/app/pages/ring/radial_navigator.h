#ifndef QWIDGET_NEW_UI_PAGES_RING_RADIAL_NAVIGATOR_H_
#define QWIDGET_NEW_UI_PAGES_RING_RADIAL_NAVIGATOR_H_

#include <QList>
#include <QPainterPath>
#include <QParallelAnimationGroup>
#include <QVariant>
#include <QWidget>

QT_BEGIN_NAMESPACE
class QVariantAnimation;
QT_END_NAMESPACE

/**
 * @brief RadialNavigator — 环形导航菜单
 *
 * 中心开关控制展开/收起，外圈扇区作为功能按钮。
 * 支持悬停放大、旋转动画，可自由拖动位置。
 */
class RadialNavigator : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal outerRadiusRatio READ outerRadiusRatio WRITE setOuterRadiusRatio)
    Q_PROPERTY(qreal innerRadiusRatio READ innerRadiusRatio WRITE setInnerRadiusRatio)
    Q_PROPERTY(qreal drawingStartAngle READ drawingStartAngle WRITE setDrawingStartAngle)
    Q_PROPERTY(qreal switchRadiusRatio READ switchRadiusRatio WRITE setSwitchRadiusRatio)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration)
    Q_PROPERTY(bool animated READ isAnimated WRITE setAnimated)
    Q_PROPERTY(bool open READ isOpen WRITE setOpen)
    Q_DISABLE_COPY(RadialNavigator)

public:
    explicit RadialNavigator(QWidget* parent = nullptr);
    ~RadialNavigator() override;

    // ---- 按钮管理 ----
    void addButton(const QPixmap& icon, const QString& title, const QString& tooltip,
                   const QColor& background = QColor());
    void insertButton(int index, const QPixmap& icon, const QString& title, const QString& tooltip,
                      const QColor& background = QColor());

    // ---- 属性访问 ----
    qreal outerRadiusRatio() const;
    void setOuterRadiusRatio(qreal ratio);

    qreal innerRadiusRatio() const;
    void setInnerRadiusRatio(qreal ratio);

    qreal drawingStartAngle() const;  // 度
    void setDrawingStartAngle(qreal angle);

    qreal switchRadiusRatio() const;
    void setSwitchRadiusRatio(qreal ratio);

    int animationDuration() const;  // 毫秒
    void setAnimationDuration(int ms);

    bool isAnimated() const;
    void setAnimated(bool animated);

    bool isOpen() const;
    void setOpen(bool open);

    // ---- 外部控制 ----
    void setCurrentIndex(int index);  // 高亮指定按钮（用于页面同步）

signals:
    void buttonClicked(int index);  // 点击扇区

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    // ---- 按钮数据结构 ----
    struct Button {
        QPixmap icon;
        QString title;
        QString tooltip;
        QColor backgroundColor;
        bool hover = false;
        bool selected = false;  // 用于高亮当前页面
        QVariant data;
    };

    // ---- 内部方法 ----
    void initAnimation();
    void syncAnimatedValues();
    void drawSwitchButton(QPainter* painter);
    void drawButtons(QPainter* painter);

    qreal getOuterRadius() const;
    qreal getInnerRadius() const;
    qreal getDrawingStartAngleDeg() const;
    qreal getDrawingStartRadian() const;
    // 圆心为原点的局部坐标：尺寸相关几何都按当前 width/height 实时计算，
    // 窗口缩放后不会留下旧尺寸的缓存路径
    QPointF centerPoint() const;
    QPointF localPoint(const QPoint& pos) const;
    bool hitButtonAt(int index, const QPoint& pos) const;
    QPainterPath switchButtonArea() const;
    QPainterPath buttonArea(int index, bool hover = false) const;

    void onSwitchButtonClicked();

private:
    // ---- 常量 ----
    static constexpr qreal DEFAULT_SWITCH_RADIUS_RATIO = 0.10;  // 中心开关半径比
    static constexpr qreal DEFAULT_OUTER_RATIO = 0.95;
    static constexpr qreal DEFAULT_INNER_RATIO = 0.55;
    static constexpr qreal DEFAULT_START_ANGLE = 180.0;  // 度
    static constexpr int DEFAULT_ANIMATION_DURATION = 1000;
    static constexpr qreal HOVER_OFFSET_DEG = 3.0;     // 悬停放大偏移角度
    static constexpr qreal HOVER_SCALE_FACTOR = 0.05;  // 悬停半径变化比例

    // ---- 成员变量 ----
    QList<Button> buttons_;  // 直接存储对象，无需智能指针
    bool menuOpen_ = false;
    bool switchButtonHover_ = false;
    int currentIndex_ = -1;  // 当前高亮按钮索引（-1 表示无）

    qreal outerRadiusRatio_ = DEFAULT_OUTER_RATIO;
    qreal innerRadiusRatio_ = DEFAULT_INNER_RATIO;
    qreal drawStartAngle_ = DEFAULT_START_ANGLE;  // 度
    qreal switchRadiusRatio_ = DEFAULT_SWITCH_RADIUS_RATIO;
    int animationDuration_ = DEFAULT_ANIMATION_DURATION;

    bool animated_ = true;
    // 动画过程中的临时值
    qreal animeOuterRatio_ = DEFAULT_OUTER_RATIO;
    qreal animeInnerRatio_ = DEFAULT_INNER_RATIO;
    qreal animeStartAngle_ = DEFAULT_START_ANGLE;

    // 动画组件
    QParallelAnimationGroup* animGroup_ = nullptr;
    QVariantAnimation* animOuter_ = nullptr;
    QVariantAnimation* animInner_ = nullptr;
    QVariantAnimation* animRotate_ = nullptr;

    // 拖动支持
    bool isDragging_ = false;
    QPoint dragStartGlobalPos_;
    QPoint dragStartWindowPos_;
};

#endif  // QWIDGET_NEW_UI_PAGES_RING_RADIAL_NAVIGATOR_H_