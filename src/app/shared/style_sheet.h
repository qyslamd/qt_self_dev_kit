#ifndef QWIDGET_NEW_UI_STYLE_STYLE_SHEET_H_
#define QWIDGET_NEW_UI_STYLE_STYLE_SHEET_H_

#include <QColor>
#include <QString>
#include <QVector>

class QApplication;

// 强调色的预设项：名称只用于界面展示，hex 是实际写入配置的值
struct AccentPreset {
    QString name;
    QString hex;
};

// 加载期解析出来的一组强调色状态，QSS 里用 token 引用
struct AccentPalette {
    QColor accent;
    QColor hover;
    QColor pressed;
    QColor soft;
    QColor selected;
    QColor text;
};

// 一套内置配色方案：显式给几个锚点，其余留空按规则推导。
// 用户只能在设置页选方案，不能自己配颜色
struct ColorScheme {
    QString id;
    QString name;
    bool explicit_roles = false;  // false = 旧的「主题 + 强调色」推导模式
    bool dark_base = false;       // 该方案用深色底座（控件默认外观）
    QColor canvas;                // 窗口底色
    QColor surface;               // 内容卡片
    QColor surface_alt;           // 次要表面；空则按 surface 提亮/压暗
    QColor border;                // 空则按 ink 与 surface 混合
    QColor ink;                   // 主文字；空则取 surface 的对比色
    QColor ink_muted;             // 次要文字；空则按 ink 与 surface 混合
    QColor accent;                // 高亮
    QColor accent_hover;          // 空则按 accent 提亮
    QColor accent_pressed;        // 空则按 accent 压暗
    QColor accent_text;           // 空则取 accent 的对比色
};

// 解析结果：QSS 的 @canvas/@surface/@ink 等 token 与 QPalette 都从这里取值
struct ThemePalette {
    bool dark = false;
    bool explicit_roles = false;
    QColor canvas;
    QColor surface;
    QColor surface_alt;
    QColor border;
    QColor ink;
    QColor ink_muted;
    AccentPalette accent;

    // 底座层（styles/<theme>/）的角色。项目层和底座层的同一个语义并不总是同一个
    // 颜色（比如底座主文字 #333333、项目层 #1f2933），所以分开命名，避免同名不同值
    QColor base_surface;
    QColor base_surface_alt;
    QColor base_control;
    QColor base_card;
    QColor base_surface_disabled;
    QColor base_border;
    QColor base_border_soft;
    QColor base_ink;
    QColor base_ink_muted;
    QColor base_ink_weak;
    QColor base_ink_disabled;

    // 横幅：三种 kind 的底色与文字，以及重启提示两个按钮的配色
    QColor banner_info_bg;
    QColor banner_info_ink;
    QColor banner_warning_bg;
    QColor banner_warning_ink;
    QColor banner_action_bg;
    QColor banner_action_ink;
    QColor banner_action_primary_bg;
    QColor banner_action_primary_ink;
    QColor banner_action_primary_hover;
    QColor banner_action_secondary_ink;
    QColor banner_action_secondary_border;
    QColor banner_action_secondary_hover_bg;
};

const QVector<AccentPreset>& AccentPresets();
QString DefaultAccentHex();
const QVector<ColorScheme>& ColorSchemes();
const ColorScheme* FindColorScheme(const QString& id);

// 按主题、强调色、方案 id 解析出一整套颜色；"auto" 等价于旧行为
ThemePalette ResolveThemePalette(const QString& theme_id, const QString& accent_hex, const QString& scheme_id);
// 从应用当前配置解析（自绘控件用，和 QSS 的 token 保持一致）
ThemePalette CurrentThemePalette();
QString ResolveColorSchemeId();

// 按主题把基础强调色展开成 hover/pressed/soft/selected/text。
// Qt5 没有 OKLCH，这里用 HSL 固定色相、调亮度，再按对比度选文字色
AccentPalette MakeAccentPalette(const QString& accent_hex, bool dark_theme);

// 把 QSS 里的 @accent-*、@canvas、@surface、@ink 等 token 替换成具体颜色
// （长 token 必须先替换）
QString ApplyStyleTokens(const QString& qss, const ThemePalette& palette);

// 主题 id：只有 "light" / "dark"。
// 解析顺序：环境变量 QWIDGET_THEME > 系统主题（QWK StyleAgent）> light。
QString ResolveThemeId();

// 强调色 hex：环境变量 QWIDGET_ACCENT > 默认值（蓝 #0078D4）
QString ResolveAccentHex();

// 当前应用主题是否为深色（读 app 上的 appearanceTheme 属性）
bool IsDarkTheme();

// 当前强调色 hex（读 app 上的 accentColor 属性）与展开后的调色板；
// 自绘控件（如图表）用它取颜色，保证和 QSS 里的 @accent-* 一致
QString CurrentAccentHex();
AccentPalette CurrentAccentPalette();

// 按主题装载 <style_root>/app/<theme>.qss，替换 token，
// 并把应用 palette 切到解析出的配色；style_root 缺省为 exe 旁的 qss/。
// scheme_id 非 auto 时，底座层与项目层都按方案的 dark_base 选。
// 样式放盘上而不是 qrc：改样式不用重编。
void ApplyStyleSheet(QApplication& app, const QString& theme_id, const QString& style_root = QString(),
                     const QString& accent_hex = QString(), const QString& scheme_id = QString());

#endif  // QWIDGET_NEW_UI_STYLE_STYLE_SHEET_H_
