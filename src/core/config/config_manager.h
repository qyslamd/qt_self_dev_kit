#ifndef QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_MANAGER_H_
#define QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_MANAGER_H_

#include <QHash>
#include <QMap>
#include <QObject>
#include <QSettings>
#include <QVariant>
#include <memory>

// 全局配置管理：QSettings(INI) 后端 + 默认值映射 + 变更通知。
// 单线程亲和（GUI 线程）；configChanged 在调用 set 的线程发射。
class ConfigManager : public QObject {
    Q_OBJECT
public:
    // config_file 非空时整份配置改用该 INI（读写都在这里），仅首次调用生效；
    // 默认路径是 AppLocalDataLocation/config/<应用名>.ini
    static ConfigManager& instance(const QString& config_file = QString());
    ~ConfigManager() override;

    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;

    template <typename T>
    T get(const QString& key, const T& default_value = T()) const;
    template <typename T>
    void set(const QString& key, const T& value);

    // 注入一次性覆盖：get 优先读它（高于 INI 与注册默认值），不落盘、进程内
    // 有效。供命令行 --set 使用——外部驱动（funq 脚本 / 测试）不改用户的
    // 配置文件就能临时换行为
    void setOverride(const QString& key, const QVariant& value);
    const QHash<QString, QVariant>& overrides() const { return overrides_; }

    // 立即同步到磁盘；当前 INI 文件绝对路径
    void sync();
    QString filePath() const;

Q_SIGNALS:
    void configChanged(const QString& key);

private:
    explicit ConfigManager(const QString& config_file);
    QVariant getDefaultValue(const QString& key) const;
    void InitDefaultValues();

    std::unique_ptr<QSettings> settings_;
    QMap<QString, QVariant> default_values_;
    QHash<QString, QVariant> overrides_;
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
QVariant ConfigManager::get<QVariant>(const QString& key, const QVariant& default_value) const;
template <>
void ConfigManager::set<QVariant>(const QString& key, const QVariant& value);

// 命令行到配置的三处注入：启动缩放、配置文件路径、--set 覆盖
namespace config_cmdline {

// 界面缩放的注入时机很死：QT_SCALE_FACTOR 是平台插件初始化时读的环境变量，
// 必须早于 QApplication。此刻 ConfigManager 还没建起来，只能按固定路径直接
// 读 INI，并手工扫一遍 argv 认 --config 与 --set ui/scale_index=N
void ApplyBootUiScale(int argc, char* argv[]);

// 取命令行指定的配置文件，支持 "--config path" 与 "--config=path"；
// 未指定时返回空串，ConfigManager 走默认路径
QString ConfigFileFromArguments();

// 注入 --set 覆盖：支持 "--set key=value" 与 "--set=key=value"。
// 只影响本次进程，不写配置文件
void ApplyCommandLineOverrides();

}  // namespace config_cmdline

#endif  // QWIDGET_NEW_UI_CORE_CONFIG_CONFIG_MANAGER_H_
