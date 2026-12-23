#include "config_cmdline.h"

#include "app_config_defs.h"
#include "core/config/config_defs.h"
#include "core/config/config_manager.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStringList>

namespace config_cmdline {

namespace {

bool HasExplicitConfigArg(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QLatin1String("--config") || arg.startsWith(QLatin1String("--config="))) {
            return true;
        }
    }
    return false;
}

QString LegacyDefaultConfigFilePath() {
    const QString org = QCoreApplication::organizationName();
    const QString app = QCoreApplication::applicationName();
    QCoreApplication::setOrganizationName(QStringLiteral("qwidget_new_ui"));
    QCoreApplication::setApplicationName(QStringLiteral("qwidget_new_ui"));
    const QString path = ConfigManager::defaultConfigFilePath();
    QCoreApplication::setOrganizationName(org);
    QCoreApplication::setApplicationName(app);
    return path;
}

}  // namespace

void MigrateLegacyConfigIfNeeded(int argc, char* argv[]) {
    if (HasExplicitConfigArg(argc, argv)) {
        return;
    }
    const QString new_path = ConfigManager::defaultConfigFilePath();
    if (QFileInfo::exists(new_path)) {
        return;
    }
    const QString legacy_path = LegacyDefaultConfigFilePath();
    if (legacy_path == new_path || !QFileInfo::exists(legacy_path)) {
        return;
    }
    QDir().mkpath(QFileInfo(new_path).absolutePath());
    if (!QFile::copy(legacy_path, new_path)) {
        qWarning() << "迁移旧配置失败" << legacy_path << "->" << new_path;
    }
}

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
        config_file.isEmpty() ? ConfigManager::defaultConfigFilePath() : QFileInfo(config_file).absoluteFilePath();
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
    for (int i = 0; i < args.size(); ++i) {
        if (args.at(i) == QLatin1String("--config") && i + 1 < args.size()) {
            return args.at(i + 1);
        }
        // 等号形式与 ApplyBootUiScale 认的保持一致，否则缩放和配置会分叉到两份 INI
        if (args.at(i).startsWith(QLatin1String("--config="))) {
            return args.at(i).mid(QStringLiteral("--config=").size());
        }
    }
    return QString();
}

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

}  // namespace config_cmdline
