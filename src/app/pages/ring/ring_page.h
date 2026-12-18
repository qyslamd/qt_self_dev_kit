#ifndef QWIDGET_NEW_UI_PAGES_RING_RING_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_RING_RING_PAGE_H_

#include "pages/ring/donut_menu.h"

#include <QVector>
#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QSlider;
class QTabWidget;
class QTimer;
class QToolButton;
class QuickSwitch;

// 环形导航页：用 QTabWidget 并排展示五种环形控件：
// DonutMenu（默认页）、RadialNavigator、RadialNavigatorV1、MultiRingMenu 与 BaguaWheel。
// DonutMenu 页保留完整属性面板；其余页提供按钮演示、属性调节和事件回显。
class RingPage : public QWidget {
    Q_OBJECT

public:
    explicit RingPage(QWidget* parent = nullptr);

private:
    QWidget* BuildDonutTab();
    QWidget* BuildRadialTab();
    QWidget* BuildRadialV1Tab();
    QWidget* BuildMultiRingTab();
    QWidget* BuildBaguaTab();
    QWidget* BuildStage(QWidget* parent);
    QWidget* BuildPanel(QWidget* parent);

    void WireMenuSignals();
    void ApplyDefaults();
    void ApplyPresetItems(int preset);
    void SyncPanelFromMenu();
    void PickColor(int index);
    void StartProgress();
    void FinishProgress(donut::DonutMenu::DonutProgressOutcome outcome, const QString& text);
    void SetStatus(const QString& text);

    QTabWidget* tabs_ = nullptr;
    donut::DonutMenu* menu_ = nullptr;
    QLabel* status_ = nullptr;

    QComboBox* preset_combo_ = nullptr;
    QSlider* outer_radius_slider_ = nullptr;
    QSlider* hole_ratio_slider_ = nullptr;
    QSlider* slice_opacity_slider_ = nullptr;
    QLabel* outer_radius_value_ = nullptr;
    QLabel* hole_ratio_value_ = nullptr;
    QLabel* slice_opacity_value_ = nullptr;

    QLineEdit* center_title_edit_ = nullptr;
    QLineEdit* center_subtitle_edit_ = nullptr;

    QuickSwitch* edit_mode_switch_ = nullptr;
    QuickSwitch* context_edit_switch_ = nullptr;
    QuickSwitch* sub_ring_switch_ = nullptr;

    QVector<QToolButton*> color_buttons_;

    QTimer* progress_timer_ = nullptr;
    double progress_value_ = 0.0;
};

#endif  // QWIDGET_NEW_UI_PAGES_RING_RING_PAGE_H_
