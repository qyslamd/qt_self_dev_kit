#ifndef QWIDGET_NEW_UI_DONUT_PAGE_H_
#define QWIDGET_NEW_UI_DONUT_PAGE_H_

#include "pages/donut/donut_menu.h"

#include <QVector>
#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QSlider;
class QTimer;
class QToolButton;
class QuickSwitch;

// 环形菜单页：左边是 donut::DonutMenu 本体，右边把它的可设置属性全部铺开。
// 每个控件都直接写回 widget（没有本地副本），所以页面本身就是属性面板：
// 属性改一下就立刻在左边看到效果。
class DonutPage : public QWidget {
    Q_OBJECT

public:
    explicit DonutPage(QWidget* parent = nullptr);

private:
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

#endif  // QWIDGET_NEW_UI_DONUT_PAGE_H_
