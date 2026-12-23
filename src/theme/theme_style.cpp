#include "theme_style.h"

#include "config/config_defs.h"
#include "config/config_manager.h"
#include "theme/design_tokens.h"
#include "theme/md3_palette.h"
#include "theme/system_theme.h"
#include "theme/theme_resolve.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QFontDatabase>
#include <QHash>
#include <QPair>
#include <QPalette>
#include <QVector>
#include <algorithm>
#include <utility>

// 静态库里的 qrc 符号没人引用就不会被链进来；共享库场景下也可提前确保资源注册
static void InitCoreResources() {
    Q_INIT_RESOURCE(core);
}

namespace theme_style {

void EnsureStyleResources() {
    static const bool initialized = (InitCoreResources(), true);
    Q_UNUSED(initialized);
}

namespace {

constexpr const char* kThemeLight = "light";
constexpr const char* kThemeDark = "dark";

// 底座层顺序固定：从宽到窄，后写优先（与 eph205 一致）
// tab.qss 只匹配 QTabWidget 内部的页签条，不会盖到主窗口的自绘标签条
const char* const kBaseSheets[] = {
    "widget.qss", "button.qss",    "input.qss", "itemview.qss", "scrollbar.qss",
    "tab.qss",    "container.qss", "menu.qss",  "progress.qss", "label.qss",
};

QString ReadSheet(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

// QSS 颜色写法：不透明用 #rrggbb，带透明度用 rgba()（QColor::name() 会丢掉 alpha）
QString CssColor(const QColor& color) {
    if (color.alpha() == 255) {
        return color.name();
    }
    return QStringLiteral("rgba(%1, %2, %3, %4)")
        .arg(color.red())
        .arg(color.green())
        .arg(color.blue())
        .arg(QString::number(color.alphaF(), 'f', 2));
}

bool IsKnownTheme(const QString& theme) {
    return theme == QLatin1String(kThemeLight) || theme == QLatin1String(kThemeDark);
}

AccentPalette LegacyAccentPalette(const Md3Palette& md3) {
    AccentPalette accent;
    accent.accent = md3.primary;
    accent.hover = md3.primary_hover;
    accent.pressed = md3.primary_pressed;
    accent.soft = md3.secondary_container;
    accent.selected = md3.primary_container;
    accent.text = md3.on_primary;
    return accent;
}

QPalette MakeQPalette(const Md3Palette& md3) {
    QPalette palette;
    palette.setColor(QPalette::Window, md3.surface);
    palette.setColor(QPalette::WindowText, md3.on_surface);
    palette.setColor(QPalette::Base, md3.surface);
    palette.setColor(QPalette::AlternateBase, md3.surface_container_low);
    palette.setColor(QPalette::Text, md3.on_surface);
    palette.setColor(QPalette::Button, md3.surface_container_high);
    palette.setColor(QPalette::ButtonText, md3.on_surface);
    palette.setColor(QPalette::Mid, md3.outline_variant);
    palette.setColor(QPalette::Dark, md3.outline);
    palette.setColor(QPalette::Light, md3.surface_bright);
    palette.setColor(QPalette::Highlight, md3.primary);
    palette.setColor(QPalette::HighlightedText, md3.on_primary);
    palette.setColor(QPalette::ToolTipBase, md3.surface_container);
    palette.setColor(QPalette::ToolTipText, md3.on_surface);
    palette.setColor(QPalette::PlaceholderText, md3.on_surface_variant);
    palette.setColor(QPalette::Link, md3.tertiary);
    palette.setColor(QPalette::LinkVisited, md3.tertiary);
    palette.setColor(QPalette::Disabled, QPalette::WindowText, md3.disabled_content);
    palette.setColor(QPalette::Disabled, QPalette::Text, md3.disabled_content);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, md3.disabled_content);
    palette.setColor(QPalette::Disabled, QPalette::PlaceholderText, md3.disabled_content);
    palette.setColor(QPalette::Disabled, QPalette::Base, md3.disabled_container);
    palette.setColor(QPalette::Disabled, QPalette::Button, md3.disabled_container);
    return palette;
}

// 玻璃令牌的 alpha 决定材质透出多少。云母取桌面壁纸、相对稳定，可以更透；
// 亚克力会随背后内容变化，文字可读性风险更高，所以更实。每层同时给出
// 深色/浅色两套值，浅色底在深色壁纸上更容易发灰，保留稍高的不透明度。
// 颜色本身来自 MD3 surface / container 角色，玻璃只调整透明度。
void ResolveGlassColors(ThemePalette* palette) {
    const Md3Palette& md3 = palette->md3;
    palette->glass_canvas = md3.surface;
    palette->glass_card = md3.surface_container_low;
    palette->glass_soft = md3.secondary_container;
    palette->glass_panel = md3.surface_container_high;

    int canvas_alpha = 255;
    int card_alpha = 255;
    int soft_alpha = 255;
    int panel_alpha = 255;
    switch (palette->material) {
    case MaterialMode::Mica:
        canvas_alpha = palette->dark ? 150 : 174;
        card_alpha = palette->dark ? 56 : 72;
        soft_alpha = palette->dark ? 84 : 100;
        panel_alpha = palette->dark ? 196 : 212;
        break;
    case MaterialMode::Acrylic:
        canvas_alpha = palette->dark ? 182 : 202;
        card_alpha = palette->dark ? 84 : 100;
        soft_alpha = palette->dark ? 104 : 120;
        panel_alpha = palette->dark ? 222 : 236;
        break;
    case MaterialMode::Off:
        break;
    }
    palette->glass_canvas.setAlpha(canvas_alpha);
    palette->glass_card.setAlpha(card_alpha);
    palette->glass_soft.setAlpha(soft_alpha);
    palette->glass_panel.setAlpha(panel_alpha);
}

// 旧 ThemePalette 字段从 MD3 角色派生，保证现有自绘控件与兼容 token 继续工作。
void FillLegacyRoles(const Md3Palette& md3, ThemePalette* result) {
    result->dark = md3.dark;
    result->md3 = md3;

    result->canvas = md3.surface_container_lowest;
    result->chrome = md3.surface_container;
    result->chrome_text = md3.on_surface;
    result->surface = md3.surface;
    result->surface_alt = md3.surface_container;
    result->border = md3.outline_variant;
    result->ink = md3.on_surface;
    result->ink_muted = md3.on_surface_variant;
    result->accent = LegacyAccentPalette(md3);

    result->titlebar_bg = md3.surface_container;
    result->titlebar_border = md3.outline_variant;
    result->card = md3.surface_container_low;
    result->ink_soft = md3.on_surface_variant;
    result->ink_faint = md3.outline;
    result->info_card_bg = md3.secondary_container;
    result->info_card_border = md3.outline_variant;
    result->badge_restart_bg = md3.warning_container;
    result->badge_restart_ink = md3.on_warning_container;
    result->badge_restart_border = md3.warning;
    result->code_bg = md3.surface_container;

    result->base_surface = md3.surface;
    result->base_surface_alt = md3.surface_container;
    result->base_control = md3.surface_container_high;
    result->base_card = md3.surface_container_low;
    result->base_surface_disabled = md3.disabled_container;
    result->base_border = md3.outline;
    result->base_border_soft = md3.outline_variant;
    result->base_ink = md3.on_surface;
    result->base_ink_muted = md3.on_surface_variant;
    result->base_ink_weak = md3.outline;
    result->base_ink_disabled = md3.disabled_content;
    result->base_input_bg = md3.surface_container_highest;
    result->base_hover = md3.surface_hover;
    result->base_control_pressed = md3.surface_pressed;
    result->danger = md3.error;
    result->danger_soft = md3.error_container;
    result->success = md3.success;

    result->banner_info_bg = md3.primary_container;
    result->banner_info_ink = md3.on_primary_container;
    result->banner_warning_bg = md3.warning_container;
    result->banner_warning_ink = md3.on_warning_container;
    result->banner_action_bg = md3.surface_container_high;
    result->banner_action_ink = md3.on_surface;
    result->banner_action_primary_bg = md3.primary;
    result->banner_action_primary_ink = md3.on_primary;
    result->banner_action_primary_hover = md3.primary_hover;
    result->banner_action_secondary_ink = md3.primary;
    result->banner_action_secondary_border = md3.outline;
    result->banner_action_secondary_hover_bg = md3.surface_container_high_hover;
}

QVector<StyleSheetProvider>& StyleSheetProviders() {
    static QVector<StyleSheetProvider> providers;
    return providers;
}

}  // namespace

const QVector<AccentPreset>& AccentPresets() {
    // Windows 11 设置 -> 个性化 -> 颜色 的 48 色主题色调色板，按界面顺序排列
    static const QVector<AccentPreset> presets = {
        {QStringLiteral("金黄"), QStringLiteral("#FFB900")},   {QStringLiteral("橙黄"), QStringLiteral("#FF8C00")},
        {QStringLiteral("亮橙"), QStringLiteral("#F7630C")},   {QStringLiteral("赭橙"), QStringLiteral("#CA5010")},
        {QStringLiteral("赤橙"), QStringLiteral("#DA3B01")},   {QStringLiteral("珊瑚"), QStringLiteral("#EF6950")},
        {QStringLiteral("砖红"), QStringLiteral("#D13438")},   {QStringLiteral("鲜红"), QStringLiteral("#FF4343")},
        {QStringLiteral("玫红"), QStringLiteral("#E74856")},   {QStringLiteral("正红"), QStringLiteral("#E81123")},
        {QStringLiteral("桃红"), QStringLiteral("#EA005E")},   {QStringLiteral("玫紫"), QStringLiteral("#C30052")},
        {QStringLiteral("品红"), QStringLiteral("#E3008C")},   {QStringLiteral("紫红"), QStringLiteral("#BF0077")},
        {QStringLiteral("兰紫"), QStringLiteral("#C239B3")},   {QStringLiteral("深紫"), QStringLiteral("#9A0089")},
        {QStringLiteral("蔚蓝"), QStringLiteral("#0078D4")},   {QStringLiteral("钴蓝"), QStringLiteral("#0063B1")},
        {QStringLiteral("浅紫"), QStringLiteral("#8E8CD8")},   {QStringLiteral("靛蓝"), QStringLiteral("#6B69D6")},
        {QStringLiteral("紫罗兰"), QStringLiteral("#8764B8")}, {QStringLiteral("葡萄紫"), QStringLiteral("#744DA9")},
        {QStringLiteral("亮紫"), QStringLiteral("#B146C2")},   {QStringLiteral("紫晶"), QStringLiteral("#881798")},
        {QStringLiteral("蓝绿"), QStringLiteral("#0099BC")},   {QStringLiteral("钢青"), QStringLiteral("#2D7D9A")},
        {QStringLiteral("青色"), QStringLiteral("#00B7C3")},   {QStringLiteral("深青"), QStringLiteral("#038387")},
        {QStringLiteral("碧绿"), QStringLiteral("#00B294")},   {QStringLiteral("松绿"), QStringLiteral("#018574")},
        {QStringLiteral("翠绿"), QStringLiteral("#00CC6A")},   {QStringLiteral("森林绿"), QStringLiteral("#10893E")},
        {QStringLiteral("暖灰"), QStringLiteral("#7A7574")},   {QStringLiteral("深灰"), QStringLiteral("#5D5A58")},
        {QStringLiteral("蓝灰"), QStringLiteral("#68768A")},   {QStringLiteral("石板灰"), QStringLiteral("#515C6B")},
        {QStringLiteral("灰绿"), QStringLiteral("#567C73")},   {QStringLiteral("墨绿"), QStringLiteral("#486860")},
        {QStringLiteral("橄榄绿"), QStringLiteral("#498205")}, {QStringLiteral("草绿"), QStringLiteral("#107C10")},
        {QStringLiteral("中灰"), QStringLiteral("#767676")},   {QStringLiteral("炭灰"), QStringLiteral("#4C4A48")},
        {QStringLiteral("雾灰"), QStringLiteral("#69797E")},   {QStringLiteral("深蓝灰"), QStringLiteral("#4A5459")},
        {QStringLiteral("苔绿"), QStringLiteral("#647C64")},   {QStringLiteral("暗灰绿"), QStringLiteral("#525E54")},
        {QStringLiteral("橄榄棕"), QStringLiteral("#847545")}, {QStringLiteral("卡其"), QStringLiteral("#7E735F")},
    };
    return presets;
}

QString DefaultAccentHex() {
    return QString::fromLatin1(kConfigAppearanceAccentDefault);
}

ThemePalette ResolveThemePalette(const QString& theme_id, const QString& accent_hex, MaterialMode material) {
    const bool dark = theme_id == QLatin1String(kThemeDark);
    QColor source_color(accent_hex.isEmpty() ? DefaultAccentHex() : accent_hex);
    if (!source_color.isValid()) {
        source_color = QColor(DefaultAccentHex());
    }
    const QString source_hex = source_color.name();
    const int material_index = static_cast<int>(material);
    const QString cache_key = QStringLiteral("%1|%2|%3")
                                  .arg(dark ? QLatin1String(kThemeDark) : QLatin1String(kThemeLight))
                                  .arg(source_hex)
                                  .arg(material_index);
    static QHash<QString, ThemePalette> cache;
    const auto cached = cache.constFind(cache_key);
    if (cached != cache.constEnd()) {
        return cached.value();
    }

    ThemePalette result;
    result.material = material;
    const Md3Palette md3 = ResolveMd3Palette(source_hex, dark, 0.0);
    FillLegacyRoles(md3, &result);
    ResolveGlassColors(&result);
    cache.insert(cache_key, result);
    return result;
}

AccentPalette MakeAccentPalette(const QString& accent_hex, bool dark_theme) {
    QColor base(accent_hex);
    if (!base.isValid()) {
        base = QColor(DefaultAccentHex());
    }
    return LegacyAccentPalette(ResolveMd3Palette(base.name(), dark_theme, 0.0));
}

QString ApplyStyleTokens(const QString& qss, const ThemePalette& palette) {
    QString result = qss;
    QVector<QPair<QString, QString>> replacements;

    const auto add_color = [&replacements](const char* token, const QColor& color) {
        replacements.append({QString::fromLatin1(token), CssColor(color)});
    };
    const auto add_text = [&replacements](const char* token, const QString& value) {
        replacements.append({QString::fromLatin1(token), value});
    };

    const Md3Palette& md3 = palette.md3;
    // MD3 标准角色
    add_color("@md-primary", md3.primary);
    add_color("@md-on-primary", md3.on_primary);
    add_color("@md-primary-container", md3.primary_container);
    add_color("@md-on-primary-container", md3.on_primary_container);
    add_color("@md-inverse-primary", md3.inverse_primary);
    add_color("@md-primary-fixed", md3.primary_fixed);
    add_color("@md-primary-fixed-dim", md3.primary_fixed_dim);
    add_color("@md-on-primary-fixed", md3.on_primary_fixed);
    add_color("@md-on-primary-fixed-variant", md3.on_primary_fixed_variant);

    add_color("@md-secondary", md3.secondary);
    add_color("@md-on-secondary", md3.on_secondary);
    add_color("@md-secondary-container", md3.secondary_container);
    add_color("@md-on-secondary-container", md3.on_secondary_container);
    add_color("@md-secondary-fixed", md3.secondary_fixed);
    add_color("@md-secondary-fixed-dim", md3.secondary_fixed_dim);
    add_color("@md-on-secondary-fixed", md3.on_secondary_fixed);
    add_color("@md-on-secondary-fixed-variant", md3.on_secondary_fixed_variant);

    add_color("@md-tertiary", md3.tertiary);
    add_color("@md-on-tertiary", md3.on_tertiary);
    add_color("@md-tertiary-container", md3.tertiary_container);
    add_color("@md-on-tertiary-container", md3.on_tertiary_container);
    add_color("@md-tertiary-fixed", md3.tertiary_fixed);
    add_color("@md-tertiary-fixed-dim", md3.tertiary_fixed_dim);
    add_color("@md-on-tertiary-fixed", md3.on_tertiary_fixed);
    add_color("@md-on-tertiary-fixed-variant", md3.on_tertiary_fixed_variant);

    add_color("@md-error", md3.error);
    add_color("@md-on-error", md3.on_error);
    add_color("@md-error-container", md3.error_container);
    add_color("@md-on-error-container", md3.on_error_container);

    add_color("@md-background", md3.background);
    add_color("@md-on-background", md3.on_background);
    add_color("@md-surface", md3.surface);
    add_color("@md-on-surface", md3.on_surface);
    add_color("@md-surface-variant", md3.surface_variant);
    add_color("@md-on-surface-variant", md3.on_surface_variant);
    add_color("@md-surface-dim", md3.surface_dim);
    add_color("@md-surface-bright", md3.surface_bright);
    add_color("@md-surface-container-lowest", md3.surface_container_lowest);
    add_color("@md-surface-container-low", md3.surface_container_low);
    add_color("@md-surface-container", md3.surface_container);
    add_color("@md-surface-container-high", md3.surface_container_high);
    add_color("@md-surface-container-highest", md3.surface_container_highest);
    add_color("@md-inverse-surface", md3.inverse_surface);
    add_color("@md-inverse-on-surface", md3.inverse_on_surface);
    add_color("@md-outline", md3.outline);
    add_color("@md-outline-variant", md3.outline_variant);
    add_color("@md-shadow", md3.shadow);
    add_color("@md-scrim", md3.scrim);
    add_color("@md-surface-tint", md3.surface_tint);

    // MD3 之外的状态扩展：success / warning 用同一套 HCT tonal role 规则扩展
    add_color("@md-success", md3.success);
    add_color("@md-on-success", md3.on_success);
    add_color("@md-success-container", md3.success_container);
    add_color("@md-on-success-container", md3.on_success_container);
    add_color("@md-warning", md3.warning);
    add_color("@md-on-warning", md3.on_warning);
    add_color("@md-warning-container", md3.warning_container);
    add_color("@md-on-warning-container", md3.on_warning_container);

    // 预合成的 state layer / disabled 角色
    add_color("@md-primary-hover", md3.primary_hover);
    add_color("@md-primary-pressed", md3.primary_pressed);
    add_color("@md-error-hover", md3.error_hover);
    add_color("@md-error-pressed", md3.error_pressed);
    add_color("@md-secondary-container-hover", md3.secondary_container_hover);
    add_color("@md-secondary-container-pressed", md3.secondary_container_pressed);
    add_color("@md-surface-hover", md3.surface_hover);
    add_color("@md-surface-pressed", md3.surface_pressed);
    add_color("@md-surface-container-hover", md3.surface_container_hover);
    add_color("@md-surface-container-pressed", md3.surface_container_pressed);
    add_color("@md-surface-container-high-hover", md3.surface_container_high_hover);
    add_color("@md-surface-container-high-pressed", md3.surface_container_high_pressed);
    add_color("@md-surface-bright-hover", md3.surface_bright_hover);
    add_color("@md-surface-bright-pressed", md3.surface_bright_pressed);
    add_color("@md-disabled-container", md3.disabled_container);
    add_color("@md-disabled-content", md3.disabled_content);
    add_color("@md-media-background", md3.media_background);
    add_color("@md-media-bar", md3.media_bar);
    add_color("@md-media-on-surface", md3.media_on_surface);
    add_color("@md-media-on-surface-variant", md3.media_on_surface_variant);
    add_color("@md-media-hover", md3.media_hover);

    // 兼容旧 QSS / 第三方 provider 的语义 token，值同样来自 MD3
    add_color("@accent-selected", palette.accent.selected);
    add_color("@accent-pressed", palette.accent.pressed);
    add_color("@accent-hover", palette.accent.hover);
    add_color("@accent-soft", palette.accent.soft);
    add_color("@accent-text", palette.accent.text);
    add_color("@accent", palette.accent.accent);
    add_color("@chrome-text", palette.chrome_text);
    add_color("@chrome", palette.chrome);
    add_color("@titlebar-border", palette.titlebar_border);
    add_color("@titlebar-bg", palette.titlebar_bg);
    add_color("@info-card-border", palette.info_card_border);
    add_color("@info-card-bg", palette.info_card_bg);
    add_color("@badge-restart-border", palette.badge_restart_border);
    add_color("@badge-restart-bg", palette.badge_restart_bg);
    add_color("@badge-restart-ink", palette.badge_restart_ink);
    add_color("@code-bg", palette.code_bg);
    add_color("@glass-canvas", palette.glass_canvas);
    add_color("@glass-card", palette.glass_card);
    add_color("@glass-soft", palette.glass_soft);
    add_color("@glass-panel", palette.glass_panel);
    add_color("@card", palette.card);
    add_color("@canvas", palette.canvas);
    add_color("@surface-alt", palette.surface_alt);
    add_color("@surface", palette.surface);
    add_color("@border", palette.border);
    add_color("@ink-soft", palette.ink_soft);
    add_color("@ink-faint", palette.ink_faint);
    add_color("@ink-muted", palette.ink_muted);
    add_color("@ink", palette.ink);
    add_color("@base-surface-alt", palette.base_surface_alt);
    add_color("@base-surface-disabled", palette.base_surface_disabled);
    add_color("@base-surface", palette.base_surface);
    add_color("@base-control-pressed", palette.base_control_pressed);
    add_color("@base-control", palette.base_control);
    add_color("@base-card", palette.base_card);
    add_color("@base-border-soft", palette.base_border_soft);
    add_color("@base-border", palette.base_border);
    add_color("@base-input-bg", palette.base_input_bg);
    add_color("@base-hover", palette.base_hover);
    add_color("@base-ink-muted", palette.base_ink_muted);
    add_color("@base-ink-weak", palette.base_ink_weak);
    add_color("@base-ink-disabled", palette.base_ink_disabled);
    add_color("@base-ink", palette.base_ink);
    add_color("@danger-soft", palette.danger_soft);
    add_color("@danger", palette.danger);
    add_color("@success", palette.success);
    add_color("@banner-info-bg", palette.banner_info_bg);
    add_color("@banner-info-ink", palette.banner_info_ink);
    add_color("@banner-warning-bg", palette.banner_warning_bg);
    add_color("@banner-warning-ink", palette.banner_warning_ink);
    add_color("@banner-action-bg", palette.banner_action_bg);
    add_color("@banner-action-ink", palette.banner_action_ink);
    add_color("@banner-action-primary-bg", palette.banner_action_primary_bg);
    add_color("@banner-action-primary-ink", palette.banner_action_primary_ink);
    add_color("@banner-action-primary-hover", palette.banner_action_primary_hover);
    add_color("@banner-action-secondary-ink", palette.banner_action_secondary_ink);
    add_color("@banner-action-secondary-border", palette.banner_action_secondary_border);
    add_color("@banner-action-secondary-hover-bg", palette.banner_action_secondary_hover_bg);

    // 非颜色令牌
    add_text("@icon-arrow-up", palette.dark ? QStringLiteral(":/resources/icons/svg/arrow_up_on_dark.svg")
                                            : QStringLiteral(":/resources/icons/svg/arrow_up.svg"));
    add_text("@icon-arrow-down", palette.dark ? QStringLiteral(":/resources/icons/svg/arrow_down_on_dark.svg")
                                              : QStringLiteral(":/resources/icons/svg/arrow_down.svg"));
    // 功能区窗口按钮图标：深色主题用浅色稿，浅色主题用深色稿
    add_text("@icon-titlebar-min", palette.dark ? QStringLiteral(":/SARibbon/image/resource/Titlebar_Min_Hover.svg")
                                                : QStringLiteral(":/SARibbon/image/resource/Titlebar_Min.svg"));
    add_text("@icon-titlebar-max", palette.dark ? QStringLiteral(":/SARibbon/image/resource/Titlebar_Max_Hover.svg")
                                                : QStringLiteral(":/SARibbon/image/resource/Titlebar_Max.svg"));
    add_text("@icon-titlebar-restore", palette.dark
                                           ? QStringLiteral(":/SARibbon/image/resource/Titlebar_Normal_Hover.svg")
                                           : QStringLiteral(":/SARibbon/image/resource/Titlebar_Normal.svg"));
    add_text("@space-xs", QString::number(design_tokens::kSpaceXs) + QStringLiteral("px"));
    add_text("@space-sm", QString::number(design_tokens::kSpaceSm) + QStringLiteral("px"));
    add_text("@space-md", QString::number(design_tokens::kSpaceMd) + QStringLiteral("px"));
    add_text("@space-lg", QString::number(design_tokens::kSpaceLg) + QStringLiteral("px"));
    add_text("@space-xl", QString::number(design_tokens::kSpaceXl) + QStringLiteral("px"));
    add_text("@radius-xs", QString::number(design_tokens::kRadiusXs) + QStringLiteral("px"));
    add_text("@radius-sm", QString::number(design_tokens::kRadiusSm) + QStringLiteral("px"));
    add_text("@radius-md", QString::number(design_tokens::kRadiusMd) + QStringLiteral("px"));
    add_text("@radius-lg", QString::number(design_tokens::kRadiusLg) + QStringLiteral("px"));
    add_text("@font-caption", QString::number(design_tokens::kFontCaption) + QStringLiteral("px"));
    add_text("@font-body", QString::number(design_tokens::kFontBody) + QStringLiteral("px"));
    add_text("@font-title", QString::number(design_tokens::kFontTitle) + QStringLiteral("px"));
    add_text("@font-heading", QString::number(design_tokens::kFontHeading) + QStringLiteral("px"));

    // 长 token 在前：@md-surface-container-lowest 不能被 @md-surface 抢先替换
    std::stable_sort(replacements.begin(), replacements.end(),
                     [](const QPair<QString, QString>& a, const QPair<QString, QString>& b) {
                         return a.first.size() > b.first.size();
                     });
    for (const auto& item : replacements) {
        result.replace(item.first, item.second, Qt::CaseInsensitive);
    }
    return result;
}

QString ResolveThemeSetting() {
    const QString from_env = qEnvironmentVariable("QWIDGET_THEME").trimmed().toLower();
    if (IsKnownTheme(from_env) || from_env == QLatin1String(kAppearanceThemeSystem)) {
        return from_env;
    }
    const QString configured = ConfigManager::instance()
                                   .get<QString>(QString::fromLatin1(kConfigAppearanceTheme),
                                                 QString::fromLatin1(kConfigAppearanceThemeDefault))
                                   .trimmed()
                                   .toLower();
    if (IsKnownTheme(configured) || configured == QLatin1String(kAppearanceThemeSystem)) {
        return configured;
    }
    return QString::fromLatin1(kAppearanceThemeSystem);
}

QString ResolveThemeId() {
    const QString setting = ResolveThemeSetting();
    if (IsKnownTheme(setting)) {
        return setting;
    }
    return ResolveThemeIdFrom(setting, IsSystemThemeDark());
}

bool IsSystemThemeDark() {
    return qApp != nullptr && system_theme::CurrentInfo().dark;
}

bool IsSystemThemeSetting(const QString& setting) {
    return !IsKnownTheme(setting.trimmed().toLower());
}

QString ResolveAccentHex() {
    const QString from_env = qEnvironmentVariable("QWIDGET_ACCENT").trimmed();
    if (QColor(from_env).isValid()) {
        return from_env;
    }
    const QString configured = ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigAppearanceAccent), QString::fromLatin1(kConfigAppearanceAccentDefault));
    return QColor(configured).isValid() ? configured : DefaultAccentHex();
}

