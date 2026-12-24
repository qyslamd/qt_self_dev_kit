#include "config/config_defs.h"
#include "config/config_manager.h"
#include "funq_embed/funq_embed.h"
#include "logging/logger.h"
#include "mainwindow.h"
#include "theme/cursor_theme_defs.h"
#include "theme/cursor_theme_manager.h"
#include "theme/theme_manager.h"

#include <QApplication>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>

#ifndef APP_VERSION
#define APP_VERSION "0.0.0"
#endif

int main(int argc, char* argv[]) {
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif
    QCoreApplication::setAttribute(Qt::AA_DontCreateNativeWidgetSiblings);

    QCoreApplication::setOrganizationName(QStringLiteral("ribbon_gallery"));
    QCoreApplication::setApplicationName(QStringLiteral("ribbon_gallery"));
    // 先把 Qt 消息接入日志核心的启动期缓冲，早期 qWarning 不丢
    Logger::InstallMessageHandler();

    QApplication app(argc, argv);
    QCoreApplication::setApplicationVersion(QStringLiteral(APP_VERSION));

    // 配置必须在样式之前就绪：主题/主题色从这里读，--set 覆盖也在这时注入
    ConfigManager& config = ConfigManager::instance(ConfigManager::ConfigFileFromArguments());
    config.registerDefaults({
        {QString::fromLatin1(kConfigCursorEnabled), kConfigCursorDefaultEnabled},
        {QString::fromLatin1(kConfigCursorSize), kConfigCursorDefaultSize},
    });
    ConfigManager::ApplyCommandLineOverrides();

    // 日志系统必须早于样式/光标/funq/窗口初始化，配置与 --set 已就绪
    Logger::Init();
    Logger::Log(LogLevel::kInfo, "MAIN",
                QStringLiteral("应用启动，版本: %1，Qt: %2")
                    .arg(QCoreApplication::applicationVersion(), QString::fromLatin1(qVersion())));
    Logger::Log(LogLevel::kInfo, "MAIN",
                QStringLiteral("配置: %1；日志目录: %2").arg(config.filePath(), Logger::LogDirectory()));
    Logger::Log(LogLevel::kInfo, "MAIN",
                QStringLiteral("命令行: %1").arg(QCoreApplication::arguments().join(QLatin1Char(' '))));

    // ThemeManager::Install() 内部会初始化库资源，窗口图标要在其后加载
    ThemeManager::Instance().Install();
    Logger::Log(LogLevel::kDebug, "THEME", QStringLiteral("主题与样式表已应用"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/app_icon_small.svg")));

    // 自定义鼠标指针：读配置并监听变更。必须声明在窗口之前：析构晚于窗口，恢复系统光标
    CursorThemeManager cursor_theme;
    cursor_theme.Install();

    // UI 自动化入口：环境变量优先，其次配置；只监听回环，默认关闭
    const int funq_port = funq_embed::StartFromConfig();
    if (funq_port > 0) {
        Logger::Log(LogLevel::kWarn, "FUNQ",
                    QStringLiteral("内嵌 funq 调试服务已开启: 127.0.0.1:%1（仅限测试/调试环境）").arg(funq_port));
    }

    MainWindow window;
    window.show();

    const int ret = app.exec();
    // 窗口已析构（作用域结束），日志最后关闭
    Logger::Log(LogLevel::kInfo, "MAIN", QStringLiteral("应用程序退出"));
    Logger::Shutdown();
    return ret;
}
