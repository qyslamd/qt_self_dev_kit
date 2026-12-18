#include "shared/theme_resolve.h"

#include <gtest/gtest.h>

// 主题解析是纯函数：配置值 + 系统深浅色 → 实际主题（light / dark）。
// 这里钉两条规则：手动值原样返回；system 与任何未知值都按系统走
TEST(ThemeResolve, ManualValuesWinOverSystem) {
    EXPECT_EQ(QStringLiteral("light"), ResolveThemeIdFrom(QStringLiteral("light"), true));
    EXPECT_EQ(QStringLiteral("dark"), ResolveThemeIdFrom(QStringLiteral("dark"), false));
}

TEST(ThemeResolve, SystemFollowsSystemState) {
    EXPECT_EQ(QStringLiteral("dark"), ResolveThemeIdFrom(QStringLiteral("system"), true));
    EXPECT_EQ(QStringLiteral("light"), ResolveThemeIdFrom(QStringLiteral("system"), false));
}

TEST(ThemeResolve, EmptyAndUnknownFallBackToSystem) {
    // 宁可跟随系统，也不要悄悄回落到某个固定主题
    EXPECT_EQ(QStringLiteral("dark"), ResolveThemeIdFrom(QString(), true));
    EXPECT_EQ(QStringLiteral("light"), ResolveThemeIdFrom(QString(), false));
    EXPECT_EQ(QStringLiteral("dark"), ResolveThemeIdFrom(QStringLiteral("purple"), true));
    EXPECT_EQ(QStringLiteral("light"), ResolveThemeIdFrom(QStringLiteral("#B91C1C"), false));
}

TEST(ThemeResolve, SpaceAndCaseAreIgnored) {
    EXPECT_EQ(QStringLiteral("dark"), ResolveThemeIdFrom(QStringLiteral("  Dark "), false));
    EXPECT_EQ(QStringLiteral("light"), ResolveThemeIdFrom(QStringLiteral("LIGHT"), true));
    EXPECT_EQ(QStringLiteral("dark"), ResolveThemeIdFrom(QStringLiteral(" System\n"), true));
}
