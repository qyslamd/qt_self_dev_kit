#include "config_manager.h"

#include "config_defs.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QMap>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <memory>

class ConfigManager::Private {
public:
    explicit Private(const QString& config_file) {
        if (!config_file.isEmpty()) {
            const QFileInfo info(config_file);
            QDir().mkpath(info.absolutePath());
            settings = std::make_unique<QSettings>(info.absoluteFilePath(), QSettings::IniFormat);
        } else {
            const QString path = ConfigManager::defaultConfigFilePath();
            QDir().mkpath(QFileInfo(path).absolutePath());
            settings = std::make_unique<QSettings>(path, QSettings::IniFormat);
        }
        settings->setIniCodec("UTF-8");
    }

    void InitDefaultValues() {
        default_values.insert(QString::fromLatin1(kConfigLogLevel),
                              QString::fromLatin1(kConfigLogLevelDefault));
        default_values.insert(QString::fromLatin1(kConfigLogDir),
                              QString::fromLatin1(kConfigLogDirDefault));
        default_values.insert(QString::fromLatin1(kConfigLogMaxFileSize), kConfigLogDefaultMaxFileSize);
        default_values.insert(QString::fromLatin1(kConfigLogMaxFileCount), kConfigLogDefaultMaxFileCount);
        default_values.insert(QString::fromLatin1(kConfigLogKeepDays), kConfigLogDefaultKeepDays);
        default_values.insert(QString::fromLatin1(kConfigLogFmtTime), kConfigLogFmtDefaultTime);
        default_values.insert(QString::fromLatin1(kConfigLogFmtLevel), kConfigLogFmtDefaultLevel);
        default_values.insert(QString::fromLatin1(kConfigLogFmtThread), kConfigLogFmtDefaultThread);
        default_values.insert(QString::fromLatin1(kConfigLogFmtModule), kConfigLogFmtDefaultModule);
        default_values.insert(QString::fromLatin1(kConfigLogFmtSource), kConfigLogFmtDefaultSource);
        default_values.insert(QString::fromLatin1(kConfigLogFmtFunc), kConfigLogFmtDefaultFunc);
        default_values.insert(QString::fromLatin1(kConfigLogFmtMessage), kConfigLogFmtDefaultMessage);
        default_values.insert(QString::fromLatin1(kConfigLogRedact), kConfigLogRedactDefault);
        default_values.insert(QString::fromLatin1(kConfigAppearanceTheme),
                              QString::fromLatin1(kConfigAppearanceThemeDefault));
        default_values.insert(QString::fromLatin1(kConfigAppearanceAccent),
                              QString::fromLatin1(kConfigAppearanceAccentDefault));
        default_values.insert(QString::fromLatin1(kConfigTabPosition), QString::fromLatin1(kConfigTabPositionDefault));
        default_values.insert(QString::fromLatin1(kConfigTabAppearance),
                              QString::fromLatin1(kConfigTabAppearanceDefault));
        default_values.insert(QString::fromLatin1(kConfigTabRipple), kConfigTabRippleDefault);
        default_values.insert(QString::fromLatin1(kConfigWindowMaterial),
                              QString::fromLatin1(kConfigWindowMaterialDefault));
        default_values.insert(QString::fromLatin1(kConfigCustomTooltip), kConfigCustomTooltipDefault);
        default_values.insert(QString::fromLatin1(kConfigUiFont), QString::fromLatin1(kConfigUiFontDefault));
        default_values.insert(QString::fromLatin1(kConfigBannerAnchor),
                              QString::fromLatin1(kConfigBannerAnchorDefault));
        default_values.insert(QString::fromLatin1(kConfigBannerGrowth),
                              QString::fromLatin1(kConfigBannerGrowthDefault));
        default_values.insert(QString::fromLatin1(kConfigWindowWidth), kConfigWindowDefaultWidth);
        default_values.insert(QString::fromLatin1(kConfigWindowHeight), kConfigWindowDefaultHeight);
        default_values.insert(QString::fromLatin1(kConfigFunqEnabled), kConfigFunqDefaultEnabled);
        default_values.insert(QString::fromLatin1(kConfigFunqPort), kConfigFunqDefaultPort);
        default_values.insert(QString::fromLatin1(kConfigPickEnabled), kConfigPickDefaultEnabled);
    }

    std::unique_ptr<QSettings> settings;
    QMap<QString, QVariant> default_values;
    QHash<QString, QVariant> overrides;
};

QString ConfigManager::ConfigFileFromArguments() {
    const QStringList args = QCoreApplication::arguments();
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

void ConfigManager::ApplyCommandLineOverrides() {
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
        instance().setOverride(item.left(eq), item.mid(eq + 1));
    }
}

ConfigManager::ConfigManager(const QString& config_file) : d_ptr(new Private(config_file)) {
    d_func()->InitDefaultValues();
}

ConfigManager::~ConfigManager() = default;

ConfigManager::Private* ConfigManager::d_func() const {
    return d_ptr.data();
}

ConfigManager& ConfigManager::instance(const QString& config_file) {
    static ConfigManager inst(config_file);
    return inst;
}

QString ConfigManager::defaultConfigFilePath() {
    const QString config_path = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/config";
    QString app_name = QCoreApplication::applicationName();
    if (app_name.isEmpty()) {
        app_name = QStringLiteral("app");
    }
    return config_path + "/" + app_name + ".ini";
}

QString ConfigManager::filePath() const {
    return d_func()->settings != nullptr ? d_func()->settings->fileName() : QString();
}

void ConfigManager::InitDefaultValues() {
    d_func()->InitDefaultValues();
}

QVariant ConfigManager::getDefaultValue(const QString& key) const {
    return d_func()->default_values.value(key, QVariant());
}

void ConfigManager::registerDefault(const QString& key, const QVariant& value) {
    d_func()->default_values.insert(key, value);
}

void ConfigManager::registerDefaults(const QHash<QString, QVariant>& defaults) {
    for (auto it = defaults.constBegin(); it != defaults.constEnd(); ++it) {
        d_func()->default_values.insert(it.key(), it.value());
    }
}

void ConfigManager::setOverride(const QString& key, const QVariant& value) {
    d_func()->overrides.insert(key, value);
}

void ConfigManager::removeOverride(const QString& key) {
    d_func()->overrides.remove(key);
}

bool ConfigManager::isOverridden(const QString& key) const {
    return d_func()->overrides.contains(key);
}

const QHash<QString, QVariant>& ConfigManager::overrides() const {
    return d_func()->overrides;
}

template <>
QVariant ConfigManager::get<QVariant>(const QString& key, const QVariant& default_value) const {
    // 覆盖层（--set）最优先；然后是已注册的默认值；未注册时才用调用方显式默认值
    const auto it = d_func()->overrides.constFind(key);
    if (it != d_func()->overrides.constEnd()) {
        return it.value();
    }
    QVariant default_val = getDefaultValue(key);
    if (!default_val.isValid()) {
        default_val = default_value;
    }
    return d_func()->settings->value(key, default_val);
}

template <>
void ConfigManager::set<QVariant>(const QString& key, const QVariant& value) {
    // 被 override 的键本次进程内以 override 为准，不再写 INI 或发通知，
    // 避免外部驱动通过 UI 操作污染用户配置
    if (d_func()->overrides.contains(key)) {
        return;
    }
    if (get<QVariant>(key) == value) {
        return;  // 值未变化，不触发更新
    }
    d_func()->settings->setValue(key, value);
    Q_EMIT configChanged(key);
}

void ConfigManager::sync() {
    d_func()->settings->sync();
}
