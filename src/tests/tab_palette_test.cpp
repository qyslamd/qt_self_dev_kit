#include "shared/tab_palette.h"

#include <gtest/gtest.h>

namespace {

theme_style::ThemePalette MakeSystemDarkPalette() {
    theme_style::ThemePalette theme;
    theme.dark = true;
    theme.chrome = QColor(0x1e, 0x1e, 0x1e);
    theme.chrome_text = QColor(0xff, 0xff, 0xff);
    theme.surface = QColor(0x1e, 0x1e, 0x1e);
    theme.surface_alt = QColor(0x25, 0x25, 0x26);
    theme.base_control = QColor(0x2d, 0x2d, 0x30);
    theme.border = QColor(0x3a, 0x3a, 0x3e);
    theme.ink = QColor(0xe6, 0xed, 0xf3);
    return theme;
}

theme_style::ThemePalette MakeSystemLightPalette() {
    theme_style::ThemePalette theme;
    theme.dark = false;
    theme.chrome = QColor(0xf0, 0xf0, 0xf0);
    theme.chrome_text = QColor(0x1f, 0x29, 0x37);
    theme.surface = QColor(0xff, 0xff, 0xff);
    theme.surface_alt = QColor(0xf5, 0xf6, 0xf8);
    theme.base_control = QColor(0xf0, 0xf0, 0xf0);
    theme.border = QColor(0xd0, 0xd0, 0xd4);
    theme.ink = QColor(0x1f, 0x29, 0x33);
    return theme;
}

}  // namespace

TEST(TabPalette, SystemDarkSurfaceSeparatesFromNeutralChrome) {
    const QColor chrome(0x1e, 0x1e, 0x1e);
    const QColor surface = tab_palette::ContentSurface(chrome, chrome, true);
    EXPECT_EQ(surface, QColor(0x0f, 0x0f, 0x0f));

    theme_style::ThemePalette theme = MakeSystemDarkPalette();
    theme.surface = surface;
    EXPECT_EQ(tab_palette::SelectedFill(theme), surface);
}

TEST(TabPalette, ColoredChromeKeepsSystemBase) {
    const QColor base(0x1e, 0x1e, 0x1e);
    EXPECT_EQ(tab_palette::ContentSurface(base, QColor(0x00, 0x78, 0xd4), true), base);
}

TEST(TabPalette, LightThemeKeepsBase) {
    const QColor base(0xff, 0xff, 0xff);
    EXPECT_EQ(tab_palette::ContentSurface(base, base, false), base);
}

TEST(TabPalette, SystemDarkSelectedFillStandsOutFromChrome) {
    const theme_style::ThemePalette theme = MakeSystemDarkPalette();
    const QColor fill = tab_palette::SelectedFill(theme);
    EXPECT_NE(fill, theme.chrome);
    EXPECT_GE(tab_palette::ContrastRatio(fill, theme.chrome), 1.5);
}

TEST(TabPalette, AccentChromeKeepsContentSurface) {
    theme_style::ThemePalette theme = MakeSystemDarkPalette();
    theme.chrome = QColor(0x00, 0x78, 0xd4);
    theme.chrome_text = QColor(0xff, 0xff, 0xff);
    EXPECT_EQ(tab_palette::SelectedFill(theme), theme.surface);
}

TEST(TabPalette, LightSystemKeepsWhiteSurface) {
    const theme_style::ThemePalette theme = MakeSystemLightPalette();
    EXPECT_EQ(tab_palette::SelectedFill(theme), theme.surface);
}

TEST(TabPalette, LightCollisionDarkensSurfaceTowardInk) {
    theme_style::ThemePalette theme = MakeSystemLightPalette();
    theme.chrome = theme.surface;
    const QColor fill = tab_palette::SelectedFill(theme);
    EXPECT_NE(fill, theme.chrome);
    EXPECT_GE(tab_palette::ContrastRatio(fill, theme.chrome), 1.5);
}
