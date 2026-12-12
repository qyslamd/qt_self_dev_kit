#include "no_shadow_combobox.h"

#include <QAbstractItemView>

NoShadowQComboBox::NoShadowQComboBox(QWidget* parent) : QComboBox(parent) {
    ApplyPopupStyle();
}

void NoShadowQComboBox::showPopup() {
    // 弹窗容器可能延迟创建，每次弹出前再补一次
    ApplyPopupStyle();
    QComboBox::showPopup();
}

void NoShadowQComboBox::ApplyPopupStyle() {
    QWidget* popup = view() != nullptr ? view()->parentWidget() : nullptr;
    if (popup == nullptr || popup == this) {
        return;
    }
    if ((popup->windowFlags() & Qt::Popup) == 0) {
        return;
    }
    popup->setWindowFlag(Qt::NoDropShadowWindowHint, true);
    popup->setWindowFlag(Qt::FramelessWindowHint, true);
    popup->setAttribute(Qt::WA_TranslucentBackground, true);
}
