#ifndef QWIDGET_NEW_UI_SHARED_THEME_RESOLVE_H_
#define QWIDGET_NEW_UI_SHARED_THEME_RESOLVE_H_

#include "core/config/config_defs.h"

#include <QString>

// 主题配置值到实际主题（只可能是 light / dark）的映射。
//
// 单独放一个头文件，是因为这一步是纯函数：单测不用起 QApplication，
// 也不用碰 QWK 与样式表。
//
// - light / dark：用户手动指定，直接返回
// - system：跟随系统深浅色
// - 空值与任何未知值：同样按系统走。宁可跟随系统，也不要悄悄回落到某个固定主题
inline QString ResolveThemeIdFrom(const QString& setting, bool system_is_dark) {
    const QString value = setting.trimmed().toLower();
    if (value == QLatin1String(kAppearanceThemeLight) || value == QLatin1String(kAppearanceThemeDark)) {
        return value;
    }
    return system_is_dark ? QString::fromLatin1(kAppearanceThemeDark) : QString::fromLatin1(kAppearanceThemeLight);
}

#endif  // QWIDGET_NEW_UI_SHARED_THEME_RESOLVE_H_
