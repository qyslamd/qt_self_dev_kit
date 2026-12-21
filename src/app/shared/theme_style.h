#ifndef QWIDGET_NEW_UI_SHARED_THEME_STYLE_H_
#define QWIDGET_NEW_UI_SHARED_THEME_STYLE_H_

#include <QColor>
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>

class QApplication;

namespace theme_style {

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

// 窗口材质模式：Off 无材质，Mica/Acrylic 对应 QWK 的云母/亚克力；
// 样式层据此选择不同透明度的玻璃令牌
enum class MaterialMode {
    Off,
    Mica,
    Acrylic,
};

MaterialMode ParseMaterialMode(const QString& material);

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
    // 标题栏/侧栏/窗口 chrome 背景与文字：手动模式 = accent，系统模式跟随
    // Windows 标题栏是否使用强调色（ColorPrevalence）
    QColor chrome;
    QColor chrome_text;
    QColor surface;
    QColor surface_alt;
    QColor border;
    QColor ink;
    QColor ink_muted;
    AccentPalette accent;

    // 项目层（styles/app.qss）的其它语义角色：标题栏、卡片、徽章、代码面板等
    QColor titlebar_bg;
    QColor titlebar_border;
    QColor card;
    QColor ink_soft;
    QColor ink_faint;
    QColor info_card_bg;
    QColor info_card_border;
    QColor badge_restart_bg;
    QColor badge_restart_ink;
    QColor badge_restart_border;
    QColor code_bg;

    // 底座层（styles/base/*.qss）的角色。项目层和底座层的同一个语义并不总是同一个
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
    // 带透明度的输入框底；悬停/按下态；危险与成功等语义色
    QColor base_input_bg;
    QColor base_hover;
    QColor base_control_pressed;
    QColor danger;
    QColor danger_soft;
    QColor success;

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

    // 窗口材质开启时的玻璃令牌。Off 时保持不透明，与原来的实色等价；
    // 云母更透（壁纸稳定）、亚克力更实（背后内容会动）
    MaterialMode material = MaterialMode::Off;
    QColor glass_canvas;  // 页面容器、舞台大底
    QColor glass_card;    // 卡片、磁贴、分区容器
    QColor glass_soft;    // 强调色染底的玻璃（软色磁贴、提示卡）
    QColor glass_panel;   // 页内浮起的自绘面板（图表、环形菜单面板等）

    bool HasMaterial() const { return material != MaterialMode::Off; }
};

const QVector<AccentPreset>& AccentPresets();
QString DefaultAccentHex();
const QVector<ColorScheme>& ColorSchemes();
const ColorScheme* FindColorScheme(const QString& id);

// 按主题、强调色、方案 id 解析出一整套颜色；"auto" 等价于旧行为
ThemePalette ResolveThemePalette(const QString& theme_id, const QString& accent_hex, const QString& scheme_id,
                                 MaterialMode material = MaterialMode::Off);
// 从应用当前配置解析（自绘控件用，和 QSS 的 token 保持一致）
ThemePalette CurrentThemePalette();
QString ResolveColorSchemeId();

// 按主题把基础强调色展开成 hover/pressed/soft/selected/text。
// Qt5 没有 OKLCH，这里用 HSL 固定色相、调亮度，再按对比度选文字色
AccentPalette MakeAccentPalette(const QString& accent_hex, bool dark_theme);

// 把 QSS 里的 @accent-*、@canvas、@surface、@ink 等 token 替换成具体颜色
// （长 token 必须先替换）
QString ApplyStyleTokens(const QString& qss, const ThemePalette& palette);

// 原始主题设置："system" / "light" / "dark"。
// 解析顺序：环境变量 QWIDGET_THEME > 配置值；system、空值与未知值统一归一成 "system"
QString ResolveThemeSetting();

// 主题 id：只有 "light" / "dark"。
// 按 ResolveThemeSetting() 与系统深浅色解析；system 时走系统主题
QString ResolveThemeId();

// 主题 id 是否可能由系统决定（system 与任何未知值都算）
bool IsSystemThemeSetting(const QString& setting);

// 系统当前是否为深色（QWK StyleAgent 查一次注册表；高对比度/未知按浅色）
bool IsSystemThemeDark();

// 强调色 hex：环境变量 QWIDGET_ACCENT > 默认值（蓝 #0078D4）
QString ResolveAccentHex();

// 界面字体族列表：按 appearance/ui_font 只注册选中的随包字体；
// 选系统默认或字体文件缺失时返回系统默认字体族。组合字体会返回多族回退链
QStringList UiFontFamilies();

// 当前应用主题是否为深色（读 app 上的 appearanceTheme 属性）
bool IsDarkTheme();

// 当前强调色 hex（读 app 上的 accentColor 属性）与展开后的调色板；
// 自绘控件（如图表）用它取颜色，保证和 QSS 里的 @accent-* 一致
QString CurrentAccentHex();
AccentPalette CurrentAccentPalette();

// 装载 <style_root>/base/*.qss 与 <style_root>/app.qss，替换 token，
// 并把应用 palette 与 ThemePalette 切到解析出的配色；style_root 缺省为 exe 旁的 qss/。
// theme_setting 传 "system" 时沿用系统 QPalette（仅做深色最小适配），忽略
// accent_hex / scheme_id；传 light / dark 时按主题 + 强调色 / 配色方案构造调色板。
// 样式放盘上而不是 qrc：改样式不用重编。
void ApplyStyleSheet(QApplication& app, const QString& theme_setting, const QString& style_root = QString(),
                     const QString& accent_hex = QString(), const QString& scheme_id = QString(),
                     const QString& window_material = QString());

// 额外样式表提供者：在项目层之后追加（原始 QSS，同样参与令牌替换）。
// 用于项目级库自带样式（如 tour），主题重套时也会一并刷新。
using StyleSheetProvider = std::function<QString()>;
void RegisterStyleSheetProvider(StyleSheetProvider provider);

}  // namespace theme_style

#endif  // QWIDGET_NEW_UI_SHARED_THEME_STYLE_H_
