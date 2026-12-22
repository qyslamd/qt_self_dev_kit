#ifndef QWIDGET_NEW_UI_SHARED_THEME_PAINT_H_
#define QWIDGET_NEW_UI_SHARED_THEME_PAINT_H_

#include "shared/theme_style.h"

#include <QColor>
#include <QEvent>

// 自绘控件共用的小工具：主题色回退与调色板事件判断。
namespace theme_paint {

inline QColor Resolve(const QColor& override_color, const QColor& fallback) {
    return override_color.isValid() ? override_color : fallback;
}

inline bool IsPaletteEvent(const QEvent* event) {
    const QEvent::Type type = event->type();
    return type == QEvent::PaletteChange || type == QEvent::ApplicationPaletteChange || type == QEvent::StyleChange;
}

inline QColor TrackColor(const theme_style::ThemePalette& palette) {
    return palette.dark ? QColor(255, 255, 255, 40) : QColor(0, 0, 0, 30);
}

}  // namespace theme_paint

#endif  // QWIDGET_NEW_UI_SHARED_THEME_PAINT_H_
