#ifndef QWIDGET_NEW_UI_PAGES_RING_RADIAL_NAVIGATOR_V1_H_
#define QWIDGET_NEW_UI_PAGES_RING_RADIAL_NAVIGATOR_V1_H_

#include <QList>
#include <QWidget>
#include <functional>

class QParallelAnimationGroup;
class QVariantAnimation;

// RadialNavigatorV1：Fluent UI 风格环形导航
// （参考 docs/prototype/原型导航原型.html）。
// 8 个圆形按钮均匀分布在圆周（图标上/文字下），中央圆形开关展开/收起，
// 保留展开/收起旋转动画。按钮自带 onClicked 回调，点击直接执行动作
// （页面切换 setCurrentWidget / 打开对话框），不依赖 QTabWidget 索引。
// 整体显示/隐藏由 top_bar 导航按钮控制（setVisible）。
class RadialNavigatorV1 : public QWidget {
    Q_OBJECT
    Q_PROPERTY(bool open READ isOpen WRITE setOpen)
    Q_PROPERTY(qreal baseRadiusRatio READ baseRadiusRatio WRITE setBaseRadiusRatio)
    Q_PROPERTY(qreal itemSizeRatio READ itemSizeRatio WRITE setItemSizeRatio)
    Q_PROPERTY(qreal startAngle READ startAngle WRITE setStartAngle)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration)
    Q_PROPERTY(int staggerMs READ staggerMs WRITE setStaggerMs)
    Q_PROPERTY(bool dismissOnOutsideClick READ dismissOnOutsideClick WRITE setDismissOnOutsideClick)
public:
    explicit RadialNavigatorV1(QWidget* parent = nullptr);
    ~RadialNavigatorV1() override;

    // ---- 可调属性 ----
    bool isOpen() const;
    void setOpen(bool open);
    qreal baseRadiusRatio() const;
    void setBaseRadiusRatio(qreal ratio);
    qreal itemSizeRatio() const;
    void setItemSizeRatio(qreal ratio);
    qreal startAngle() const;  // 度
    void setStartAngle(qreal angle);
    int animationDuration() const;  // 毫秒
    void setAnimationDuration(int ms);
    int staggerMs() const;  // 逐项延迟毫秒
    void setStaggerMs(int ms);
    bool dismissOnOutsideClick() const;
    void setDismissOnOutsideClick(bool enabled);

    struct Button {
        QPixmap icon;
        QString title;
        QString tooltip;
        QColor backgroundColor;
        std::function<void()> onClicked;
        bool hover = false;
        bool selected = false;
    };

    // 添加圆形按钮（onClicked 为点击动作）
    void addButton(const QPixmap& icon, const QString& title, std::function<void()> onClicked,
                   const QString& tooltip = QString(), const QColor& background = QColor());

    // 高亮指定按钮（页面对齐用）
    void setCurrentIndex(int index);

protected:
    bool event(QEvent* event) override;
    bool eventFilter(QObject* obj, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void initAnimation();

    void toggleMenu();
    void updateHover(const QPoint& pos);

    // 几何
    QPointF buttonCenter(int index) const;
    qreal buttonRadius(int index) const;
    qreal buttonProgress(int index) const;  // 含逐项延迟的展开进度
    int buttonAt(const QPoint& pos) const;
    qreal baseRadius() const;
    qreal itemSize() const;

    // 绘制
    void drawGlow(QPainter* painter, const QPointF& center, qreal radius, const QColor& color);
    void drawBackdrop(QPainter* painter);
    void drawButton(QPainter* painter, int index);
    void drawSwitch(QPainter* painter);

    QList<Button> buttons_;
    bool menuOpen_ = false;
    int currentIndex_ = -1;
    bool switchHover_ = false;
    bool opening_ = false;  // 当前动画方向（true=展开）

    // 动画：展开进度 + 整体旋转角
    qreal progress_ = 0.0;
    qreal rotateDeg_ = 0.0;
    QParallelAnimationGroup* anim_group_ = nullptr;
    QVariantAnimation* anim_progress_ = nullptr;
    QVariantAnimation* anim_rotate_ = nullptr;

    static constexpr qreal kDefaultBaseRadiusRatio = 0.38;
    static constexpr qreal kDefaultItemSizeRatio = 0.18;
    static constexpr qreal kDefaultStartAngle = 90.0;
    static constexpr int kDefaultAnimationDuration = 400;
    static constexpr int kDefaultStaggerMs = 20;
    static constexpr qreal kMaxOuterExtentRatio = 0.48;  // 底座半径 + 按钮半径 <= 该比例，避免被裁切

    qreal base_radius_ratio_ = kDefaultBaseRadiusRatio;
    qreal item_size_ratio_ = kDefaultItemSizeRatio;
    qreal start_angle_ = kDefaultStartAngle;
    int animation_duration_ = kDefaultAnimationDuration;
    int stagger_ms_ = kDefaultStaggerMs;
    bool dismiss_on_outside_click_ = true;
};

#endif  // QWIDGET_NEW_UI_PAGES_RING_RADIAL_NAVIGATOR_V1_H_
