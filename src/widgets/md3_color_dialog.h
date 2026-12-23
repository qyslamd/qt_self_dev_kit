#ifndef QWIDGET_NEW_UI_SHARED_MD3_COLOR_DIALOG_H_
#define QWIDGET_NEW_UI_SHARED_MD3_COLOR_DIALOG_H_

#include "qt_self_dev_kit_export.h"

#include <QColor>
#include <QDialog>

class QLineEdit;
class QSpinBox;
class Md3ColorSwatch;
class Md3HueSaturationPanel;
class Md3ValueSlider;

// MD3 风格的主题色选择对话框：色相/饱和度面板 + 明度滑条 + 新旧预览 + Hex/RGB 输入。
// 只处理不透明 RGB 颜色，输出统一的 #rrggbb，作为 MD3 source color 使用。
class QT_SELF_DEV_KIT_API Md3ColorDialog : public QDialog {
    Q_OBJECT
public:
    explicit Md3ColorDialog(const QColor& initial_color, QWidget* parent = nullptr);

    QColor SelectedColor() const;

    // 返回 true 表示用户确认，result 里写入选中的颜色；取消时 result 不变
    static bool PickColor(const QColor& initial_color, QColor* result, QWidget* parent = nullptr);

private:
    void SetColor(const QColor& color, bool update_hex_edit);
    void UpdateWidgets(bool update_hex_edit);
    QColor CurrentColor() const;

    Md3HueSaturationPanel* hs_panel_ = nullptr;
    Md3ValueSlider* value_slider_ = nullptr;
    Md3ColorSwatch* old_swatch_ = nullptr;
    Md3ColorSwatch* new_swatch_ = nullptr;
    QLineEdit* hex_edit_ = nullptr;
    QSpinBox* red_spin_ = nullptr;
    QSpinBox* green_spin_ = nullptr;
    QSpinBox* blue_spin_ = nullptr;

    QColor initial_color_;
    QColor current_color_;    // 精确的 RGB 值，Hex/RGB 输入不经过 HSV 往返
    qreal hue_ = 0.0;         // 0..1，面板与滑条的显示状态
    qreal saturation_ = 1.0;  // 0..1
    qreal value_ = 1.0;       // 0..1
};

#endif  // QWIDGET_NEW_UI_SHARED_MD3_COLOR_DIALOG_H_
