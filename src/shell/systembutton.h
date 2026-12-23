#ifndef QWIDGET_NEW_UI_SHELL_SYSTEMBUTTON_H_
#define QWIDGET_NEW_UI_SHELL_SYSTEMBUTTON_H_

#include "qt_self_dev_kit_export.h"

#include <QIcon>
#include <QToolButton>

// 标题栏的系统按钮（固定/最小化/最大化/关闭）。
//
// QToolButton 只有一套 icon，而最大化按钮要在"最大化/还原"之间换图标、
// 固定按钮要在选中前后换图标。这里补三个 Q_PROPERTY，QSS 里继续用
// qproperty-iconNormal / iconChecked 声明资源，状态变化时自己挑一个。
class QT_SELF_DEV_KIT_API SystemButton : public QToolButton {
    Q_OBJECT
    Q_PROPERTY(QIcon iconNormal READ IconNormal WRITE SetIconNormal FINAL)
    Q_PROPERTY(QIcon iconChecked READ IconChecked WRITE SetIconChecked FINAL)
    Q_PROPERTY(QIcon iconDisabled READ IconDisabled WRITE SetIconDisabled FINAL)
public:
    explicit SystemButton(QWidget* parent = nullptr);

    QIcon IconNormal() const { return icon_normal_; }
    void SetIconNormal(const QIcon& icon);
    QIcon IconChecked() const { return icon_checked_; }
    void SetIconChecked(const QIcon& icon);
    QIcon IconDisabled() const { return icon_disabled_; }
    void SetIconDisabled(const QIcon& icon);

protected:
    // 选中态变化；禁用/启用走 changeEvent
    void checkStateSet() override;
    void changeEvent(QEvent* event) override;

private:
    void ReloadIcon();

    QIcon icon_normal_;
    QIcon icon_checked_;
    QIcon icon_disabled_;
};

#endif  // QWIDGET_NEW_UI_SHELL_SYSTEMBUTTON_H_
