#include "systembutton.h"

#include <QEvent>

SystemButton::SystemButton(QWidget* parent) : QToolButton(parent) {
    setFocusPolicy(Qt::NoFocus);
    setCursor(Qt::PointingHandCursor);
    setToolButtonStyle(Qt::ToolButtonIconOnly);
}

void SystemButton::SetIconNormal(const QIcon& icon) {
    icon_normal_ = icon;
    ReloadIcon();
}

void SystemButton::SetIconChecked(const QIcon& icon) {
    icon_checked_ = icon;
    ReloadIcon();
}

void SystemButton::SetIconDisabled(const QIcon& icon) {
    icon_disabled_ = icon;
    ReloadIcon();
}

void SystemButton::checkStateSet() {
    QToolButton::checkStateSet();
    ReloadIcon();
}

void SystemButton::changeEvent(QEvent* event) {
    QToolButton::changeEvent(event);
    if (event->type() == QEvent::EnabledChange) {
        ReloadIcon();
    }
}

void SystemButton::ReloadIcon() {
    // 优先级和 QSS 的写法一致：禁用 > 选中 > 普通；没给的那套就退回普通
    if (!isEnabled() && !icon_disabled_.isNull()) {
        setIcon(icon_disabled_);
    } else if (isChecked() && !icon_checked_.isNull()) {
        setIcon(icon_checked_);
    } else {
        setIcon(icon_normal_);
    }
}
