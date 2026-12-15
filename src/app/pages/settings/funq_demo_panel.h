#ifndef QWIDGET_NEW_UI_PAGES_SETTINGS_FUNQ_DEMO_PANEL_H_
#define QWIDGET_NEW_UI_PAGES_SETTINGS_FUNQ_DEMO_PANEL_H_

#include "funq_probe/probe_spec.h"

#include <QWidget>

class QPushButton;

namespace funq_probe {
class Hud;
}

// 一键演示的入口：只有按钮。进度与探针输出在右下角的通用浮层里显示。
class FunqDemoPanel : public QWidget {
    Q_OBJECT
public:
    explicit FunqDemoPanel(QWidget* parent = nullptr);

private:
    void StartDemo();
    funq_probe::Spec BuildProbeSpec() const;

    funq_probe::Hud* hud_ = nullptr;
    QPushButton* start_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_PAGES_SETTINGS_FUNQ_DEMO_PANEL_H_
