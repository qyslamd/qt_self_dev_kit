#ifndef QWIDGET_NEW_UI_HOVER_BUTTON_H_
#define QWIDGET_NEW_UI_HOVER_BUTTON_H_

#include "qt_self_dev_kit_export.h"

#include <QAbstractButton>
#include <QColor>
#include <QIcon>

class QPropertyAnimation;

// 自绘按钮：hover 时文字右滑淡出、accent 覆盖层淡入、右侧出现箭头。
// QSS 表达不了这种过渡，所以走 QPainter；配色默认从 QPalette 取。
class QT_SELF_DEV_KIT_API HoverButton : public QAbstractButton {
    Q_OBJECT
    Q_PROPERTY(qreal hoverProgress READ HoverProgress WRITE SetHoverProgress)
public:
    enum Variant { Primary, Secondary };

    HoverButton(const QString& text, Variant variant, QWidget* parent = nullptr);

    // Secondary 变体、未 hover 时绘制前导图标
    void SetLeadingIcon(const QIcon& icon);
    // 覆盖层颜色，默认取 QPalette::Highlight
    void SetAccentColor(const QColor& color);

    qreal HoverProgress() const { return hover_progress_; }
    void SetHoverProgress(qreal progress);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void AnimateHover(bool hovered);
    QColor AccentColor() const;

    Variant variant_;
    QIcon leading_icon_;
    QColor accent_;
    bool has_custom_accent_ = false;
    QPropertyAnimation* hover_animation_ = nullptr;
    qreal hover_progress_ = 0.0;
};

#endif  // QWIDGET_NEW_UI_HOVER_BUTTON_H_
