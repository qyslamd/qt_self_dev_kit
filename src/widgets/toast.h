#ifndef QWIDGET_NEW_UI_TOAST_H_
#define QWIDGET_NEW_UI_TOAST_H_

#include "qt_self_dev_kit_export.h"

#include <QString>

class QWidget;

enum class ToastKind {
    kInfo,
    kSuccess,
    kWarning,
    kError,
};

// 在宿主窗口上弹一条临时提示：底部居中、淡入淡出、自动消失。
// 同一个宿主只保留一个浮层，重复调用会更新文案并重新计时。
QT_SELF_DEV_KIT_API void ShowToast(QWidget* host, const QString& text, ToastKind kind = ToastKind::kInfo,
                                   int duration_ms = 2200);

#endif  // QWIDGET_NEW_UI_TOAST_H_
