#ifndef QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_MANAGER_H_
#define QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_MANAGER_H_

#include "qt_self_dev_kit_export.h"

#include <QHash>
#include <QObject>
#include <QScopedPointer>
#include <QVariant>

// 全局配置管理：QSettings(INI) 后端 + 默认值映射 + 变更通知。
// 单线程亲和（GUI 线程）；configChanged 在调用 set 的线程发射。
class QT_SELF_DEV_KIT_API ConfigManager : public QObject {
    Q_OBJECT
public:
    // config_file 非空时整份配置改用该 INI（读写都在这里），仅首次调用生效；
    // 默认路径是 AppLocalDataLocation/config/<应用名>.ini
    static ConfigManager& instance(const QString& config_file = QString());
    // 默认配置文件路径；启动早期（ConfigManager 尚未创建时）也用它读盘
    static QString defaultConfigFilePath();

    // 取命令行指定的配置文件，支持 "--config path" 与 "--config=path"；
    // 未指定时返回空串，instance() 走默认路径
    static QString ConfigFileFromArguments();

    // 注入命令行 --set 覆盖：支持 "--set key=value" 与 "--set=key=value"。
    // 只影响本次进程，不写配置文件
    static void ApplyCommandLineOverrides();

    ~ConfigManager() override;

    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;

    template <typename T>
    T get(const QString& key, const T& default_value = T()) const;
    template <typename T>
    void set(const QString& key, const T& value);

    // 注册默认值：库构造时注册核心键，app 在创建页面前注册页面专属键
    void registerDefault(const QString& key, const QVariant& value);
    void registerDefaults(const QHash<QString, QVariant>& defaults);

    // 注入一次性覆盖：get 优先读它（高于 INI 与注册默认值），不落盘、进程内
    // 有效。供命令行 --set 使用——外部驱动（funq 脚本 / 测试）不改用户的
    // 配置文件就能临时换行为
    void setOverride(const QString& key, const QVariant& value);
    void removeOverride(const QString& key);
    bool isOverridden(const QString& key) const;
    const QHash<QString, QVariant>& overrides() const;

    // 立即同步到磁盘；当前 INI 文件绝对路径
    void sync();
    QString filePath() const;

Q_SIGNALS:
    void configChanged(const QString& key);

private:
    explicit ConfigManager(const QString& config_file);
    QVariant getDefaultValue(const QString& key) const;
    void InitDefaultValues();

    class Private;
    Private* d_func() const;
    QScopedPointer<Private> d_ptr;
};

template <typename T>
T ConfigManager::get(const QString& key, const T& default_value) const {
    return get(key, QVariant::fromValue(default_value)).template value<T>();
}

template <typename T>
void ConfigManager::set(const QString& key, const T& value) {
    set(key, QVariant::fromValue(value));
}

// QVariant 特化：非内联实现
template <>
QT_SELF_DEV_KIT_API QVariant ConfigManager::get<QVariant>(const QString& key, const QVariant& default_value) const;
template <>
QT_SELF_DEV_KIT_API void ConfigManager::set<QVariant>(const QString& key, const QVariant& value);

#endif  // QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_MANAGER_H_
