#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "funq_embed/funq_embed.h"
#include "shared/style_sheet.h"
#include "shell/mainwindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QMetaType>
#include <QStringList>
#include <QTabBar>

#ifndef APP_VERSION
#define APP_VERSION "0.0.0"
#endif

// Qt5 的 QTabBar::SelectionBehavior 没有 Q_ENUM，属性里只记了裸名字
// "SelectionBehavior"。funq 遍历属性读到它会报「unregistered datatype」，
// 这里按那个名字注册一份，读取就能正常返回
Q_DECLARE_METATYPE(QTabBar::SelectionBehavior)

namespace {

QString ConfigFileFromArguments() {
    const QStringList args = QCoreApplication::arguments();
    for (int i = 0; i + 1 < args.size(); ++i) {
        if (args.at(i) == QLatin1String("--config")) {
            return args.at(i + 1);
        }
    }
    return QString();
}

// 注入 --set 覆盖：支持 "--set key=value" 与 "--set=key=value"。
// 只影响本次进程，不写配置文件
void ApplyCommandLineOverrides() {
    const QStringList args = QCoreApplication::arguments();
    for (int i = 0; i < args.size(); ++i) {
        QString item;
        if (args.at(i) == QLatin1String("--set") && i + 1 < args.size()) {
            item = args.at(++i);
        } else if (args.at(i).startsWith(QLatin1String("--set="))) {
            item = args.at(i).mid(QStringLiteral("--set=").size());
        }
        if (item.isEmpty()) {
            continue;
        }
        const int eq = item.indexOf(QLatin1Char('='));
        if (eq <= 0) {
            continue;
        }
        ConfigManager::instance().setOverride(item.left(eq), item.mid(eq + 1));
    }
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
    // 原生无边框窗口要求兄弟控件不各自创建原生句柄
    QCoreApplication::setAttribute(Qt::AA_DontCreateNativeWidgetSiblings);

    // 必须在读属性之前注册；名字与 QTabBar 属性里记录的类型名一致
    qRegisterMetaType<QTabBar::SelectionBehavior>("SelectionBehavior");
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("qwidget_new_ui"));
    QCoreApplication::setApplicationName(QStringLiteral("qwidget_new_ui"));
    QCoreApplication::setApplicationVersion(QStringLiteral(APP_VERSION));
    // 任务栏/Alt+Tab 用窗口图标；exe 自身图标在 app.rc 里
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/app_icon_small.svg")));

    // 配置必须在样式之前就绪：主题/强调色从这里读，--set 覆盖也在这时注入
    ConfigManager::instance(ConfigFileFromArguments());
    ApplyCommandLineOverrides();

    ApplyStyleSheet(app, ResolveThemeId(), QString(), ResolveAccentHex());

    // UI 测试入口：环境变量优先，其次配置；只监听回环，默认关闭
    const QString funq_env = qEnvironmentVariable("QWIDGET_FUNQ").trimmed();
    const bool funq_enabled =
        funq_env.isEmpty()
            ? ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigFunqEnabled), kConfigFunqDefaultEnabled)
            : funq_env == QLatin1String("1");
    if (funq_enabled) {
        int funq_port = qEnvironmentVariableIntValue("QWIDGET_FUNQ_PORT");
        if (funq_port <= 0) {
            funq_port =
                ConfigManager::instance().get<int>(QString::fromLatin1(kConfigFunqPort), kConfigFunqDefaultPort);
        }
        funq_embed::Start(funq_port);
    }

    MainWindow window;
    window.show();

    return app.exec();
}
