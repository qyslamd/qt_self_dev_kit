#ifndef QWIDGET_NEW_UI_SHARED_MD3_PALETTE_H_
#define QWIDGET_NEW_UI_SHARED_MD3_PALETTE_H_

#include "qt_self_dev_kit_export.h"

#include <QColor>
#include <QString>

namespace theme_style {

// Material Design 3 的颜色角色。字段名与 MD3/MaterialDynamicColors 一一对应，
// 全部由 material-color-utilities 的 DynamicScheme 生成，不再手工用 HSL 推导。
struct Md3Palette {
    bool dark = false;

    // Primary
    QColor primary;
    QColor on_primary;
    QColor primary_container;
    QColor on_primary_container;
    QColor inverse_primary;
    QColor primary_fixed;
    QColor primary_fixed_dim;
    QColor on_primary_fixed;
    QColor on_primary_fixed_variant;

    // Secondary
    QColor secondary;
    QColor on_secondary;
    QColor secondary_container;
    QColor on_secondary_container;
    QColor secondary_fixed;
    QColor secondary_fixed_dim;
    QColor on_secondary_fixed;
    QColor on_secondary_fixed_variant;

    // Tertiary
    QColor tertiary;
    QColor on_tertiary;
    QColor tertiary_container;
    QColor on_tertiary_container;
    QColor tertiary_fixed;
    QColor tertiary_fixed_dim;
    QColor on_tertiary_fixed;
    QColor on_tertiary_fixed_variant;

    // Error
    QColor error;
    QColor on_error;
    QColor error_container;
    QColor on_error_container;

    // Neutral / surface
    QColor background;
    QColor on_background;
    QColor surface;
    QColor on_surface;
    QColor surface_variant;
    QColor on_surface_variant;
    QColor surface_dim;
    QColor surface_bright;
    QColor surface_container_lowest;
    QColor surface_container_low;
    QColor surface_container;
    QColor surface_container_high;
    QColor surface_container_highest;
    QColor inverse_surface;
    QColor inverse_on_surface;
    QColor outline;
    QColor outline_variant;
    QColor shadow;
    QColor scrim;
    QColor surface_tint;

    // MD3 没有 success/warning 角色，这里用同一套 HCT tonal palette 规则扩展，
    // 仍保持与 MD3 角色相同的 tone / on / container 配对关系。
    QColor success;
    QColor on_success;
    QColor success_container;
    QColor on_success_container;
    QColor warning;
    QColor on_warning;
    QColor warning_container;
    QColor on_warning_container;

    // QSS 不能叠 state layer，这里按 MD3 的 8% / 10% 状态不透明度预先合成到容器色上。
    QColor primary_hover;
    QColor primary_pressed;
    QColor error_hover;
    QColor error_pressed;
    QColor secondary_container_hover;
    QColor secondary_container_pressed;
    QColor surface_hover;
    QColor surface_pressed;
    QColor surface_container_hover;
    QColor surface_container_pressed;
    QColor surface_container_high_hover;
    QColor surface_container_high_pressed;
    QColor surface_bright_hover;
    QColor surface_bright_pressed;

    // MD3 disabled 规则：容器 onSurface 12%，内容 onSurface 38%，预先叠到 surface 上。
    QColor disabled_container;
    QColor disabled_content;

    // 媒体查看器固定暗色，不从当前浅色主题取反色；用同一 source color 的深色 scheme。
    QColor media_background;
    QColor media_bar;
    QColor media_on_surface;
    QColor media_on_surface_variant;
    QColor media_hover;
};

// 以 accent 作为 MD3 source color 生成完整配色；contrast_level 对应 MD3 对比度档位。
QT_SELF_DEV_KIT_API Md3Palette ResolveMd3Palette(const QString& accent_hex, bool dark, double contrast_level = 0.0);

}  // namespace theme_style

#endif  // QWIDGET_NEW_UI_SHARED_MD3_PALETTE_H_
