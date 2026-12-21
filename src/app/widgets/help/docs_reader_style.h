#ifndef QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_DOCS_READER_STYLE_H_
#define QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_DOCS_READER_STYLE_H_

#include "core/config/config_defs.h"
#include "shared/theme_style.h"

#include <QColor>
#include <QString>

// 阅读外观偏好。取值与 ConfigManager 的 docs/reader/* 一一对应。
struct DocsReaderPreferences {
    int font_size = kConfigDocsDefaultFontSize;
    int line_height_percent = kConfigDocsDefaultLineHeight;
    int measure_px = kConfigDocsDefaultMeasure;  // 0 = 全宽

    bool IsDefault() const {
        return font_size == kConfigDocsDefaultFontSize && line_height_percent == kConfigDocsDefaultLineHeight &&
               measure_px == kConfigDocsDefaultMeasure;
    }
};

// 生成本仓主题下的完整 Markdown 阅读样式。
QString DocsReaderStyleSheet(const DocsReaderPreferences& preferences, const theme_style::ThemePalette& palette);

// 阅读区页面底色，与样式表里的 html/body 背景保持一致。
QColor DocsReaderPageBackground(const theme_style::ThemePalette& palette);

#endif  // QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_DOCS_READER_STYLE_H_
