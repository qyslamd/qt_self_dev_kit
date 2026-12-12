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

const QVector<AccentPreset>& AccentPresets();
QString DefaultAccentHex();

// 按主题把基础强调色展开成 hover/pressed/soft/selected/text。
// Qt5 没有 OKLCH，这里用 HSL 固定色相、调亮度，再按对比度选文字色
AccentPalette MakeAccentPalette(const QString& accent_hex, bool dark_theme);

// 把 QSS 里的 @accent-* token 替换成具体颜色（长 token 必须先替换）
QString ApplyStyleTokens(const QString& qss, const AccentPalette& palette);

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

// 按主题装载 <style_root>/app/<theme>.qss，替换 @accent-* 占位符，
// 并把应用 palette 切到对应主题；style_root 缺省为 exe 旁的 qss/。
// 样式放盘上而不是 qrc：改样式不用重编。
void ApplyStyleSheet(QApplication& app, const QString& theme_id, const QString& style_root = QString(),
                     const QString& accent_hex = QString());

#endif  // QWIDGET_NEW_UI_STYLE_STYLE_SHEET_H_
