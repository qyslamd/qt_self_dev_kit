#include "SARibbonMainWindow.h"
#include "config/config_defs.h"
#include "config/config_manager.h"
#include "funq_embed/funq_embed.h"
#include "mainwindow.h"
#include "theme/cursor_theme_defs.h"
#include "theme/cursor_theme_manager.h"
#include "theme/theme_manager.h"
#include "theme/theme_style.h"
#include "widgets/click_feedback.h"
#include "widgets/tooltip_bubble.h"

#include <QApplication>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QMetaType>
#include <QPoint>
#include <QStringList>

Q_DECLARE_METATYPE(SARibbonTheme)

namespace {

QString ConfigFileFromArguments(const QStringList& args) {
    for (int i = 0; i < args.size(); ++i) {
        if (args.at(i) == QLatin1String("--config") && i + 1 < args.size()) {
            return args.at(i + 1);
        }
        if (args.at(i).startsWith(QLatin1String("--config="))) {
            return args.at(i).mid(QStringLiteral("--config=").size());
        }
    }
    return QString();
}

void ApplyCommandLineOverrides(const QStringList& args) {
    for (int i = 0; i < args.size(); ++i) {
        QString item;
        if (args.at(i) == QLatin1String("--set") && i + 1 < args.size()) {
            item = args.at(++i);
        } else if (args.at(i).startsWith(QLatin1String("--set="))) {
            item = args.at(i).mid(QStringLiteral("--set=").size());
        }
        const int eq = item.indexOf(QLatin1Char('='));
        if (eq <= 0) {
            continue;
        }
        ConfigManager::instance().setOverride(item.left(eq), item.mid(eq + 1));
    }
}

QString FunqEnableEnvValue() {
    const QString value = qEnvironmentVariable("QSDK_FUNQ").trimmed();
    return value.isEmpty() ? qEnvironmentVariable("QWIDGET_FUNQ").trimmed() : value;
}

int FunqPortEnvValue() {
    const int port = qEnvironmentVariableIntValue("QSDK_FUNQ_PORT");
    return port > 0 ? port : qEnvironmentVariableIntValue("QWIDGET_FUNQ_PORT");
}

}  // namespace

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
    qRegisterMetaType<SARibbonTheme>("SARibbonTheme");

    QApplication app(argc, argv);
    theme_style::EnsureStyleResources();
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/app_icon_small.svg")));

    const QStringList arguments = QCoreApplication::arguments();
    ConfigManager& config = ConfigManager::instance(ConfigFileFromArguments(arguments));
    config.registerDefaults({
        {QString::fromLatin1(kConfigCursorEnabled), kConfigCursorDefaultEnabled},
        {QString::fromLatin1(kConfigCursorSize), kConfigCursorDefaultSize},
    });
    ApplyCommandLineOverrides(arguments);
    ThemeManager::Instance().Install();

    // 设置页里的自绘提示气泡与自定义鼠标指针开关：各自监听配置变更
    TooltipBubble::Install();
    CursorThemeManager cursor_theme;
    cursor_theme.Install();

    // 外部驱动的点击可视反馈：funq 投递鼠标事件前先显示实心圆
    ClickFeedback::Install();
    funq_embed::SetClickFeedbackHook([](QObject* target, const QPoint& global_pos) {
        if (auto* widget = qobject_cast<QWidget*>(target)) {
            ClickFeedback::Show(widget, global_pos);
        }
    });

    // UI 自动化入口：环境变量优先，其次配置；只监听回环，默认关闭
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
    }

    MainWindow window;
    window.show();
    return app.exec();
}