QStringList UiFontFamilies() {
    // 第一次调用时应用还没设置过随包字体，此时拿到的是系统默认字体族；
    // 之后切回“系统默认”要靠它恢复，不能直接读当前 app font
    static const QString system_family = []() {
        if (qApp != nullptr) {
            return QApplication::font().family();
        }
        return QStringLiteral("Microsoft YaHei");
    }();
    QString configured =
        ConfigManager::instance()
            .get<QString>(QString::fromLatin1(kConfigUiFont), QString::fromLatin1(kConfigUiFontDefault))
            .trimmed()
            .toLower();
    // 旧版本的单独 Inter / 思源黑体选项都并入组合字体
    if (configured == QLatin1String("inter") || configured == QLatin1String("source-han-sans")) {
        configured = QString::fromLatin1(kUiFontInterSourceHan);
    }
    if (configured.isEmpty() || configured == QLatin1String(kUiFontDefault)) {
        return {system_family};
    }

    struct FontSpec {
        const char* id;
        QStringList files;
        QStringList families;
    };
    static const QVector<FontSpec> specs = {
        {kUiFontMiSans,
         {QStringLiteral("MiSans-Regular.ttf"), QStringLiteral("MiSans-Demibold.ttf")},
         {QStringLiteral("MiSans")}},
        {kUiFontInterSourceHan,
         {QStringLiteral("Inter-Regular.ttf"), QStringLiteral("Inter-SemiBold.ttf"),
          QStringLiteral("SourceHanSansCN-Regular.ttf"), QStringLiteral("SourceHanSansCN-Bold.ttf")},
         {QStringLiteral("Inter"), QStringLiteral("Source Han Sans CN")}},
    };
    static QHash<QString, QStringList> resolved;
    const auto cached = resolved.constFind(configured);
    if (cached != resolved.constEnd()) {
        return cached.value();
    }

    const QDir font_dir(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("fonts")));
    for (const FontSpec& spec : specs) {
        if (configured != QLatin1String(spec.id)) {
            continue;
        }
        // 只注册选中的字体，避免未选中的随包字体混进 QFontDatabase 影响回退链
        bool loaded = true;
        for (const QString& file : spec.files) {
            if (QFontDatabase::addApplicationFont(font_dir.filePath(file)) < 0) {
                loaded = false;
            }
        }
        const QStringList families = loaded ? spec.families : QStringList{system_family};
        resolved.insert(configured, families);
        return families;
    }
    resolved.insert(configured, {system_family});
    return {system_family};
}

