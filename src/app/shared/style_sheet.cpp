#include "style_sheet.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "shared/design_tokens.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QPalette>
#include <QWKCore/styleagent.h>
#include <cmath>

namespace {

constexpr const char* kThemeLight = "light";
constexpr const char* kThemeDark = "dark";

// 底座层顺序固定：从宽到窄，后写优先（与 eph205 一致）
// 不含 tab.qss：标签条是自绘 QProxyStyle，底座那套会盖掉它
const char* const kBaseSheets[] = {
    "widget.qss",    "button.qss", "input.qss",    "itemview.qss", "scrollbar.qss",
    "container.qss", "menu.qss",   "progress.qss", "label.qss",
};

QString ReadSheet(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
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

}  // namespace

const QVector<AccentPreset>& AccentPresets() {
    static const QVector<AccentPreset> presets = {
        {QStringLiteral("青"), QStringLiteral("#0F766E")},     {QStringLiteral("蓝"), QStringLiteral("#0078D4")},
        {QStringLiteral("绿"), QStringLiteral("#15803D")},     {QStringLiteral("柠檬绿"), QStringLiteral("#4D7C0F")},
        {QStringLiteral("琥珀黄"), QStringLiteral("#A16207")}, {QStringLiteral("橙"), QStringLiteral("#C2410C")},
        {QStringLiteral("红"), QStringLiteral("#B91C1C")},     {QStringLiteral("紫"), QStringLiteral("#6D28D9")},
        {QStringLiteral("粉"), QStringLiteral("#BE185D")},     {QStringLiteral("石板灰"), QStringLiteral("#475569")},
    };
    return presets;
}

QString DefaultAccentHex() {
    return AccentPresets().first().hex;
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

ThemePalette ResolveThemePalette(const QString& theme_id, const QString& accent_hex, const QString& scheme_id) {
    ThemePalette result;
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
        result.accent.selected = Blend(accent, result.surface, 0.35);
        result.accent.soft = Blend(accent, result.surface, 0.14);
        result.accent.text = scheme->accent_text.isValid() ? scheme->accent_text : TextOn(accent);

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
        return result;
    }

    // auto：等价于旧行为，主题 + 强调色推导
    const bool dark = theme_id == QLatin1String(kThemeDark);
    result.dark = dark;
    result.accent = MakeAccentPalette(accent_hex.isEmpty() ? DefaultAccentHex() : accent_hex, dark);
    result.canvas = result.accent.accent;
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
    }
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
        // 画布与表面：颜色方案接管这几个角色后，QSS 不再写死 hex
        {QStringLiteral("@canvas"), palette.canvas.name()},
        {QStringLiteral("@surface-alt"), palette.surface_alt.name()},
        {QStringLiteral("@surface"), palette.surface.name()},
        {QStringLiteral("@border"), palette.border.name()},
        {QStringLiteral("@ink-muted"), palette.ink_muted.name()},
        {QStringLiteral("@ink"), palette.ink.name()},
        // 底座层角色：长 token 在前
        {QStringLiteral("@base-surface-alt"), palette.base_surface_alt.name()},
        {QStringLiteral("@base-surface-disabled"), palette.base_surface_disabled.name()},
        {QStringLiteral("@base-surface"), palette.base_surface.name()},
        {QStringLiteral("@base-control"), palette.base_control.name()},
        {QStringLiteral("@base-card"), palette.base_card.name()},
        {QStringLiteral("@base-border-soft"), palette.base_border_soft.name()},
        {QStringLiteral("@base-border"), palette.base_border.name()},
        {QStringLiteral("@base-ink-muted"), palette.base_ink_muted.name()},
        {QStringLiteral("@base-ink-weak"), palette.base_ink_weak.name()},
        {QStringLiteral("@base-ink-disabled"), palette.base_ink_disabled.name()},
        {QStringLiteral("@base-ink"), palette.base_ink.name()},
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

QString ResolveThemeId() {
    QString theme = qEnvironmentVariable("QWIDGET_THEME").trimmed().toLower();
    if (IsKnownTheme(theme)) {
        return theme;
    }
    const QString configured = ConfigManager::instance()
                                   .get<QString>(QString::fromLatin1(kConfigAppearanceTheme),
                                                 QString::fromLatin1(kConfigAppearanceThemeDefault))
                                   .trimmed()
                                   .toLower();
    if (IsKnownTheme(configured)) {
        return configured;
    }
    // 系统主题在构造时同步查询一次；高对比度 / 未知一律按浅色处理
    QWK::StyleAgent style_agent;
    return style_agent.systemTheme() == QWK::StyleAgent::Dark ? QString::fromLatin1(kThemeDark)
                                                              : QString::fromLatin1(kThemeLight);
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
    const QString theme = qApp->property("appearanceTheme").toString();
    const QString accent = qApp->property("accentColor").toString();
    const QString scheme = qApp->property("colorScheme").toString();
    return ResolveThemePalette(theme.isEmpty() ? QString::fromLatin1(kThemeLight) : theme,
                               accent.isEmpty() ? DefaultAccentHex() : accent, scheme);
}

AccentPalette CurrentAccentPalette() {
    return CurrentThemePalette().accent;
}

void ApplyStyleSheet(QApplication& app, const QString& theme_id, const QString& style_root, const QString& accent_hex,
                     const QString& scheme_id) {
    const QString scheme_value = scheme_id.isEmpty() ? ResolveColorSchemeId() : scheme_id;
    const QString requested_theme = IsKnownTheme(theme_id) ? theme_id : QString::fromLatin1(kThemeLight);
    const ThemePalette palette = ResolveThemePalette(requested_theme, accent_hex, scheme_value);

    // 显式方案自带底座主题；auto 跟随配置/系统主题
    const QString theme = palette.dark ? QString::fromLatin1(kThemeDark) : QString::fromLatin1(kThemeLight);
    app.setProperty("appearanceTheme", theme);
    // auto 存配置里的原值：自绘控件会再按深色主题提亮一次，存解析后的值会提亮两遍
    app.setProperty("accentColor", palette.explicit_roles ? palette.accent.accent.name()
                                                          : (accent_hex.isEmpty() ? DefaultAccentHex() : accent_hex));
    app.setProperty("colorScheme", scheme_value);
    app.setPalette(palette.explicit_roles
                       ? MakeSchemePalette(palette)
                       : (palette.dark ? MakeDarkPalette(palette.accent) : MakeLightPalette(palette.accent)));

    // 全局字体走应用默认字体，不在 QSS 里用 `*` 铺 font-family
    QFont app_font = app.font();
    app_font.setFamily(QStringLiteral("Microsoft YaHei"));
    app.setFont(app_font);

    const QString root = style_root.isEmpty()
                             ? QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("qss"))
                             : style_root;
    // 底座层：qss/<theme>/*.qss，顺序表见上；项目层：qss/app/<theme>.qss，
    // 放最后，objectName 规则覆盖底座
    QString sheet;
    const QDir base_dir(QDir(root).filePath(theme));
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

    const QString app_path = QDir(root).filePath(QStringLiteral("app/%1.qss").arg(theme));
    const QString app_sheet = ReadSheet(app_path);
    if (app_sheet.isEmpty()) {
        qWarning("项目层样式表读取失败，将无自定义样式：%s", qPrintable(app_path));
    } else {
        if (!sheet.isEmpty()) {
            sheet += QLatin1Char('\n');
        }
        sheet += app_sheet;
    }

    app.setStyleSheet(ApplyStyleTokens(sheet, palette));
}
