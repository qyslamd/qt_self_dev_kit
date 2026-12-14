#ifndef QWIDGET_NEW_UI_SHARED_THEME_SWITCH_BUTTON_H_
#define QWIDGET_NEW_UI_SHARED_THEME_SWITCH_BUTTON_H_

#include <QAbstractButton>
#include <QVariantAnimation>

// 日夜主题开关：自绘，造型照搬 CSS switch（3em x 1.5em 轨道、滑块、太阳/月亮图标）。
// 继承 QAbstractButton：checked 即"深色"，点击、空格键、可访问性都白拿
class ThemeSwitchButton : public QAbstractButton {
    Q_OBJECT
public:
    explicit ThemeSwitchButton(QWidget* parent = nullptr);

    // 按配置设初值时不走动画
    void SetCheckedWithoutAnimation(bool checked);

protected:
    void paintEvent(QPaintEvent* event) override;
    void checkStateSet() override;
    void changeEvent(QEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;

private:
    void StartAnimation();

    QVariantAnimation animation_;
    // 0 = 浅色，1 = 深色；动画期间连续变化
    qreal progress_ = 0.0;
    // 鼠标点出来的焦点不画 focus-visible 外圈
    bool focus_visible_ = false;
    // SetCheckedWithoutAnimation 期间屏蔽动画
    bool suppress_animation_ = false;
};

#endif  // QWIDGET_NEW_UI_SHARED_THEME_SWITCH_BUTTON_H_
