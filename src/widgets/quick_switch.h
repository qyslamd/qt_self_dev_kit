#ifndef QWIDGET_NEW_UI_QUICK_SWITCH_H_
#define QWIDGET_NEW_UI_QUICK_SWITCH_H_

#include "qt_self_dev_kit_export.h"

#include <QAbstractButton>

class QVariantAnimation;

// 自绘开关：44x24 胶囊 + 白色圆钮。
// 旋钮位置与悬停高亮各用一条 QVariantAnimation，QSS 表达不了这种过渡。
class QT_SELF_DEV_KIT_API QuickSwitch : public QAbstractButton {
    Q_OBJECT
public:
    explicit QuickSwitch(QWidget* parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void AnimateKnob(bool checked);
    void SetHovered(bool hovered);

    QVariantAnimation* knob_animation_ = nullptr;
    QVariantAnimation* hover_animation_ = nullptr;
    qreal knob_position_ = 0.0;   // 0 = 关，1 = 开
    qreal hover_position_ = 0.0;  // 0 = 常态，1 = 悬停
    bool hovered_ = false;
};

#endif  // QWIDGET_NEW_UI_QUICK_SWITCH_H_
