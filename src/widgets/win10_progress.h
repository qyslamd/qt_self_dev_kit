#ifndef QWIDGET_NEW_UI_SHARED_WIN10_PROGRESS_H_
#define QWIDGET_NEW_UI_SHARED_WIN10_PROGRESS_H_

#include "qt_self_dev_kit_export.h"
#include "widgets/progress_base.h"

#include <QColor>

// Win10 加载环：头部亮点沿圆周顺时针跑，身后跟几个等距拖尾点。
// 进度态下头部停在 Ratio() 处，忙碌态由相位循环驱动。
class QT_SELF_DEV_KIT_API Win10Progress : public ProgressBase {
    Q_OBJECT
    Q_PROPERTY(QColor color READ Color WRITE SetColor)
    Q_PROPERTY(int lineWidth READ LineWidth WRITE SetLineWidth)
    Q_PROPERTY(int tailCount READ TailCount WRITE SetTailCount)
public:
    explicit Win10Progress(QWidget* parent = nullptr);

    QColor Color() const;
    int LineWidth() const { return line_width_; }
    int TailCount() const { return tail_count_; }

    void SetColor(const QColor& color);
    void SetLineWidth(int width);
    void SetTailCount(int count);

    bool IsAnimated() const override { return IsBusy(); }
    void Tick() override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    qreal phase_ = 0.0;
    QColor color_;
    int line_width_ = 12;
    int tail_count_ = 3;
};

#endif  // QWIDGET_NEW_UI_SHARED_WIN10_PROGRESS_H_
