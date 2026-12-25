#include "SARibbonBar.h"
#include "SARibbonSystemButtonBar.h"
#include "SARibbonTabBar.h"
#include "config/config_defs.h"
#include "config/config_manager.h"
#include "shell/ribbon_mainwindow_base.h"
#include "theme/theme_manager.h"
#include "theme/theme_style.h"

#include <QApplication>
#include <QCoreApplication>
#include <QStandardPaths>
#include <QToolButton>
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

TEST(RibbonShell, HostThemeKeepsStructuralDataAndSurvivesDeferredApply) {
    RibbonMainWindowBase window;
    ASSERT_NE(window.ribbonBar(), nullptr);
    SARibbonTabBar* tab_bar = window.ribbonBar()->ribbonTabBar();
    ASSERT_NE(tab_bar, nullptr);
    EXPECT_EQ(tab_bar->tabMargin(), QMargins(5, 0, 0, 0));
    EXPECT_EQ(static_cast<int>(tab_bar->tabIndicatorStyle()),
              static_cast<int>(SARibbonTabIndicator::None));
    EXPECT_FALSE(tab_bar->tabUnderlineColor().isValid());

    const QString before = window.styleSheet();
    SARibbonSystemButtonBar* system_bar = window.windowButtonBar();
    ASSERT_NE(system_bar, nullptr);
    ASSERT_FALSE(before.isEmpty());
    EXPECT_EQ(system_bar->styleSheet(), before);

    // 构造末尾的 singleShot(0) 延迟主题应用不能覆盖宿主展开的 QSS
    QCoreApplication::processEvents();
    EXPECT_EQ(window.styleSheet(), before);
    EXPECT_EQ(system_bar->styleSheet(), before);
    EXPECT_FALSE(window.styleSheet().contains(QLatin1Char('@')));
}

TEST(RibbonShell, SystemButtonGlyphColorFollowsTheme) {
    RibbonMainWindowBase window;
    SARibbonSystemButtonBar* system_bar = window.windowButtonBar();
    ASSERT_NE(system_bar, nullptr);

    ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceTheme),
                                           QString::fromLatin1(kAppearanceThemeLight));
    QCoreApplication::processEvents();
    ASSERT_TRUE(window.styleSheet().contains(QStringLiteral("qproperty-glyphColor")));
    EXPECT_EQ(system_bar->styleSheet(), window.styleSheet());
    QToolButton* minimize_button =
        system_bar->findChild<QToolButton*>(QStringLiteral("SAMinimizeWindowButton"));
    ASSERT_NE(minimize_button, nullptr);
    minimize_button->ensurePolished();
    const QColor light_glyph = minimize_button->property("glyphColor").value<QColor>();
    ASSERT_TRUE(light_glyph.isValid());
    EXPECT_EQ(light_glyph, theme_style::CurrentThemePalette().chrome_text);

    ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceTheme),
                                           QString::fromLatin1(kAppearanceThemeDark));
    QCoreApplication::processEvents();
    EXPECT_EQ(system_bar->styleSheet(), window.styleSheet());
    minimize_button =
        system_bar->findChild<QToolButton*>(QStringLiteral("SAMinimizeWindowButton"));
    ASSERT_NE(minimize_button, nullptr);
    minimize_button->ensurePolished();
    const QColor dark_glyph = minimize_button->property("glyphColor").value<QColor>();
    ASSERT_TRUE(dark_glyph.isValid());
    EXPECT_EQ(dark_glyph, theme_style::CurrentThemePalette().chrome_text);
    EXPECT_NE(dark_glyph, light_glyph);
}
