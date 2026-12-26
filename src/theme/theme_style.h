#ifndef QWIDGET_NEW_UI_SHARED_THEME_STYLE_H_
#define QWIDGET_NEW_UI_SHARED_THEME_STYLE_H_

#include "qt_self_dev_kit_export.h"
#include "theme/md3_palette.h"

#include <QColor>
#include <QString>
#include <QStringList>
#include <QVector>

class QApplication;

// 设计令牌：间距、圆角、字号、动效时长、交互状态与控件尺度的唯一出处。
//
// 颜色语义已经迁到 MD3：md3_palette.* 生成 Md3Palette，
// 主题、QSS 与自绘控件都从 Md3Palette 取色；这里只保留与颜色无关的尺度。
// QSS 里用 @space-* / @radius-* / @font-* 引用
// （见 theme_style::ApplyStyleTokens），自绘控件直接读常量。
//
// 取值不是随便定的：间距一律 4 的倍数，字号只有四档，动效只有五档，
// 这样界面才"看起来是一套"。
namespace design_tokens {

// ---------- 间距 ----------
constexpr int kSpaceXs = 4;
constexpr int kSpaceSm = 8;
constexpr int kSpaceMd = 12;
constexpr int kSpaceLg = 18;
constexpr int kSpaceXl = 24;

// ---------- 圆角 ----------
constexpr int kRadiusXs = 4;  // 面板内小按钮、徽章这类紧凑控件
constexpr int kRadiusSm = 6;
constexpr int kRadiusMd = 8;  // Windows 11 的窗口圆角半径在 100% 显示缩放下为 8 像素 (px)
constexpr int kRadiusLg = 12;

// ---------- 字号（像素）----------
constexpr int kFontLabelSmall = 11;  // MD3 label-small，徽章等紧凑标签
constexpr int kFontCaption = 12;
constexpr int kFontBody = 13;
constexpr int kFontBodyLarge = 14;  // MD3 body-large，按钮、输入框、菜单项
constexpr int kFontTitle = 16;
constexpr int kFontHeading = 20;

// ---------- 图标尺寸 ----------
constexpr int kIconSizeSm = 16;  // 下拉前置图标、菜单选中勾
constexpr int kIconSizeMd = 18;  // 按钮图标、菜单项图标、分段按钮图标
constexpr int kIconSizeLg = 20;  // 独立图标按钮

// ---------- 动效时长（毫秒）----------
constexpr int kDurationFast = 120;          // 悬停、按下这类即时反馈
constexpr int kDurationNormal = 160;        // 开关旋钮
constexpr int kDurationSlow = 220;          // 文字滑动、覆盖层
constexpr int kDurationGuide = 260;         // 引导遮罩的锚点移动
constexpr int kDurationClickFeedback = 90;  // 外部点击反馈实心圆保持时长
constexpr int kDurationFadeIn = 140;        // 浮层淡入
constexpr int kDurationFadeOut = 200;       // 浮层淡出

// ---------- 交互状态层不透明度（MD3：hover 8%、focus 10%、pressed 10%）----------
constexpr qreal kStateLayerHover = 0.08;
constexpr qreal kStateLayerFocus = 0.10;
constexpr qreal kStateLayerPressed = 0.10;

// ---------- 禁用态不透明度（MD3：容器 12%、内容 38%）----------
constexpr qreal kDisabledContainerOpacity = 0.12;
constexpr qreal kDisabledContentOpacity = 0.38;

// ---------- 控件尺度 ----------
// MD3 桌面紧凑控件统一高度：按钮、图标按钮、复选框、单选框、文本域、下拉框、滑块、开关；
// 分段按钮的 44px（紧凑 32px）高度由 Md3SegmentedButton::Metrics 自行管理，不套用此值
constexpr int kControlHeight = 40;

// ---------- 组件族令牌 ----------
// 文本域族（Md3LineEdit / Md3ComboBox）共用左右内边距
namespace field {
constexpr int kPaddingLeft = 16;
constexpr int kPaddingRight = 12;
}  // namespace field

// 下拉菜单项度量；桌面高密度界面按产品要求压到 32px（MD3 默认 48px 偏高）
namespace menu {
constexpr int kItemHeight = 32;
constexpr int kItemPaddingH = 16;
constexpr int kItemInset = kSpaceXs;
}  // namespace menu

// ---------- 其它 ----------
constexpr int kMinTabWidth = 160;                 // 竖向标签的最小尺寸
constexpr int kSideExpandedWidth = kMinTabWidth;  // 垂直tab的宽度

}  // namespace design_tokens

