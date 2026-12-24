#include "theme/theme_manager.h"

#include "config/config_defs.h"
#include "config/config_manager.h"
#include "theme/theme_style.h"

#include <QApplication>
#include <QCoreApplication>
#include <QStandardPaths>
#include <gtest/gtest.h>

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("qt_self_dev_kit_test"));
    QCoreApplication::setApplicationName(QStringLiteral("theme_manager_test"));
    QApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

TEST(ThemeManager, InstallIsIdempotentAndAppliesInitialPalette) {
    ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceTheme),
                                           QString::fromLatin1(kAppearanceThemeLight));
    QObject context;
    int applied_count = 0;
    QObject::connect(&ThemeManager::Instance(), &ThemeManager::ThemeApplied, &context,
                     [&applied_count](const theme_style::ThemePalette&) { ++applied_count; });

    ThemeManager::Instance().Install();
    EXPECT_EQ(applied_count, 1);
    EXPECT_FALSE(ThemeManager::Instance().Palette().dark);
    EXPECT_EQ(ThemeManager::Instance().Palette().dark, theme_style::CurrentThemePalette().dark);

    ThemeManager::Instance().Install();
    EXPECT_EQ(applied_count, 1);
}

TEST(ThemeManager, ConfigChangesCoalesceIntoOneThemeApplied) {
    ThemeManager::Instance().Install();
    QObject context;
    int applied_count = 0;
    QObject::connect(&ThemeManager::Instance(), &ThemeManager::ThemeApplied, &context,
                     [&applied_count](const theme_style::ThemePalette&) { ++applied_count; });

    ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceTheme),
                                           QString::fromLatin1(kAppearanceThemeDark));
    ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceAccent), QStringLiteral("#0099BC"));
    EXPECT_EQ(applied_count, 0);
    QCoreApplication::processEvents();
    EXPECT_EQ(applied_count, 1);
    EXPECT_TRUE(ThemeManager::Instance().Palette().dark);
}

TEST(ThemeManager, MaterialRequestComesFromConfig) {
    ThemeManager::Instance().Install();
    // 测试配置目录跨进程保留：先归一到 off，避免上次运行的 mica 让本次 set 无变化
    ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigWindowMaterial),
                                           QString::fromLatin1(kAppearanceWindowMaterialOff));
    QCoreApplication::processEvents();

    QObject context;
    int applied_count = 0;
    QObject::connect(&ThemeManager::Instance(), &ThemeManager::ThemeApplied, &context,
                     [&applied_count](const theme_style::ThemePalette&) { ++applied_count; });

    ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigWindowMaterial),
                                           QString::fromLatin1(kAppearanceWindowMaterialMica));
    QCoreApplication::processEvents();
    EXPECT_EQ(applied_count, 1);
    EXPECT_EQ(ThemeManager::Instance().Palette().material, theme_style::MaterialMode::Mica);
    EXPECT_TRUE(ThemeManager::Instance().Palette().HasMaterial());
}

TEST(ThemeManager, RefreshCoalescesManualRequests) {
    ThemeManager::Instance().Install();
    QObject context;
    int applied_count = 0;
    QObject::connect(&ThemeManager::Instance(), &ThemeManager::ThemeApplied, &context,
                     [&applied_count](const theme_style::ThemePalette&) { ++applied_count; });

    ThemeManager::Instance().Refresh();
    ThemeManager::Instance().Refresh();
    EXPECT_EQ(applied_count, 0);
    QCoreApplication::processEvents();
    EXPECT_EQ(applied_count, 1);
}
