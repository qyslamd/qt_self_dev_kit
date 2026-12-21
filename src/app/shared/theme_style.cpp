#include "theme_style.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "shared/design_tokens.h"
#include "shared/system_theme.h"
#include "shared/tab_palette.h"
#include "shared/theme_resolve.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QFontDatabase>
#include <QHash>
#include <QPalette>
#include <cmath>
#include <utility>

namespace theme_style {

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

QColor ShiftLightness(const QColor& color, qreal delta) {
    qreal h = 0.0;
    qreal s = 0.0;
    qreal l = 0.0;
    qreal a = 1.0;
    color.getHslF(&h, &s, &l, &a);
    return QColor::fromHslF(h, s, qBound(0.0, l + delta, 1.0), a);
}

QColor Blend(const QColor& color, const QColor& background, qreal ratio) {
    const qreal keep = qBound(0.0, ratio, 1.0);
    const qreal other = 1.0 - keep;
    return QColor::fromRgbF(color.redF() * keep + background.redF() * other,
                            color.greenF() * keep + background.greenF() * other,
                            color.blueF() * keep + background.blueF() * other);
}

qreal RelativeLuminance(const QColor& color) {
    const auto channel = [](qreal value) {
        return value <= 0.03928 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * channel(color.redF()) + 0.7152 * channel(color.greenF()) + 0.0722 * channel(color.blueF());
}

QColor TextOn(const QColor& background) {
    const qreal luminance = RelativeLuminance(background);
    const qreal white_contrast = 1.05 / (luminance + 0.05);
    const qreal dark_contrast = (luminance + 0.05) / 0.05;
    return white_contrast >= dark_contrast ? QColor(0xFF, 0xFF, 0xFF) : QColor(0x1F, 0x29, 0x37);
}

QPalette MakeDarkPalette(const AccentPalette& accent) {
    QPalette palette;
    palette.setColor(QPalette::Window, QColor(0x1e, 0x1e, 0x1e));
    palette.setColor(QPalette::WindowText, QColor(0xe6, 0xed, 0xf3));
    palette.setColor(QPalette::Base, QColor(0x1e, 0x1e, 0x1e));
    palette.setColor(QPalette::AlternateBase, QColor(0x25, 0x25, 0x26));
    palette.setColor(QPalette::Text, QColor(0xc9, 0xd1, 0xd9));
    palette.setColor(QPalette::Button, QColor(0x2d, 0x2d, 0x30));
    palette.setColor(QPalette::ButtonText, QColor(0xc9, 0xd1, 0xd9));
    palette.setColor(QPalette::Mid, QColor(0x3a, 0x3a, 0x3e));
    palette.setColor(QPalette::Highlight, accent.accent);
    palette.setColor(QPalette::HighlightedText, accent.text);
    palette.setColor(QPalette::ToolTipBase, QColor(0x25, 0x25, 0x26));
    palette.setColor(QPalette::ToolTipText, QColor(0xc9, 0xd1, 0xd9));
    palette.setColor(QPalette::PlaceholderText, QColor(0x8b, 0x94, 0x9e));
    return palette;
}

QPalette MakeSchemePalette(const ThemePalette& palette) {
    QPalette result;
    result.setColor(QPalette::Window, palette.canvas);
    result.setColor(QPalette::WindowText, palette.ink);
    result.setColor(QPalette::Base, palette.surface);
    result.setColor(QPalette::AlternateBase, palette.surface_alt);
    result.setColor(QPalette::Text, palette.ink);
    result.setColor(QPalette::Button, palette.surface_alt);
    result.setColor(QPalette::ButtonText, TextOn(palette.surface_alt));
    result.setColor(QPalette::Mid, palette.border);
    result.setColor(QPalette::Highlight, palette.accent.accent);
    result.setColor(QPalette::HighlightedText, palette.accent.text);
    result.setColor(QPalette::ToolTipBase, palette.surface);
    result.setColor(QPalette::ToolTipText, palette.ink);
    result.setColor(QPalette::PlaceholderText, palette.ink_muted);
    return result;
}

QPalette MakeLightPalette(const AccentPalette& accent) {
    QPalette palette;
    palette.setColor(QPalette::Window, QColor(0xf7, 0xf7, 0xf9));
    palette.setColor(QPalette::WindowText, QColor(0x20, 0x21, 0x24));
    palette.setColor(QPalette::Base, QColor(0xff, 0xff, 0xff));
    palette.setColor(QPalette::AlternateBase, QColor(0xf2, 0xf2, 0xf5));
    palette.setColor(QPalette::Text, QColor(0x20, 0x21, 0x24));
    palette.setColor(QPalette::Button, QColor(0xf0, 0xf0, 0xf2));
    palette.setColor(QPalette::ButtonText, QColor(0x20, 0x21, 0x24));
    palette.setColor(QPalette::Mid, QColor(0xd0, 0xd0, 0xd4));
    palette.setColor(QPalette::Highlight, accent.accent);
    palette.setColor(QPalette::HighlightedText, accent.text);
    palette.setColor(QPalette::ToolTipBase, QColor(0xff, 0xff, 0xff));
    palette.setColor(QPalette::ToolTipText, QColor(0x20, 0x21, 0x24));
    palette.setColor(QPalette::PlaceholderText, QColor(0x80, 0x83, 0x8a));
    return palette;
}

QColor PaletteColorOr(const QPalette& palette, QPalette::ColorRole role, const QColor& fallback) {
    const QColor color = palette.color(role);
    return color.isValid() ? color : fallback;
}

// 玻璃令牌的 alpha 决定材质透出多少。云母取桌面壁纸、相对稳定，可以更透；
// 亚克力会随背后内容变化，文字可读性风险更高，所以更实。每层同时给出
// 深色/浅色两套值，浅色底在深色壁纸上更容易发灰，保留稍高的不透明度
void ResolveGlassColors(ThemePalette* palette) {
    palette->glass_canvas = palette->surface;
    palette->glass_card = palette->surface_alt;
    palette->glass_soft = palette->accent.soft;
    palette->glass_panel = palette->dark ? QColor(0x1C, 0x1C, 0x1E) : palette->surface;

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

// 把系统 QPalette 的角色简单映射成 ThemePalette：强调色直接取系统 Highlight/系统
// accent，其余表面/文字/边框也取系统角色，只对缺失角色和派生令牌做兜底混合
ThemePalette ResolveSystemThemePalette(const QPalette& palette, const system_theme::Info& info, MaterialMode material) {
    ThemePalette result;
    result.dark = info.dark;
    result.explicit_roles = false;
    result.material = material;

    const QColor window =
        PaletteColorOr(palette, QPalette::Window, info.dark ? QColor(0x1E, 0x1E, 0x1E) : QColor(0xF0, 0xF0, 0xF0));
    const QColor base =
        PaletteColorOr(palette, QPalette::Base, info.dark ? QColor(0x1E, 0x1E, 0x1E) : QColor(0xFF, 0xFF, 0xFF));
    QColor alt = PaletteColorOr(palette, QPalette::AlternateBase, Blend(base, window, 0.5));
    if (alt == base) {
        alt = Blend(base, window, 0.5);
    }
    const QColor text =
        PaletteColorOr(palette, QPalette::Text, info.dark ? QColor(0xE6, 0xED, 0xF3) : QColor(0x1F, 0x29, 0x33));
    const QColor button =
        PaletteColorOr(palette, QPalette::Button, info.dark ? QColor(0x2D, 0x2D, 0x30) : QColor(0xF0, 0xF0, 0xF0));
    const QColor mid = PaletteColorOr(palette, QPalette::Mid, Blend(text, base, 0.2));
    const QColor highlight = PaletteColorOr(palette, QPalette::Highlight, QColor(DefaultAccentHex()));
    const QColor accent = info.accent.isValid() ? info.accent : highlight;
    const QColor placeholder = PaletteColorOr(palette, QPalette::PlaceholderText, Blend(text, base, 0.55));
    // Windows 标题栏是否使用强调色由 ColorPrevalence 决定；不开时用系统中性窗口色。
    // Linux 等平台没有对应概念，chrome 用系统 palette 的窗口色。
    const QColor chrome = info.window_frame_colorized ? accent : window;

    result.canvas = chrome;
    result.chrome = chrome;
    result.chrome_text = TextOn(chrome);
    result.surface = tab_palette::ContentSurface(base, chrome, info.dark);
    result.surface_alt = alt;
    result.border = mid;
    result.ink = text;
    result.ink_muted = placeholder;

    result.accent.accent = accent;
    result.accent.hover = ShiftLightness(accent, 0.08);
    result.accent.pressed = ShiftLightness(accent, -0.10);
    result.accent.selected = ShiftLightness(accent, -0.20);
    result.accent.soft = Blend(accent, result.surface, 0.16);
    result.accent.text = TextOn(accent);

    result.titlebar_bg = chrome;
    result.titlebar_border = ShiftLightness(chrome, -0.05);
    result.card = base;
    result.ink_soft = Blend(result.ink, result.surface, 0.72);
    result.ink_faint = Blend(result.ink, result.surface, 0.40);
    result.info_card_bg = Blend(accent, result.surface, 0.14);
    result.info_card_border = Blend(accent, result.surface, 0.30);
    const QColor warning = QColor(0xD9, 0x77, 0x06);
    result.badge_restart_bg = Blend(warning, result.surface, 0.20);
    result.badge_restart_ink = TextOn(result.badge_restart_bg);
    result.badge_restart_border = Blend(result.badge_restart_ink, result.badge_restart_bg, 0.40);
    result.code_bg = ShiftLightness(result.surface, -0.03);

    result.base_surface = base;
    result.base_surface_alt = alt;
    result.base_control = button;
    result.base_card = Blend(base, window, 0.5);
    result.base_surface_disabled = Blend(text, base, info.dark ? 0.15 : 0.12);
    result.base_border = mid;
    result.base_border_soft = Blend(mid, base, 0.55);
    result.base_ink = text;
    result.base_ink_muted = placeholder;
    result.base_ink_weak = Blend(text, base, 0.55);
    result.base_ink_disabled = Blend(text, base, 0.35);
    result.base_input_bg = base;
    result.base_input_bg.setAlphaF(0.85);
    result.base_hover = info.dark ? button : result.base_surface_disabled;
    result.base_control_pressed =
        info.dark ? result.base_surface_disabled : ShiftLightness(result.base_surface_disabled, -0.02);
    result.danger = info.dark ? QColor(0xF8, 0x51, 0x49) : QColor(0xD1, 0x34, 0x38);
    result.danger_soft = info.dark ? QColor(0x3A, 0x20, 0x24) : QColor(0xFA, 0xE3, 0xE4);
    result.success = info.dark ? QColor(0x56, 0xD3, 0x64) : QColor(0x1E, 0x7B, 0x34);

    result.banner_info_bg = Blend(accent, result.surface, 0.16);
    result.banner_info_ink = TextOn(result.banner_info_bg);
    result.banner_warning_bg = Blend(warning, result.surface, 0.20);
    result.banner_warning_ink = TextOn(result.banner_warning_bg);
    result.banner_action_bg = alt;
    result.banner_action_ink = TextOn(result.banner_action_bg);
    result.banner_action_primary_bg = result.banner_action_ink;
    result.banner_action_primary_ink = result.banner_action_bg;
    result.banner_action_primary_hover = Blend(result.banner_action_ink, result.banner_action_bg, 0.85);
    result.banner_action_secondary_ink = result.banner_action_ink;
    result.banner_action_secondary_border = Blend(result.banner_action_ink, result.banner_action_bg, 0.35);
    result.banner_action_secondary_hover_bg = Blend(result.banner_action_ink, result.banner_action_bg, 0.12);
    ResolveGlassColors(&result);
    return result;
}

QVector<StyleSheetProvider>& StyleSheetProviders() {
    static QVector<StyleSheetProvider> providers;
    return providers;
}

}  // namespace

const QVector<AccentPreset>& AccentPresets() {
    // Windows 11 设置 -> 个性化 -> 颜色 的 48 色强调色调色板，按界面顺序排列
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

const QVector<ColorScheme>& ColorSchemes() {
    // 内置方案：用户只能选，不能配。留空的字段按 ResolveThemePalette 的规则推导
    static const QVector<ColorScheme> schemes = {
        // 黑底 + 银灰 hover + 荧光绿高亮；银灰落在 accent_hover 上，
        // 这样按钮/选中态的悬停背景换成银灰，文字仍是 accent_text（深色），对比度够
        {QStringLiteral("night-neon"), QStringLiteral("霓虹夜色"), true, true, QColor(0x0F, 0x16, 0x18),
         QColor(0x15, 0x1F, 0x21), QColor(), QColor(), QColor(), QColor(), QColor(0xCF, 0xFA, 0x48),
         QColor(0xB0, 0xBB, 0xBC), QColor(), QColor()},
    };
    return schemes;
}

const ColorScheme* FindColorScheme(const QString& id) {
    for (const ColorScheme& scheme : ColorSchemes()) {
        if (scheme.id == id) {
            return &scheme;
        }
    }
    return nullptr;
}

ThemePalette ResolveThemePalette(const QString& theme_id, const QString& accent_hex, const QString& scheme_id,
                                 MaterialMode material) {
    ThemePalette result;
    result.material = material;
    const ColorScheme* scheme = FindColorScheme(scheme_id);
    if (scheme != nullptr && scheme->explicit_roles) {
        result.explicit_roles = true;
        result.dark = scheme->dark_base;
        result.canvas = scheme->canvas.isValid() ? scheme->canvas : QColor(0x1E, 0x1E, 0x1E);
        result.surface =
            scheme->surface.isValid() ? scheme->surface : ShiftLightness(result.canvas, result.dark ? 0.03 : -0.03);
        result.surface_alt = scheme->surface_alt.isValid() ? scheme->surface_alt
                                                           : ShiftLightness(result.surface, result.dark ? 0.04 : -0.04);
        result.ink = scheme->ink.isValid() ? scheme->ink : TextOn(result.surface);
        result.border = scheme->border.isValid() ? scheme->border : Blend(result.ink, result.surface, 0.18);
        result.ink_muted = scheme->ink_muted.isValid() ? scheme->ink_muted : Blend(result.ink, result.surface, 0.62);

        // 显式方案的强调色按原值用，不跟着深色主题再提亮一档
        const QColor accent = scheme->accent.isValid() ? scheme->accent : QColor(DefaultAccentHex());
        result.accent.accent = accent;
        result.accent.hover = scheme->accent_hover.isValid() ? scheme->accent_hover : ShiftLightness(accent, 0.08);
        result.accent.pressed =
            scheme->accent_pressed.isValid() ? scheme->accent_pressed : ShiftLightness(accent, -0.10);
        // 选中/勾选态用强调色压暗一档：混向表面会让浅色强调色变暗，配 accent-text 对比不够
        result.accent.selected = ShiftLightness(accent, -0.20);
        result.accent.soft = Blend(accent, result.surface, 0.14);
        result.accent.text = scheme->accent_text.isValid() ? scheme->accent_text : TextOn(accent);
        result.chrome = result.accent.accent;
        result.chrome_text = result.accent.text;

        // 底座层角色：从同一套锚点推，深浅方向跟 dark_base
        const qreal up = result.dark ? 1.0 : -1.0;
        result.base_surface = result.surface;
        result.base_surface_alt = result.surface_alt;
        result.base_control = ShiftLightness(result.surface, up * 0.05);
        result.base_card = ShiftLightness(result.surface, up * 0.02);
        result.base_surface_disabled = ShiftLightness(result.surface, up * 0.08);
        result.base_border = result.border;
        result.base_border_soft = Blend(result.border, result.surface, 0.55);
        result.base_ink = result.ink;
        result.base_ink_muted = result.ink_muted;
        result.base_ink_weak = Blend(result.ink_muted, result.surface, 0.65);
        result.base_ink_disabled = Blend(result.ink, result.surface, 0.35);

        // 横幅：info 用强调色染底，warning 用语义警告色，action 用次要表面；
        // 文字一律按底色取对比色，保证任何方案下都读得清
        result.banner_info_bg = Blend(result.accent.accent, result.surface, 0.16);
        result.banner_info_ink = TextOn(result.banner_info_bg);
        result.banner_warning_bg = Blend(QColor(0xD9, 0x77, 0x06), result.surface, 0.20);
        result.banner_warning_ink = TextOn(result.banner_warning_bg);
        result.banner_action_bg = result.surface_alt;
        result.banner_action_ink = TextOn(result.banner_action_bg);
        result.banner_action_primary_bg = result.banner_action_ink;
        result.banner_action_primary_ink = result.banner_action_bg;
        result.banner_action_primary_hover = Blend(result.banner_action_ink, result.banner_action_bg, 0.85);
        result.banner_action_secondary_ink = result.banner_action_ink;
        result.banner_action_secondary_border = Blend(result.banner_action_ink, result.banner_action_bg, 0.35);
        result.banner_action_secondary_hover_bg = Blend(result.banner_action_ink, result.banner_action_bg, 0.12);

        // 项目层新增角色：标题栏比表面略亮/略暗，次要文字取 ink 与 surface 之间
        result.titlebar_bg = ShiftLightness(result.surface, result.dark ? 0.04 : -0.02);
        result.titlebar_border = ShiftLightness(result.titlebar_bg, -0.05);
        result.card = result.dark ? result.surface_alt : result.surface;
        result.ink_soft = Blend(result.ink, result.surface, 0.72);
        result.ink_faint = Blend(result.ink, result.surface, 0.40);
        result.info_card_bg = Blend(result.accent.accent, result.surface, 0.14);
        result.info_card_border = Blend(result.accent.accent, result.surface, 0.30);
        result.badge_restart_bg = result.banner_warning_bg;
        result.badge_restart_ink = result.banner_warning_ink;
        result.badge_restart_border = Blend(result.banner_warning_ink, result.banner_warning_bg, 0.40);
        result.code_bg = result.canvas;
        result.base_input_bg = result.base_surface;
        result.base_input_bg.setAlphaF(0.85);
        result.base_hover = result.dark ? result.base_control : result.base_surface_disabled;
        result.base_control_pressed =
            result.dark ? result.base_surface_disabled : ShiftLightness(result.base_surface_disabled, -0.02);
        result.danger = result.dark ? QColor(0xF8, 0x51, 0x49) : QColor(0xD1, 0x34, 0x38);
        result.danger_soft = result.dark ? QColor(0x3A, 0x20, 0x24) : QColor(0xFA, 0xE3, 0xE4);
        result.success = result.dark ? QColor(0x56, 0xD3, 0x64) : QColor(0x1E, 0x7B, 0x34);
        ResolveGlassColors(&result);
        return result;
    }

    // auto：等价于旧行为，主题 + 强调色推导
    const bool dark = theme_id == QLatin1String(kThemeDark);
    result.dark = dark;
    result.accent = MakeAccentPalette(accent_hex.isEmpty() ? DefaultAccentHex() : accent_hex, dark);
    result.canvas = result.accent.accent;
    result.chrome = result.accent.accent;
    result.chrome_text = result.accent.text;
    if (dark) {
        result.surface = QColor(0x1E, 0x1E, 0x1E);
        result.surface_alt = QColor(0x25, 0x25, 0x26);
        result.border = QColor(0x34, 0x36, 0x3A);
        result.ink = QColor(0xE6, 0xED, 0xF3);
        result.ink_muted = QColor(0x9A, 0xA4, 0xAE);

        result.base_surface = QColor(0x1E, 0x1E, 0x1E);
        result.base_surface_alt = QColor(0x25, 0x25, 0x26);
        result.base_control = QColor(0x2D, 0x2D, 0x30);
        result.base_card = QColor(0x1E, 0x1E, 0x1E);
        result.base_surface_disabled = QColor(0x3A, 0x3A, 0x3A);
        result.base_border = QColor(0x45, 0x45, 0x45);
        result.base_border_soft = QColor(0x3A, 0x3A, 0x3A);
        result.base_ink = QColor(0xC9, 0xD1, 0xD9);
        result.base_ink_muted = QColor(0x9A, 0xA4, 0xB2);
        result.base_ink_weak = QColor(0x8B, 0x94, 0x9E);
        result.base_ink_disabled = QColor(0x6E, 0x76, 0x81);

        result.banner_info_bg = QColor(0x3A, 0x2C, 0x00);
        result.banner_info_ink = QColor(0xFC, 0xD3, 0x4D);
        result.banner_warning_bg = QColor(0x4A, 0x1D, 0x00);
        result.banner_warning_ink = QColor(0xFD, 0xBA, 0x74);
        result.banner_action_bg = QColor(0xFD, 0xF6, 0xE3);
        result.banner_action_ink = QColor(0x8A, 0x6D, 0x3B);
        result.banner_action_primary_bg = QColor(0x8A, 0x6D, 0x3B);
        result.banner_action_primary_ink = QColor(0xFF, 0xFF, 0xFF);
        result.banner_action_primary_hover = QColor(0xA1, 0x7C, 0x43);
        result.banner_action_secondary_ink = QColor(0x8A, 0x6D, 0x3B);
        result.banner_action_secondary_border = QColor(0xE0, 0xD3, 0xB0);
        result.banner_action_secondary_hover_bg = QColor(0xFF, 0xF2, 0xCC);

        result.titlebar_bg = QColor(0x2B, 0x2B, 0x2E);
        result.titlebar_border = QColor(0x20, 0x20, 0x23);
        result.card = QColor(0x25, 0x25, 0x26);
        result.ink_soft = QColor(0xB6, 0xBE, 0xC8);
        result.ink_faint = QColor(0x6E, 0x76, 0x81);
        result.info_card_bg = QColor(0x1F, 0x2A, 0x33);
        result.info_card_border = QColor(0x2B, 0x3B, 0x45);
        result.badge_restart_bg = QColor(0x3A, 0x2E, 0x1A);
        result.badge_restart_ink = QColor(0xD2, 0x99, 0x22);
        result.badge_restart_border = QColor(0x6E, 0x5A, 0x2A);
        result.code_bg = QColor(0x16, 0x16, 0x16);
        result.base_input_bg = QColor(0x1E, 0x1E, 0x1E);
        result.base_input_bg.setAlphaF(0.85);
        result.base_hover = QColor(0x2D, 0x2D, 0x30);
        result.base_control_pressed = QColor(0x3A, 0x3A, 0x3A);
        result.danger = QColor(0xF8, 0x51, 0x49);
        result.danger_soft = QColor(0x3A, 0x20, 0x24);
        result.success = QColor(0x56, 0xD3, 0x64);
    } else {
        result.surface = QColor(0xFF, 0xFF, 0xFF);
        result.surface_alt = QColor(0xF5, 0xF6, 0xF8);
        result.border = QColor(0xE5, 0xE7, 0xEB);
        result.ink = QColor(0x1F, 0x29, 0x33);
        result.ink_muted = QColor(0x6B, 0x72, 0x80);

        result.base_surface = QColor(0xFF, 0xFF, 0xFF);
        result.base_surface_alt = QColor(0xF5, 0xF6, 0xFA);
        result.base_control = QColor(0xF0, 0xF0, 0xF0);
        result.base_card = QColor(0xFA, 0xFA, 0xFA);
        result.base_surface_disabled = QColor(0xE0, 0xE0, 0xE0);
        result.base_border = QColor(0xCC, 0xCC, 0xCC);
        result.base_border_soft = QColor(0xE0, 0xE0, 0xE0);
        result.base_ink = QColor(0x33, 0x33, 0x33);
        result.base_ink_muted = QColor(0x66, 0x66, 0x66);
        result.base_ink_weak = QColor(0x99, 0x99, 0x99);
        result.base_ink_disabled = QColor(0xAA, 0xAA, 0xAA);

        result.banner_info_bg = QColor(0xFE, 0xF3, 0xC7);
        result.banner_info_ink = QColor(0x92, 0x40, 0x0E);
        result.banner_warning_bg = QColor(0xFE, 0xD7, 0xAA);
        result.banner_warning_ink = QColor(0x7C, 0x2D, 0x12);
        result.banner_action_bg = QColor(0xFD, 0xF6, 0xE3);
        result.banner_action_ink = QColor(0x8A, 0x6D, 0x3B);
        result.banner_action_primary_bg = QColor(0x8A, 0x6D, 0x3B);
        result.banner_action_primary_ink = QColor(0xFF, 0xFF, 0xFF);
        result.banner_action_primary_hover = QColor(0xA1, 0x7C, 0x43);
        result.banner_action_secondary_ink = QColor(0x8A, 0x6D, 0x3B);
        result.banner_action_secondary_border = QColor(0xE0, 0xD3, 0xB0);
        result.banner_action_secondary_hover_bg = QColor(0xFF, 0xF2, 0xCC);

        result.titlebar_bg = QColor(0xF7, 0xF7, 0xF9);
        result.titlebar_border = QColor(0xE3, 0xE3, 0xE6);
        result.card = QColor(0xFF, 0xFF, 0xFF);
        result.ink_soft = QColor(0x4B, 0x55, 0x63);
        result.ink_faint = QColor(0x9A, 0xA4, 0xAE);
        result.info_card_bg = QColor(0xEE, 0xF5, 0xFB);
        result.info_card_border = QColor(0xDB, 0xEA, 0xFE);
        result.badge_restart_bg = QColor(0xFF, 0xFA, 0xEB);
        result.badge_restart_ink = QColor(0xB5, 0x47, 0x08);
        result.badge_restart_border = QColor(0xFE, 0xDF, 0x89);
        result.code_bg = QColor(0xFA, 0xFA, 0xFB);
        result.base_input_bg = QColor(0xFF, 0xFF, 0xFF);
        result.base_input_bg.setAlphaF(0.85);
        result.base_hover = QColor(0xE0, 0xE0, 0xE0);
        result.base_control_pressed = QColor(0xDD, 0xDD, 0xDD);
        result.danger = QColor(0xD1, 0x34, 0x38);
        result.danger_soft = QColor(0xFA, 0xE3, 0xE4);
        result.success = QColor(0x1E, 0x7B, 0x34);
    }
    ResolveGlassColors(&result);
    return result;
}

AccentPalette MakeAccentPalette(const QString& accent_hex, bool dark_theme) {
    QColor base(accent_hex);
    if (!base.isValid()) {
        base = QColor(DefaultAccentHex());
    }

    AccentPalette palette;
    if (dark_theme) {
        // 深色主题整体提亮一档，避免选中态陷进背景
        palette.accent = ShiftLightness(base, 0.10);
        palette.hover = ShiftLightness(palette.accent, 0.08);
        palette.pressed = ShiftLightness(palette.accent, -0.10);
        palette.selected = Blend(palette.accent, QColor(0x1E, 0x1E, 0x1E), 0.35);
        palette.soft = Blend(palette.accent, QColor(0x1E, 0x1E, 0x1E), 0.18);
    } else {
        palette.accent = base;
        palette.hover = ShiftLightness(base, 0.08);
        palette.pressed = ShiftLightness(base, -0.10);
        palette.selected = ShiftLightness(base, -0.20);
        palette.soft = Blend(base, QColor(0xFF, 0xFF, 0xFF), 0.12);
    }
    palette.text = TextOn(palette.accent);
    return palette;
}

QString ApplyStyleTokens(const QString& qss, const ThemePalette& palette) {
    QString result = qss;
    // 长 token 必须排在短 token 前面
    const QPair<QString, QString> replacements[] = {
        {QStringLiteral("@accent-selected"), palette.accent.selected.name()},
        {QStringLiteral("@accent-pressed"), palette.accent.pressed.name()},
        {QStringLiteral("@accent-hover"), palette.accent.hover.name()},
        {QStringLiteral("@accent-soft"), palette.accent.soft.name()},
        {QStringLiteral("@accent-text"), palette.accent.text.name()},
        {QStringLiteral("@accent"), palette.accent.accent.name()},
        {QStringLiteral("@chrome-text"), palette.chrome_text.name()},
        {QStringLiteral("@chrome"), palette.chrome.name()},
        // 画布与表面：颜色方案接管这几个角色后，QSS 不再写死 hex
        {QStringLiteral("@titlebar-border"), palette.titlebar_border.name()},
        {QStringLiteral("@titlebar-bg"), palette.titlebar_bg.name()},
        {QStringLiteral("@info-card-border"), palette.info_card_border.name()},
        {QStringLiteral("@info-card-bg"), palette.info_card_bg.name()},
        {QStringLiteral("@badge-restart-border"), palette.badge_restart_border.name()},
        {QStringLiteral("@badge-restart-bg"), palette.badge_restart_bg.name()},
        {QStringLiteral("@badge-restart-ink"), palette.badge_restart_ink.name()},
        {QStringLiteral("@code-bg"), palette.code_bg.name()},
        {QStringLiteral("@glass-canvas"), CssColor(palette.glass_canvas)},
        {QStringLiteral("@glass-card"), CssColor(palette.glass_card)},
        {QStringLiteral("@glass-soft"), CssColor(palette.glass_soft)},
        {QStringLiteral("@glass-panel"), CssColor(palette.glass_panel)},
        {QStringLiteral("@card"), palette.card.name()},
        {QStringLiteral("@canvas"), palette.canvas.name()},
        {QStringLiteral("@surface-alt"), palette.surface_alt.name()},
        {QStringLiteral("@surface"), palette.surface.name()},
        {QStringLiteral("@border"), palette.border.name()},
        {QStringLiteral("@ink-soft"), palette.ink_soft.name()},
        {QStringLiteral("@ink-faint"), palette.ink_faint.name()},
        {QStringLiteral("@ink-muted"), palette.ink_muted.name()},
        {QStringLiteral("@ink"), palette.ink.name()},
        // 底座层角色：长 token 在前
        {QStringLiteral("@base-surface-alt"), palette.base_surface_alt.name()},
        {QStringLiteral("@base-surface-disabled"), palette.base_surface_disabled.name()},
        {QStringLiteral("@base-surface"), palette.base_surface.name()},
        {QStringLiteral("@base-control-pressed"), palette.base_control_pressed.name()},
        {QStringLiteral("@base-control"), palette.base_control.name()},
        {QStringLiteral("@base-card"), palette.base_card.name()},
        {QStringLiteral("@base-border-soft"), palette.base_border_soft.name()},
        {QStringLiteral("@base-border"), palette.base_border.name()},
        {QStringLiteral("@base-input-bg"), CssColor(palette.base_input_bg)},
        {QStringLiteral("@base-hover"), palette.base_hover.name()},
        {QStringLiteral("@base-ink-muted"), palette.base_ink_muted.name()},
        {QStringLiteral("@base-ink-weak"), palette.base_ink_weak.name()},
        {QStringLiteral("@base-ink-disabled"), palette.base_ink_disabled.name()},
        {QStringLiteral("@base-ink"), palette.base_ink.name()},
        // 语义状态色
        {QStringLiteral("@danger-soft"), palette.danger_soft.name()},
        {QStringLiteral("@danger"), palette.danger.name()},
        {QStringLiteral("@success"), palette.success.name()},
        // 底座层下拉箭头按深浅主题选两套 SVG 之一
        {QStringLiteral("@icon-arrow-up"), palette.dark ? QStringLiteral(":/resources/icons/svg/arrow_up_on_dark.svg")
                                                        : QStringLiteral(":/resources/icons/svg/arrow_up.svg")},
        {QStringLiteral("@icon-arrow-down"), palette.dark
                                                 ? QStringLiteral(":/resources/icons/svg/arrow_down_on_dark.svg")
                                                 : QStringLiteral(":/resources/icons/svg/arrow_down.svg")},
        // 横幅
        {QStringLiteral("@banner-info-bg"), palette.banner_info_bg.name()},
        {QStringLiteral("@banner-info-ink"), palette.banner_info_ink.name()},
        {QStringLiteral("@banner-warning-bg"), palette.banner_warning_bg.name()},
        {QStringLiteral("@banner-warning-ink"), palette.banner_warning_ink.name()},
        {QStringLiteral("@banner-action-bg"), palette.banner_action_bg.name()},
        {QStringLiteral("@banner-action-ink"), palette.banner_action_ink.name()},
        {QStringLiteral("@banner-action-primary-bg"), palette.banner_action_primary_bg.name()},
        {QStringLiteral("@banner-action-primary-ink"), palette.banner_action_primary_ink.name()},
        {QStringLiteral("@banner-action-primary-hover"), palette.banner_action_primary_hover.name()},
        {QStringLiteral("@banner-action-secondary-ink"), palette.banner_action_secondary_ink.name()},
        {QStringLiteral("@banner-action-secondary-border"), palette.banner_action_secondary_border.name()},
        {QStringLiteral("@banner-action-secondary-hover-bg"), palette.banner_action_secondary_hover_bg.name()},
        // 尺度令牌：QSS 只能写裸值，这里补一层名字，改一处全局生效
        {QStringLiteral("@space-xs"), QString::number(design_tokens::kSpaceXs) + QStringLiteral("px")},
        {QStringLiteral("@space-sm"), QString::number(design_tokens::kSpaceSm) + QStringLiteral("px")},
        {QStringLiteral("@space-md"), QString::number(design_tokens::kSpaceMd) + QStringLiteral("px")},
        {QStringLiteral("@space-lg"), QString::number(design_tokens::kSpaceLg) + QStringLiteral("px")},
        {QStringLiteral("@space-xl"), QString::number(design_tokens::kSpaceXl) + QStringLiteral("px")},
        {QStringLiteral("@radius-sm"), QString::number(design_tokens::kRadiusSm) + QStringLiteral("px")},
        {QStringLiteral("@radius-md"), QString::number(design_tokens::kRadiusMd) + QStringLiteral("px")},
        {QStringLiteral("@radius-lg"), QString::number(design_tokens::kRadiusLg) + QStringLiteral("px")},
        {QStringLiteral("@font-caption"), QString::number(design_tokens::kFontCaption) + QStringLiteral("px")},
        {QStringLiteral("@font-body"), QString::number(design_tokens::kFontBody) + QStringLiteral("px")},
        {QStringLiteral("@font-title"), QString::number(design_tokens::kFontTitle) + QStringLiteral("px")},
        {QStringLiteral("@font-heading"), QString::number(design_tokens::kFontHeading) + QStringLiteral("px")},
    };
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

QString ResolveColorSchemeId() {
    const QString from_env = qEnvironmentVariable("QWIDGET_COLOR_SCHEME").trimmed();
    if (!from_env.isEmpty()) {
        return from_env;
    }
    const QString configured = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigColorScheme),
                                                                      QString::fromLatin1(kConfigColorSchemeDefault));
    return configured.isEmpty() ? QString::fromLatin1(kConfigColorSchemeDefault) : configured;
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
        return ResolveThemePalette(QString::fromLatin1(kThemeLight), DefaultAccentHex(),
                                   QString::fromLatin1(kConfigColorSchemeDefault));
    }
    const MaterialMode material = ParseMaterialMode(qApp->property("windowMaterial").toString());
    const QString theme = qApp->property("appearanceTheme").toString();
    if (qApp->property("themeSource").toString() == QLatin1String("system")) {
        const system_theme::Info info = system_theme::CurrentInfo();
        return ResolveSystemThemePalette(system_theme::PaletteFor(info), info, material);
    }
    const QString accent = qApp->property("accentColor").toString();
    const QString scheme = qApp->property("colorScheme").toString();
    return ResolveThemePalette(theme.isEmpty() ? QString::fromLatin1(kThemeLight) : theme,
                               accent.isEmpty() ? DefaultAccentHex() : accent, scheme, material);
}

AccentPalette CurrentAccentPalette() {
    return CurrentThemePalette().accent;
}

void ApplyStyleSheet(QApplication& app, const QString& theme_setting, const QString& style_root,
                     const QString& accent_hex, const QString& scheme_id, const QString& window_material) {
    system_theme::CaptureBasePalette(app);
    const QString setting = theme_setting.trimmed().toLower();
    const bool system_mode = !IsKnownTheme(setting);
    const MaterialMode material_mode = ParseMaterialMode(window_material);
    const QString material_id =
        material_mode == MaterialMode::Mica
            ? QStringLiteral("mica")
            : (material_mode == MaterialMode::Acrylic ? QStringLiteral("acrylic") : QStringLiteral("off"));

    ThemePalette palette;
    QPalette app_palette;
    QString theme;
    QString effective_accent;
    QString effective_scheme;
    if (system_mode) {
        // 系统主题：保留系统 QPalette，不切配色方案/强调色；只做深色最小适配
        const system_theme::Info info = system_theme::CurrentInfo();
        app_palette = system_theme::PaletteFor(info);
        palette = ResolveSystemThemePalette(app_palette, info, material_mode);
        theme = info.dark ? QString::fromLatin1(kThemeDark) : QString::fromLatin1(kThemeLight);
        effective_accent = palette.accent.accent.name();
        effective_scheme = QStringLiteral("system");
    } else {
        const QString scheme_value = scheme_id.isEmpty() ? ResolveColorSchemeId() : scheme_id;
        const QString effective_accent_hex = accent_hex.isEmpty() ? ResolveAccentHex() : accent_hex;
        palette = ResolveThemePalette(setting, effective_accent_hex, scheme_value, material_mode);
        theme = palette.dark ? QString::fromLatin1(kThemeDark) : QString::fromLatin1(kThemeLight);
        app_palette = palette.explicit_roles
                          ? MakeSchemePalette(palette)
                          : (palette.dark ? MakeDarkPalette(palette.accent) : MakeLightPalette(palette.accent));
        // auto 存配置里的原值：自绘控件会再按深色主题提亮一次，存解析后的值会提亮两遍
        effective_accent = palette.explicit_roles ? palette.accent.accent.name() : effective_accent_hex;
        effective_scheme = scheme_value;
    }

    app.setProperty("themeSource", system_mode ? QStringLiteral("system") : QStringLiteral("manual"));
    app.setProperty("appearanceTheme", theme);
    app.setProperty("accentColor", effective_accent);
    app.setProperty("colorScheme", effective_scheme);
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
