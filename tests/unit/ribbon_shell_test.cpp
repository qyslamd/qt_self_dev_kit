#include "SARibbonBar.h"
#include "SARibbonSystemButtonBar.h"
#include "config/config_defs.h"
#include "config/config_manager.h"
#include "shell/ribbon_mainwindow_base.h"
#include "theme/theme_manager.h"

#include <QApplication>
#include <QCoreApplication>
#include <QStandardPaths>
#include <gtest/gtest.h>

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("qt_self_dev_kit_test"));
    QCoreApplication::setApplicationName(QStringLiteral("ribbon_shell_test"));
    QApplication app(argc, argv);
    ThemeManager::Instance().Install();
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

TEST(RibbonShell, BuildsRibbonBarWithFullyExpandedTheme) {
    RibbonMainWindowBase window;
    ASSERT_NE(window.ribbonBar(), nullptr);
    const QString style = window.styleSheet();
    EXPECT_FALSE(style.isEmpty());
    EXPECT_FALSE(style.contains(QLatin1Char('@')));
    const auto* system_bar = window.windowButtonBar();
    ASSERT_NE(system_bar, nullptr);
    EXPECT_EQ(system_bar->styleSheet(), style);
}

TEST(RibbonShell, ThemeSwitchRefreshesRibbonStyle) {
    RibbonMainWindowBase window;
    ASSERT_NE(window.ribbonBar(), nullptr);

    ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceTheme),
                                           QString::fromLatin1(kAppearanceThemeLight));
    QCoreApplication::processEvents();
    const QString light = window.styleSheet();

    ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceTheme),
                                           QString::fromLatin1(kAppearanceThemeDark));
    QCoreApplication::processEvents();
    const QString dark = window.styleSheet();

    EXPECT_FALSE(light.isEmpty());
    EXPECT_FALSE(dark.isEmpty());
    EXPECT_NE(light, dark);
    EXPECT_FALSE(dark.contains(QLatin1Char('@')));
}

TEST(RibbonShell, ThemeSwitchRefreshesMultipleWindows) {
    RibbonMainWindowBase first;
    RibbonMainWindowBase second;
    ASSERT_NE(first.ribbonBar(), nullptr);
    ASSERT_NE(second.ribbonBar(), nullptr);

    ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceTheme),
                                           QString::fromLatin1(kAppearanceThemeLight));
    QCoreApplication::processEvents();
    const QString light_first = first.styleSheet();
    const QString light_second = second.styleSheet();

    ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceTheme),
                                           QString::fromLatin1(kAppearanceThemeDark));
    QCoreApplication::processEvents();
    const QString dark_first = first.styleSheet();
    const QString dark_second = second.styleSheet();

    EXPECT_EQ(light_first, light_second);
    EXPECT_EQ(dark_first, dark_second);
    EXPECT_NE(light_first, dark_first);
}
