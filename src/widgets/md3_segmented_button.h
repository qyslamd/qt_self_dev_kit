#ifndef QWIDGET_NEW_UI_WIDGETS_MD3_SEGMENTED_BUTTON_H_
#define QWIDGET_NEW_UI_WIDGETS_MD3_SEGMENTED_BUTTON_H_

#include "qt_self_dev_kit_export.h"

#include <QStringList>
#include <QVariantAnimation>
#include <QVector>
#include <QWidget>

// Material Design 3 分段按钮：透明容器 + outline 描边 + secondary-container 选中段，
// 分段数量由 labels 决定；每段宽度按文字和可选图标自适应，切换时滑块滑动过渡。
// 为了能在 36px 标题栏里使用，视觉高度保持 32px（紧凑桌面版），图标与文字按下标对应。
class QT_SELF_DEV_KIT_API Md3SegmentedButton : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int currentIndex READ CurrentIndex WRITE SetCurrentIndex NOTIFY CurrentIndexChanged)
    Q_PROPERTY(int count READ Count)
public:
    explicit Md3SegmentedButton(const QStringList& labels, QWidget* parent = nullptr);
    Md3SegmentedButton(const QStringList& labels, const QStringList& icons, QWidget* parent = nullptr);

    int CurrentIndex() const { return current_; }
    int Count() const { return static_cast<int>(labels_.size()); }
    // animate=false 用于按配置初始化；默认滑动过渡
    void SetCurrentIndex(int index, bool animate = true);

    QSize sizeHint() const override;

signals:
    void CurrentIndexChanged(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    int IndexAt(const QPointF& pos) const;
    QRectF TrackRect() const;
    QRectF SegmentRect(int index) const;
    QRectF SegmentInnerRect(int index) const;
    // 连续位置对应的滑块矩形，用于段宽不相等时的滑动过渡
    QRectF IndicatorRect(qreal position) const;
    void StartAnimation();

    QStringList labels_;
    QStringList icons_;
    QVector<int> segment_widths_;
    QVariantAnimation animation_;
    int current_ = 0;
    int hovered_ = -1;
    // 当前高亮滑块的连续位置，动画期间连续变化
    qreal indicator_ = 0.0;
    bool focus_visible_ = false;
    bool pressed_ = false;
    int pressed_index_ = -1;
};

#endif  // QWIDGET_NEW_UI_WIDGETS_MD3_SEGMENTED_BUTTON_H_
