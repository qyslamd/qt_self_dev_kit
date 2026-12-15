#ifndef QWIDGET_NEW_UI_SHARED_THEME_SWITCH_BUTTON_H_
#define QWIDGET_NEW_UI_SHARED_THEME_SWITCH_BUTTON_H_

#include <QVariantAnimation>
#include <QWidget>

// 主题三态选择：系统 | 亮色 | 暗色，自绘分段控件（分隔符 + 滑块高亮）。
// 值直接对应 appearance/theme 的 system / light / dark，运行时切换即时生效。
class ThemeSwitchButton : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int currentIndex READ CurrentIndex WRITE SetCurrentIndex NOTIFY CurrentIndexChanged)
public:
    enum ThemeIndex {
        kSystem = 0,
        kLight = 1,
        kDark = 2,
    };
    Q_ENUM(ThemeIndex)

    explicit ThemeSwitchButton(QWidget* parent = nullptr);

    int CurrentIndex() const { return current_; }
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
    QString LabelFor(int index) const;
    int IndexAt(const QPointF& pos) const;
    QRectF TrackRect() const;
    void StartAnimation();

    QVariantAnimation animation_;
    int current_ = kSystem;
    int hovered_ = -1;
    // 当前高亮滑块的连续位置（0..2），动画期间连续变化
    qreal indicator_ = kSystem;
    bool focus_visible_ = false;
    bool pressed_ = false;
    int pressed_index_ = -1;
};

#endif  // QWIDGET_NEW_UI_SHARED_THEME_SWITCH_BUTTON_H_
