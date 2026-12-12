#ifndef QWIDGET_NEW_UI_MAINWINDOW_H_
#define QWIDGET_NEW_UI_MAINWINDOW_H_

#include "mainwindow_base.h"

// 本应用的窗口：只负责登记首页、关于、设置三页；
// 做实际业务时照这个写法派生 MainWindowBase，在 AddPage 里换掉页面即可
class MainWindow : public MainWindowBase {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;
};

#endif  // QWIDGET_NEW_UI_MAINWINDOW_H_
