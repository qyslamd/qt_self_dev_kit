#ifndef QWIDGET_NEW_UI_PAGES_SETTINGS_FUNQ_DEMO_PANEL_H_
#define QWIDGET_NEW_UI_PAGES_SETTINGS_FUNQ_DEMO_PANEL_H_

#include <QWidget>

class QPushButton;
class FunqDemoHud;

// 一键演示的入口：只有按钮。进度与探针输出在右下角的浮层里显示，
// 因为演示一开始就会切页，放在设置页必然被藏起来。
class FunqDemoPanel : public QWidget {
    Q_OBJECT
public:
    explicit FunqDemoPanel(QWidget* parent = nullptr);

private:
    void StartDemo();

    FunqDemoHud* hud_ = nullptr;
    QPushButton* start_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_PAGES_SETTINGS_FUNQ_DEMO_PANEL_H_
