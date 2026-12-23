#include "config/app_config_defs.h"
#include "config/app_env.h"
#include "config/config_cmdline.h"
#include "config/config_manager.h"
#include "funq_embed/funq_embed.h"
#include "logging/logger.h"
#include "mainwindow.h"
#include "theme/cursor_theme_manager.h"
#include "theme/theme_style.h"
#include "theme/tour_theme_bridge.h"
#include "tour/tour_style.h"
#include "widgets/click_feedback.h"

#include <QApplication>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QMetaType>
#include <QTabBar>
#include <QWidget>

#ifndef APP_VERSION
#define APP_VERSION "0.0.0"
#endif

// Qt5 的 QTabBar::SelectionBehavior 没有 Q_ENUM，属性里只记了裸名字
// "SelectionBehavior"。funq 遍历属性读到它会报「unregistered datatype」，
// 这里按那个名字注册一份，读取就能正常返回
Q_DECLARE_METATYPE(QTabBar::SelectionBehavior)

int main(int argc, char* argv[]) {
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif
    // 原生无边框窗口要求兄弟控件不各自创建原生句柄
    QCoreApplication::setAttribute(Qt::AA_DontCreateNativeWidgetSiblings);

    // 组织/应用名要在读启动配置之前设好：缩放配置的默认路径用得到它们
    QCoreApplication::setOrganizationName(QStringLiteral("qsdk_gallery"));
    QCoreApplication::setApplicationName(QStringLiteral("qsdk_gallery"));
    // 先把 Qt 消息接入日志核心的启动期缓冲，配置迁移等早期 qWarning 不丢
    Logger::InstallMessageHandler();
    config_cmdline::MigrateLegacyConfigIfNeeded(argc, argv);
    config_cmdline::ApplyBootUiScale(argc, argv);

    // 必须在读属性之前注册；名字与 QTabBar 属性里记录的类型名一致
    qRegisterMetaType<QTabBar::SelectionBehavior>("SelectionBehavior");
    QApplication app(argc, argv);
    QCoreApplication::setApplicationVersion(QStringLiteral(APP_VERSION));
    // 任务栏/Alt+Tab 用窗口图标；exe 自身图标在 app.rc 里
    theme_style::EnsureStyleResources();
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/app_icon_small.svg")));

    // 配置必须在样式之前就绪：主题/主题色从这里读，--set 覆盖也在这时注入
    ConfigManager& config = ConfigManager::instance(config_cmdline::ConfigFileFromArguments());
    config.registerDefaults({
        {QString::fromLatin1(kConfigDocsFontSize), kConfigDocsDefaultFontSize},
        {QString::fromLatin1(kConfigDocsLineHeight), kConfigDocsDefaultLineHeight},
        {QString::fromLatin1(kConfigDocsMeasure), kConfigDocsDefaultMeasure},
        {QString::fromLatin1(kConfigUiScaleIndex), kConfigUiScaleIndexDefault},
    });
    config_cmdline::ApplyCommandLineOverrides();

    // 日志系统必须早于样式/光标/funq/窗口初始化，配置与 --set 已就绪
    Logger::Init();
    Logger::Log(LogLevel::kInfo, "MAIN",
                QStringLiteral("应用启动，版本: %1，Qt: %2")
                    .arg(QCoreApplication::applicationVersion(), QString::fromLatin1(qVersion())));
    Logger::Log(LogLevel::kInfo, "MAIN",
                QStringLiteral("配置: %1；日志目录: %2").arg(config.filePath(), Logger::LogDirectory()));
    Logger::Log(LogLevel::kInfo, "MAIN",
                QStringLiteral("命令行: %1")
                    .arg(QCoreApplication::arguments().join(QLatin1Char(' '))));

    // 自定义光标：读配置并挂全局事件过滤器（Polish/Show/CursorChange 时换肤），
    // 之后新建的控件也会被替换；析构时恢复系统光标
    CursorThemeManager cursor_theme;
    cursor_theme.Start();

    InstallTourTheme();
    theme_style::RegisterStyleSheetProvider([]() { return TourStyle::styleSheet(); });
    theme_style::ApplyStyleSheet(app, theme_style::ResolveThemeSetting(), QString(), theme_style::ResolveAccentHex());
    Logger::Log(LogLevel::kDebug, "THEME", QStringLiteral("主题与样式表已应用"));

    // 外部驱动点击：funq 投递鼠标事件前先显示实心圆并等显示完，保证反馈先于控件动作
    ClickFeedback::Install();
    funq_embed::SetClickFeedbackHook([](QObject* target, const QPoint& global_pos) {
        if (auto* widget = qobject_cast<QWidget*>(target)) {
            ClickFeedback::Show(widget, global_pos);
        }
    });

    // UI 测试入口：环境变量优先，其次配置；只监听回环，默认关闭
    const QString funq_env = FunqEnableEnvValue();
    const bool funq_enabled = funq_env.isEmpty()
                                  ? config.get<bool>(QString::fromLatin1(kConfigFunqEnabled), kConfigFunqDefaultEnabled)
                                  : funq_env == QLatin1String("1");
    if (funq_enabled) {
        int funq_port = FunqPortEnvValue();
        if (funq_port <= 0) {
            funq_port = config.get<int>(QString::fromLatin1(kConfigFunqPort), kConfigFunqDefaultPort);
        }
        funq_embed::Server::Instance().Start(funq_port);
        Logger::Log(LogLevel::kWarn, "FUNQ",
                    QStringLiteral("内嵌 funq 调试服务已开启: 127.0.0.1:%1（仅限测试/调试环境）").arg(funq_port));
    }

    // 控件拾取模式：配置开启时随程序启动，运行中可在设置页切换
    if (config.get<bool>(QString::fromLatin1(kConfigPickEnabled), kConfigPickDefaultEnabled)) {
        funq_embed::PickMode::Instance().Start();
        Logger::Log(LogLevel::kWarn, "FUNQ", QStringLiteral("控件拾取模式（PICK）已开启"));
    }

    MainWindow window;
    window.show();

    const int ret = app.exec();
    Logger::Log(LogLevel::kInfo, "MAIN", QStringLiteral("应用程序退出"));
    Logger::Shutdown();
    return ret;
}
