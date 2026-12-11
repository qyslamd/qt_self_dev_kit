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
