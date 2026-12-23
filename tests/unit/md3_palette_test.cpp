#include "shared/md3_palette.h"

#include <gtest/gtest.h>

TEST(Md3Palette, FidelitySchemeGeneratesM3RolesFromAccent) {
    const theme_style::Md3Palette light = theme_style::ResolveMd3Palette(QStringLiteral("#0078D4"), false);
    EXPECT_FALSE(light.dark);
    EXPECT_EQ(light.primary, QColor(0x00, 0x5F, 0xAA));
    EXPECT_EQ(light.primary_container, QColor(0x00, 0x78, 0xD4));
    EXPECT_EQ(light.on_primary, QColor(0xFF, 0xFF, 0xFF));
    EXPECT_EQ(light.surface, QColor(0xF8, 0xF9, 0xFF));
    EXPECT_EQ(light.on_surface, QColor(0x18, 0x1C, 0x22));
    EXPECT_EQ(light.error, QColor(0xBA, 0x1A, 0x1A));
}

TEST(Md3Palette, DarkAndLightSurfacesDiffer) {
    const theme_style::Md3Palette light = theme_style::ResolveMd3Palette(QStringLiteral("#0078D4"), false);
    const theme_style::Md3Palette dark = theme_style::ResolveMd3Palette(QStringLiteral("#0078D4"), true);
    EXPECT_TRUE(dark.dark);
    EXPECT_NE(dark.surface, light.surface);
    EXPECT_NE(dark.on_surface, light.on_surface);
    EXPECT_NE(dark.primary, light.primary);
    EXPECT_LT(dark.surface.lightnessF(), light.surface.lightnessF());
}

TEST(Md3Palette, DerivedStateAndExtendedRolesStayValid) {
    for (bool dark : {false, true}) {
        const theme_style::Md3Palette palette = theme_style::ResolveMd3Palette(QStringLiteral("#0078D4"), dark);
        const QColor roles[] = {
            palette.primary_hover,
            palette.primary_pressed,
            palette.error_hover,
            palette.error_pressed,
            palette.surface_hover,
            palette.surface_pressed,
            palette.surface_container_hover,
            palette.surface_container_high_pressed,
            palette.disabled_container,
            palette.disabled_content,
            palette.success,
            palette.on_success,
            palette.success_container,
            palette.on_success_container,
            palette.warning,
            palette.on_warning,
            palette.warning_container,
            palette.on_warning_container,
            palette.media_background,
            palette.media_bar,
            palette.media_on_surface,
        };
        for (const QColor& color : roles) {
            EXPECT_TRUE(color.isValid());
        }
        EXPECT_NE(palette.primary_hover, palette.primary);
        EXPECT_NE(palette.primary_pressed, palette.primary);
        EXPECT_NE(palette.disabled_content, palette.on_surface);
    }
}

TEST(Md3Palette, MediaViewerUsesDarkSchemeEvenInLightTheme) {
    const theme_style::Md3Palette light = theme_style::ResolveMd3Palette(QStringLiteral("#0078D4"), false);
    const theme_style::Md3Palette dark = theme_style::ResolveMd3Palette(QStringLiteral("#0078D4"), true);
    EXPECT_EQ(light.media_background, dark.media_background);
    EXPECT_EQ(light.media_on_surface, dark.media_on_surface);
    EXPECT_LT(light.media_background.lightnessF(), light.media_on_surface.lightnessF());
}

TEST(Md3Palette, InvalidAccentFallsBackToDefaultSource) {
    const theme_style::Md3Palette fallback = theme_style::ResolveMd3Palette(QString(), false);
    const theme_style::Md3Palette explicit_default = theme_style::ResolveMd3Palette(QStringLiteral("#0078D4"), false);
    EXPECT_EQ(fallback.primary, explicit_default.primary);
    EXPECT_EQ(fallback.surface, explicit_default.surface);
}
