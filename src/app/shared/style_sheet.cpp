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

QString ApplyStyleTokens(const QString& qss, const AccentPalette& palette) {
    QString result = qss;
    // 长 token 必须排在短 token 前面
    const QPair<QString, QString> replacements[] = {
        {QStringLiteral("@accent-selected"), palette.selected.name()},
        {QStringLiteral("@accent-pressed"), palette.pressed.name()},
        {QStringLiteral("@accent-hover"), palette.hover.name()},
        {QStringLiteral("@accent-soft"), palette.soft.name()},
        {QStringLiteral("@accent-text"), palette.text.name()},
        {QStringLiteral("@accent"), palette.accent.name()},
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

QString CurrentAccentHex() {
    if (qApp != nullptr) {
        const QString accent = qApp->property("accentColor").toString();
        if (QColor(accent).isValid()) {
            return accent;
        }
    }
    return DefaultAccentHex();
}

AccentPalette CurrentAccentPalette() {
    return MakeAccentPalette(CurrentAccentHex(), IsDarkTheme());
}

void ApplyStyleSheet(QApplication& app, const QString& theme_id, const QString& style_root, const QString& accent_hex) {
    const QString theme = IsKnownTheme(theme_id) ? theme_id : QString::fromLatin1(kThemeLight);
    app.setProperty("appearanceTheme", theme);

    const bool dark = theme == QLatin1String(kThemeDark);
    const QString accent_value = accent_hex.isEmpty() ? DefaultAccentHex() : accent_hex;
    app.setProperty("accentColor", accent_value);

    const AccentPalette accent = MakeAccentPalette(accent_value, dark);
    app.setPalette(dark ? MakeDarkPalette(accent) : MakeLightPalette(accent));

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

    app.setStyleSheet(ApplyStyleTokens(sheet, accent));
}