bool IsDarkTheme() {
    return qApp != nullptr && qApp->property("appearanceTheme").toString() == QLatin1String(kThemeDark);
}

MaterialMode ParseMaterialMode(const QString& material) {
    const QString normalized = material.trimmed().toLower();
    if (normalized == QLatin1String(kAppearanceWindowMaterialMica)) {
        return MaterialMode::Mica;
    }
    if (normalized == QLatin1String(kAppearanceWindowMaterialAcrylic)) {
        return MaterialMode::Acrylic;
    }
    return MaterialMode::Off;
}

QString CurrentAccentHex() {
    if (qApp != nullptr) {
        const QString accent = qApp->property("accentColor").toString();
        if (QColor(accent).isValid()) {
            return accent;
        }
    }
    return DefaultAccentHex();
}

ThemePalette CurrentThemePalette() {
    if (qApp == nullptr) {
        return ResolveThemePalette(QString::fromLatin1(kThemeLight), DefaultAccentHex());
    }
    const MaterialMode material = ParseMaterialMode(qApp->property("windowMaterial").toString());
    if (qApp->property("themeSource").toString() == QLatin1String("system")) {
        const system_theme::Info info = system_theme::CurrentInfo();
        const QString theme = info.dark ? QString::fromLatin1(kThemeDark) : QString::fromLatin1(kThemeLight);
        const QString accent = info.accent.isValid() ? info.accent.name() : DefaultAccentHex();
        return ResolveThemePalette(theme, accent, material);
    }
    const QString theme = qApp->property("appearanceTheme").toString();
    const QString accent = qApp->property("accentColor").toString();
    return ResolveThemePalette(theme.isEmpty() ? QString::fromLatin1(kThemeLight) : theme,
                               accent.isEmpty() ? DefaultAccentHex() : accent, material);
}

