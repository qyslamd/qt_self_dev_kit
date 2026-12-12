#ifndef QWIDGET_NEW_UI_TOAST_PAGE_H_
#define QWIDGET_NEW_UI_TOAST_PAGE_H_

#include <QWidget>

// Toast 浮层演示：按钮只负责发提示，宿主是主窗口，浮层不随页面裁剪
class ToastPage : public QWidget {
    Q_OBJECT
public:
    explicit ToastPage(QWidget* parent = nullptr);
};

#endif  // QWIDGET_NEW_UI_TOAST_PAGE_H_