namespace theme_style {

// 主题色的预设项：名称只用于界面展示，hex 是实际写入配置的值；也允许用户自定义 hex
struct AccentPreset {
    QString name;
    QString hex;
};

// 兼容旧自绘控件的一组主题色状态，由 Md3Palette 派生。
// 新代码应直接使用 ThemePalette::md3。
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

// 解析结果：QSS 的 token 与 QPalette 都从这里取值。
// md3 是唯一事实来源；下面的旧字段是为现有自绘控件保留的兼容别名，
// 全部由 md3 派生，不再独立维护一套颜色。
struct ThemePalette {
    bool dark = false;
    Md3Palette md3;
    QColor canvas;
    // 标题栏/侧栏/窗口 chrome：MD3 surface container 与 on surface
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

    // 旧底座层 token 的兼容别名，同样从 md3 角色派生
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
    // 输入框底；悬停/按下态；危险与成功等语义色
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
    QColor glass_soft;    // 主题色染底的玻璃（软色磁贴、提示卡）
    QColor glass_panel;   // 页内浮起的自绘面板（图表、环形菜单面板等）

    bool HasMaterial() const { return material != MaterialMode::Off; }
};

QT_SELF_DEV_KIT_API const QVector<AccentPreset>& AccentPresets();
QT_SELF_DEV_KIT_API QString DefaultAccentHex();

// 按主题与主题色解析出一整套颜色
QT_SELF_DEV_KIT_API ThemePalette ResolveThemePalette(const QString& theme_id, const QString& accent_hex,
                                                     MaterialMode material = MaterialMode::Off);
// 从应用当前配置解析（自绘控件用，和 QSS 的 token 保持一致）
QT_SELF_DEV_KIT_API ThemePalette CurrentThemePalette();

// 按主题把基础主题色展开成 MD3 派生的兼容状态色。
// 内部走 material-color-utilities 的 HCT/Fidelity scheme，不再使用 HSL。
QT_SELF_DEV_KIT_API AccentPalette MakeAccentPalette(const QString& accent_hex, bool dark_theme);

// 把 QSS 里的 @md-* 角色 token 与旧 @accent-*/@surface/@ink 兼容 token
// 替换成具体颜色（按 token 长度倒序替换）
QT_SELF_DEV_KIT_API QString ApplyStyleTokens(const QString& qss, const ThemePalette& palette);

// 原始主题设置："system" / "light" / "dark"。
// 解析顺序：环境变量 QWIDGET_THEME > 配置值；system、空值与未知值统一归一成 "system"
QT_SELF_DEV_KIT_API QString ResolveThemeSetting();

// 主题 id：只有 "light" / "dark"。
// 按 ResolveThemeSetting() 与系统深浅色解析；system 时走系统主题
QT_SELF_DEV_KIT_API QString ResolveThemeId();

// 主题 id 是否可能由系统决定（system 与任何未知值都算）
QT_SELF_DEV_KIT_API bool IsSystemThemeSetting(const QString& setting);

// 系统当前是否为深色（QWK StyleAgent 查一次注册表；高对比度/未知按浅色）
QT_SELF_DEV_KIT_API bool IsSystemThemeDark();

// 主题色 hex：环境变量 QWIDGET_ACCENT > 默认值（蓝 #0078D4）
QT_SELF_DEV_KIT_API QString ResolveAccentHex();

// 界面字体族列表：按 appearance/ui_font 只注册选中的随包字体；
// 选系统默认或字体文件缺失时返回系统默认字体族。组合字体会返回多族回退链
QT_SELF_DEV_KIT_API QStringList UiFontFamilies();

// 当前应用主题是否为深色（读 app 上的 appearanceTheme 属性）
QT_SELF_DEV_KIT_API bool IsDarkTheme();

// 当前主题色 hex（读 app 上的 accentColor 属性）与展开后的调色板；
// 自绘控件（如图表）用它取颜色，保证和 QSS 里的 @accent-* 一致
QT_SELF_DEV_KIT_API QString CurrentAccentHex();
QT_SELF_DEV_KIT_API AccentPalette CurrentAccentPalette();

// 初始化库内置 qrc 资源（静态库场景需要显式引用，共享库加载时也会自动注册）
QT_SELF_DEV_KIT_API void EnsureStyleResources();

// 装载 <style_root>/base/*.qss 与 <style_root>/app.qss，替换 token，
// 并把应用 palette 与 ThemePalette 切到解析出的配色；style_root 缺省为 exe 旁的 qss/。
// theme_setting 传 "system" 时沿用系统 QPalette（仅做深色最小适配），忽略
// accent_hex；传 light / dark 时按主题 + 主题色构造调色板。
// 样式放盘上而不是 qrc：改样式不用重编。
QT_SELF_DEV_KIT_API void ApplyStyleSheet(QApplication& app, const QString& theme_setting,
                                         const QString& style_root = QString(), const QString& accent_hex = QString(),
                                         const QString& window_material = QString());


}  // namespace theme_style

#endif  // QWIDGET_NEW_UI_SHARED_THEME_STYLE_H_