AccentPalette CurrentAccentPalette() {
    return CurrentThemePalette().accent;
}

void ApplyStyleSheet(QApplication& app, const QString& theme_setting, const QString& style_root,
                     const QString& accent_hex, const QString& window_material) {
    EnsureStyleResources();
    system_theme::CaptureBasePalette(app);
    const QString setting = theme_setting.trimmed().toLower();
    const bool system_mode = !IsKnownTheme(setting);
    const MaterialMode material_mode = ParseMaterialMode(window_material);
    const QString material_id =
        material_mode == MaterialMode::Mica
            ? QStringLiteral("mica")
            : (material_mode == MaterialMode::Acrylic ? QStringLiteral("acrylic") : QStringLiteral("off"));

    QString theme;
    QString effective_accent;
    if (system_mode) {
        // 系统模式只从系统取深浅色与 source color；实际角色全部由 MD3 重新生成
        const system_theme::Info info = system_theme::CurrentInfo();
        theme = info.dark ? QString::fromLatin1(kThemeDark) : QString::fromLatin1(kThemeLight);
        effective_accent = info.accent.isValid() ? info.accent.name() : DefaultAccentHex();
    } else {
        theme = setting;
        effective_accent = accent_hex.isEmpty() ? ResolveAccentHex() : accent_hex;
    }
    const ThemePalette palette = ResolveThemePalette(theme, effective_accent, material_mode);
    const QPalette app_palette = MakeQPalette(palette.md3);

    app.setProperty("themeSource", system_mode ? QStringLiteral("system") : QStringLiteral("manual"));
    app.setProperty("appearanceTheme", theme);
    app.setProperty("accentColor", effective_accent);
    app.setProperty("windowMaterial", material_id);
    const QStringList ui_font_families = UiFontFamilies();
    app.setProperty("uiFontFamilies", ui_font_families);
    app.setProperty("uiFontFamily", ui_font_families.isEmpty() ? QString() : ui_font_families.last());
    system_theme::SetApplyingStyleSheet(true);
    app.setPalette(app_palette);
    system_theme::SetApplyingStyleSheet(false);

    // 全局字体走应用默认字体，不在 QSS 里用 `*` 铺 font-family
    QFont app_font = app.font();
#if QT_VERSION >= QT_VERSION_CHECK(5, 13, 0)
    app_font.setFamilies(ui_font_families);
#else
    // Qt 5.12 不支持字体族回退列表，只能退回首族
    app_font.setFamily(ui_font_families.isEmpty() ? QString() : ui_font_families.first());
#endif
    app.setFont(app_font);

    const QString root = style_root.isEmpty()
                             ? QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("qss"))
                             : style_root;
    // 底座层：qss/base/*.qss，顺序表见上；项目层：qss/app.qss，放最后，
    // objectName 规则覆盖底座。深浅主题的差异全部由令牌替换
    QString sheet;
    const QDir base_dir(QDir(root).filePath(QStringLiteral("base")));
    for (const char* name : kBaseSheets) {
        const QString base_sheet = ReadSheet(base_dir.filePath(QString::fromLatin1(name)));
        if (base_sheet.isEmpty()) {
            continue;
        }
        if (!sheet.isEmpty()) {
            sheet += QLatin1Char('\n');
        }
        sheet += base_sheet;
    }

    const QString app_path = QDir(root).filePath(QStringLiteral("app.qss"));
    const QString app_sheet = ReadSheet(app_path);
    if (app_sheet.isEmpty()) {
        qWarning("项目层样式表读取失败，将无自定义样式：%s", qPrintable(app_path));
    } else {
        if (!sheet.isEmpty()) {
            sheet += QLatin1Char('\n');
        }
        sheet += app_sheet;
    }

    for (const StyleSheetProvider& provider : StyleSheetProviders()) {
        if (!provider) {
            continue;
        }
        const QString extra = provider();
        if (extra.isEmpty()) {
            continue;
        }
        if (!sheet.isEmpty()) {
            sheet += QLatin1Char('\n');
        }
        sheet += extra;
    }

    app.setStyleSheet(ApplyStyleTokens(sheet, palette));
}

void RegisterStyleSheetProvider(StyleSheetProvider provider) {
    StyleSheetProviders().append(std::move(provider));
}

}  // namespace theme_style
