#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "funq_embed/funq_embed.h"
#include "shared/theme_style.h"
#include "shell/mainwindow.h"

#include <QApplication>
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QMetaType>
#include <QSettings>
#include <QStandardPaths>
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

// 界面缩放的注入时机很死：QT_SCALE_FACTOR 是平台插件初始化时读的环境变量，
// 必须早于 QApplication。此刻 ConfigManager 还没建起来，只能按固定路径直接
// 读 INI，并手工扫一遍 argv 认 --config 与 --set ui/scale_index=N
void ApplyBootUiScale(int argc, char* argv[]) {
    QString config_file;
    int override_index = -1;
    const QString scale_key = QString::fromLatin1(kConfigUiScaleIndex) + QLatin1Char('=');

    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QLatin1String("--config") && i + 1 < argc) {
            config_file = QString::fromLocal8Bit(argv[++i]);
            continue;
        }
        if (arg.startsWith(QLatin1String("--config="))) {
            config_file = arg.mid(QStringLiteral("--config=").size());
            continue;
        }
        QString value;
        if (arg == QLatin1String("--set") && i + 1 < argc) {
            value = QString::fromLocal8Bit(argv[++i]);
        } else if (arg.startsWith(QLatin1String("--set="))) {
            value = arg.mid(QStringLiteral("--set=").size());
        }
        if (!value.startsWith(scale_key)) {
            continue;
        }
        bool ok = false;
        const int index = value.mid(scale_key.size()).toInt(&ok);
        if (ok && index >= 0 && index <= kConfigUiScaleIndexMax) {
            override_index = index;
        }
    }

    const QString path =
        config_file.isEmpty()
            ? QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation))
                  .filePath(QStringLiteral("config/") + QCoreApplication::applicationName() + QStringLiteral(".ini"))
            : QFileInfo(config_file).absoluteFilePath();
    const int index = override_index >= 0
                          ? override_index
                          : QSettings(path, QSettings::IniFormat)
                                .value(QString::fromLatin1(kConfigUiScaleIndex), kConfigUiScaleIndexDefault)
                                .toInt();
    // 索引 0 什么都不设：跟随系统。上一轮注入的变量由重启那段负责摘掉，
    // 这里不需要再兜底——见 MainWindowBase::PerformRestart
    if (index > 0) {
        const double scale = 1.0 + 0.25 * qMin(index, kConfigUiScaleIndexMax);
        qputenv("QT_SCALE_FACTOR", QByteArray::number(scale));
    }
}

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

    // 组织/应用名要在读启动配置之前设好：缩放配置的默认路径用得到它们
    QCoreApplication::setOrganizationName(QStringLiteral("qwidget_new_ui"));
    QCoreApplication::setApplicationName(QStringLiteral("qwidget_new_ui"));
    ApplyBootUiScale(argc, argv);

    // 必须在读属性之前注册；名字与 QTabBar 属性里记录的类型名一致
    qRegisterMetaType<QTabBar::SelectionBehavior>("SelectionBehavior");
    QApplication app(argc, argv);
    QCoreApplication::setApplicationVersion(QStringLiteral(APP_VERSION));
    // 任务栏/Alt+Tab 用窗口图标；exe 自身图标在 app.rc 里
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/app_icon_small.svg")));

    // 配置必须在样式之前就绪：主题/强调色从这里读，--set 覆盖也在这时注入
    ConfigManager::instance(ConfigFileFromArguments());
    ApplyCommandLineOverrides();

    theme_style::ApplyStyleSheet(app, theme_style::ResolveThemeId(), QString(), theme_style::ResolveAccentHex(),
                                 theme_style::ResolveColorSchemeId());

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
