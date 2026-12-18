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
public:
    explicit RadialNavigatorV1(QWidget* parent = nullptr);
    ~RadialNavigatorV1() override;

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

    static constexpr int kAnimationMs = 400;
    static constexpr qreal kStaggerMs = 20.0;  // 逐项延迟
};

#endif  // QWIDGET_NEW_UI_PAGES_RING_RADIAL_NAVIGATOR_V1_H_
