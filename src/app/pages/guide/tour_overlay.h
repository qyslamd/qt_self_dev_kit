#ifndef QWIDGET_NEW_UI_TOUR_OVERLAY_H_
#define QWIDGET_NEW_UI_TOUR_OVERLAY_H_

#include <QList>
#include <QRect>
#include <QWidget>

class QVariantAnimation;
class TourBubble;

// 引导遮罩：半透明底 + 挖洞 + 洞口虚线框 + 气泡。
// 坐标一律是遮罩自己的局部坐标；几何由调用方算好传入，本类不碰宿主窗口。
class TourOverlay : public QWidget {
    Q_OBJECT
public:
    explicit TourOverlay(QWidget* parent = nullptr);

    // 本步要框住的矩形；第一个是锚点（气泡贴着它摆），其余一起开洞
    void SetAnchors(const QList<QRect>& anchors);
    void SetContent(const QString& title, const QString& text, int index, int total, bool can_prev, bool is_last);
    // 被动模式：气泡只留文案，不显示步骤号与按钮（供外部脚本高亮任意控件）
    void SetPassive(bool passive);
    void Clear();

signals:
    void PrevRequested();
    void NextRequested();
    void CloseRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    QList<QRect> TargetRects() const;
    void UpdateBubblePlacement();

    QList<QRect> anchors_;
    QRect shown_anchor_;
    QVariantAnimation* anchor_animation_ = nullptr;
    TourBubble* bubble_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_TOUR_OVERLAY_H_
