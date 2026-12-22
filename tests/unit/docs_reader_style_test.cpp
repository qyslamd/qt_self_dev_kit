#include "pages/help_doc/docs_reader_style.h"

#include <gtest/gtest.h>

namespace {

theme_style::ThemePalette MakePalette(bool dark) {
    theme_style::ThemePalette palette;
    palette.dark = dark;
    palette.surface = dark ? QColor(0x1e, 0x1e, 0x1e) : QColor(0xff, 0xff, 0xff);
    palette.surface_alt = dark ? QColor(0x25, 0x25, 0x26) : QColor(0xf5, 0xf6, 0xf8);
    palette.code_bg = dark ? QColor(0x16, 0x16, 0x16) : QColor(0xfa, 0xfa, 0xfb);
    palette.ink = dark ? QColor(0xe6, 0xed, 0xf3) : QColor(0x1f, 0x29, 0x33);
    palette.ink_muted = dark ? QColor(0x9a, 0xa4, 0xae) : QColor(0x6b, 0x72, 0x80);
    palette.border = dark ? QColor(0x34, 0x36, 0x3a) : QColor(0xe5, 0xe7, 0xeb);
    palette.accent.accent = QColor(0x00, 0x78, 0xd4);
    palette.info_card_bg = dark ? QColor(0x1f, 0x2a, 0x33) : QColor(0xee, 0xf5, 0xfb);
    palette.danger = dark ? QColor(0xf8, 0x51, 0x49) : QColor(0xd1, 0x34, 0x38);
    return palette;
}

}  // namespace

TEST(DocsReaderStyle, DefaultPreferencesGenerateCompleteThemeCss) {
    const theme_style::ThemePalette palette = MakePalette(false);
    const QString css = DocsReaderStyleSheet(DocsReaderPreferences(), palette);
    EXPECT_TRUE(css.contains(QStringLiteral("font-size: 15px")));
    EXPECT_TRUE(css.contains(QStringLiteral("line-height: 1.75")));
    EXPECT_TRUE(css.contains(QStringLiteral("max-width: 860px")));
    EXPECT_TRUE(css.contains(palette.surface.name()));
    EXPECT_FALSE(css.contains(QLatin1Char('@')));
    EXPECT_EQ(DocsReaderPageBackground(palette), palette.surface);
}

TEST(DocsReaderStyle, DarkPaletteProducesDarkCss) {
    const theme_style::ThemePalette light = MakePalette(false);
    const theme_style::ThemePalette dark = MakePalette(true);
    const QString light_css = DocsReaderStyleSheet(DocsReaderPreferences(), light);
    const QString dark_css = DocsReaderStyleSheet(DocsReaderPreferences(), dark);
    EXPECT_NE(light_css, dark_css);
    EXPECT_TRUE(dark_css.contains(dark.surface.name()));
    EXPECT_TRUE(dark_css.contains(QStringLiteral("background-color: #1e1e1e")));
    EXPECT_TRUE(dark_css.contains(QStringLiteral(".kw  { color: #ff7b72; }")));
}

TEST(DocsReaderStyle, ClampsPreferencesAndSupportsFullWidth) {
    DocsReaderPreferences prefs;
    prefs.font_size = 100;
    prefs.line_height_percent = 10;
    prefs.measure_px = 0;
    const QString css = DocsReaderStyleSheet(prefs, MakePalette(false));
    EXPECT_TRUE(css.contains(QStringLiteral("font-size: 24px")));
    EXPECT_TRUE(css.contains(QStringLiteral("line-height: 1.20")));
    EXPECT_TRUE(css.contains(QStringLiteral("max-width: none")));
}
