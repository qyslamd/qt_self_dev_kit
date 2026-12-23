#include "config_manager.h"

#include "config_defs.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

ConfigManager::ConfigManager(const QString& config_file) {
    if (!config_file.isEmpty()) {
        const QFileInfo info(config_file);
        QDir().mkpath(info.absolutePath());
        settings_ = std::make_unique<QSettings>(info.absoluteFilePath(), QSettings::IniFormat);
    } else {
        const QString config_path = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/config";
        QDir().mkpath(config_path);
        QString app_name = QCoreApplication::applicationName();
        if (app_name.isEmpty()) {
            app_name = QStringLiteral("app");
        }
        settings_ = std::make_unique<QSettings>(config_path + "/" + app_name + ".ini", QSettings::IniFormat);
    }
    settings_->setIniCodec("UTF-8");
    InitDefaultValues();
}

ConfigManager::~ConfigManager() = default;

ConfigManager& ConfigManager::instance(const QString& config_file) {
    static ConfigManager inst(config_file);
    return inst;
}

QString ConfigManager::filePath() const {
    return settings_ != nullptr ? settings_->fileName() : QString();
}

void ConfigManager::InitDefaultValues() {
    default_values_[QString::fromLatin1(kConfigAppearanceTheme)] = QString::fromLatin1(kConfigAppearanceThemeDefault);
    default_values_[QString::fromLatin1(kConfigAppearanceAccent)] = QString::fromLatin1(kConfigAppearanceAccentDefault);
    default_values_[QString::fromLatin1(kConfigTabPosition)] = QString::fromLatin1(kConfigTabPositionDefault);
    default_values_[QString::fromLatin1(kConfigFunqEnabled)] = kConfigFunqDefaultEnabled;
    default_values_[QString::fromLatin1(kConfigFunqPort)] = kConfigFunqDefaultPort;
    default_values_[QString::fromLatin1(kConfigDocsFontSize)] = kConfigDocsDefaultFontSize;
    default_values_[QString::fromLatin1(kConfigDocsLineHeight)] = kConfigDocsDefaultLineHeight;
    default_values_[QString::fromLatin1(kConfigDocsMeasure)] = kConfigDocsDefaultMeasure;
}

QVariant ConfigManager::getDefaultValue(const QString& key) const {
    return default_values_.value(key, QVariant());
}

void ConfigManager::setOverride(const QString& key, const QVariant& value) {
    overrides_.insert(key, value);
}

template <>
QVariant ConfigManager::get<QVariant>(const QString& key, const QVariant& default_value) const {
    // 覆盖层（--set）最优先；然后是已注册的默认值；未注册时才用调用方显式默认值
    const auto it = overrides_.constFind(key);
    if (it != overrides_.constEnd()) {
        return it.value();
    }
    QVariant default_val = getDefaultValue(key);
    if (!default_val.isValid()) {
        default_val = default_value;
    }
    return settings_->value(key, default_val);
}

template <>
void ConfigManager::set<QVariant>(const QString& key, const QVariant& value) {
    if (get<QVariant>(key) == value) {
        return;  // 值未变化，不触发更新
    }
    settings_->setValue(key, value);
    Q_EMIT configChanged(key);
}

void ConfigManager::sync() {
    settings_->sync();
}

namespace config_cmdline {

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
