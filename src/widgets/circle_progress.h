#ifndef QWIDGET_NEW_UI_SHARED_CIRCLE_PROGRESS_H_
#define QWIDGET_NEW_UI_SHARED_CIRCLE_PROGRESS_H_

#include "qt_self_dev_kit_export.h"
#include "widgets/progress_base.h"

#include <QColor>

// 圆环进度条：底轨 + 圆头弧线 + 居中百分比文字。
// 忙碌态下一段约 90° 的弧沿圆周扫掠，不画文字。
class QT_SELF_DEV_KIT_API CircleProgress : public ProgressBase {
    Q_OBJECT
    Q_PROPERTY(int lineWidth READ LineWidth WRITE SetLineWidth)
    Q_PROPERTY(QColor color READ Color WRITE SetColor)
    Q_PROPERTY(QColor backgroundColor READ BackgroundColor WRITE SetBackgroundColor)
    Q_PROPERTY(QColor textColor READ TextColor WRITE SetTextColor)
public:
    explicit CircleProgress(QWidget* parent = nullptr);

    int LineWidth() const { return line_width_; }
    QColor Color() const;
    QColor BackgroundColor() const;
    QColor TextColor() const;

    void SetLineWidth(int width);
    void SetColor(const QColor& color);
    void SetBackgroundColor(const QColor& color);
    void SetTextColor(const QColor& color);

    // 只有忙碌态需要逐帧重绘，进度弧是静态的
    bool IsAnimated() const override { return IsBusy(); }
    void Tick() override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    qreal phase_ = 0.0;
    int line_width_ = 12;
    // 无效颜色表示跟随当前主题
    QColor color_;
    QColor background_color_;
    QColor text_color_;
    int start_angle_ = 90;  // 12 点方向
    int span_angle_ = 360;  // 整圆
};

#endif  // QWIDGET_NEW_UI_SHARED_CIRCLE_PROGRESS_H_
