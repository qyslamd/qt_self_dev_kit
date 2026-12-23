#include "logging/logger.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <memory>
#include <string>

#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>
#include <QtGlobal>

#include "config/config_defs.h"
#include "config/config_manager.h"
#include "logging/log_core.h"
#include "logging/log_redactor.h"
#include "logging/qt_log_sink.h"

namespace {

bool s_initialized = false;
LoggerInitOptions s_init_options;
LogStore* s_store = nullptr;
std::shared_ptr<QtLogSink> s_qt_sink;
QString s_resolved_log_dir;
LogLevel s_current_level = LogLevel::kInfo;
QObject* s_config_context = nullptr;
QtMessageHandler s_previous_handler = nullptr;
bool s_handler_installed = false;

spdlog::level::level_enum ToSpdlogLevel(LogLevel level) {
    switch (level) {
        case LogLevel::kDebug:
            return spdlog::level::debug;
        case LogLevel::kWarn:
            return spdlog::level::warn;
        case LogLevel::kError:
            return spdlog::level::err;
        case LogLevel::kFatal:
            return spdlog::level::critical;
        case LogLevel::kInfo:
        default:
            return spdlog::level::info;
    }
}

LogLevel LevelFromString(const QString& value) {
    const QString v = value.trimmed().toLower();
    if (v == QLatin1String(kConfigLogLevelDebug)) {
        return LogLevel::kDebug;
    }
    if (v == QLatin1String(kConfigLogLevelWarn)) {
        return LogLevel::kWarn;
    }
    if (v == QLatin1String(kConfigLogLevelError)) {
        return LogLevel::kError;
    }
    if (v == QLatin1String(kConfigLogLevelFatal)) {
        return LogLevel::kFatal;
    }
    return LogLevel::kInfo;
}

QString LevelToString(LogLevel level) {
    switch (level) {
        case LogLevel::kDebug:
            return QString::fromLatin1(kConfigLogLevelDebug);
        case LogLevel::kWarn:
            return QString::fromLatin1(kConfigLogLevelWarn);
        case LogLevel::kError:
            return QString::fromLatin1(kConfigLogLevelError);
        case LogLevel::kFatal:
            return QString::fromLatin1(kConfigLogLevelFatal);
        case LogLevel::kInfo:
        default:
            return QString::fromLatin1(kConfigLogLevelInfo);
    }
}

QString ResolveLogDir(const LoggerInitOptions& options) {
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QString dir = options.log_dir.trimmed();
    if (dir.isEmpty()) {
        dir = ConfigManager::instance()
                  .get<QString>(QString::fromLatin1(kConfigLogDir),
                                QString::fromLatin1(kConfigLogDirDefault))
                  .trimmed();
    }
    if (dir.isEmpty()) {
        return QDir(base).filePath(QStringLiteral("logs"));
    }
    if (QDir::isRelativePath(dir)) {
        if (!base.isEmpty()) {
            dir = QDir(base).absoluteFilePath(dir);
        }
    }
    return QDir::cleanPath(dir);
}

QString ResolveFileName(const LoggerInitOptions& options) {
    QString name = options.file_name.trimmed();
    if (name.isEmpty()) {
        name = QCoreApplication::applicationName();
    }
    if (name.isEmpty()) {
        name = QStringLiteral("app");
    }
    return name;
}

LogPatternOptions LoadPatternOptions(bool for_console) {
    const ConfigManager& cfg = ConfigManager::instance();
    LogPatternOptions options;
    options.time = cfg.get<bool>(QString::fromLatin1(kConfigLogFmtTime), kConfigLogFmtDefaultTime);
    options.level = cfg.get<bool>(QString::fromLatin1(kConfigLogFmtLevel), kConfigLogFmtDefaultLevel);
    options.thread =
        cfg.get<bool>(QString::fromLatin1(kConfigLogFmtThread), kConfigLogFmtDefaultThread);
    options.module =
        cfg.get<bool>(QString::fromLatin1(kConfigLogFmtModule), kConfigLogFmtDefaultModule);
    options.source =
        cfg.get<bool>(QString::fromLatin1(kConfigLogFmtSource), kConfigLogFmtDefaultSource);
    options.func = cfg.get<bool>(QString::fromLatin1(kConfigLogFmtFunc), kConfigLogFmtDefaultFunc);
    options.message =
        cfg.get<bool>(QString::fromLatin1(kConfigLogFmtMessage), kConfigLogFmtDefaultMessage);
    options.colored_level = for_console;
    return options;
}

LogInitOptions BuildCoreOptions(const LoggerInitOptions& init_options) {
    const ConfigManager& cfg = ConfigManager::instance();
    LogInitOptions options;
    options.log_dir = ResolveLogDir(init_options).toStdString();
    options.file_name = ResolveFileName(init_options).toStdString();
    options.pid = static_cast<int>(QCoreApplication::applicationPid());
    options.max_file_size = static_cast<std::size_t>(std::max(
        1, cfg.get<int>(QString::fromLatin1(kConfigLogMaxFileSize),
                        kConfigLogDefaultMaxFileSize)));
    options.max_file_count = static_cast<std::size_t>(std::max(
        1, cfg.get<int>(QString::fromLatin1(kConfigLogMaxFileCount),
                        kConfigLogDefaultMaxFileCount)));
    options.keep_days = std::max(
        0, cfg.get<int>(QString::fromLatin1(kConfigLogKeepDays), kConfigLogDefaultKeepDays));
    options.level = LevelFromString(
        cfg.get<QString>(QString::fromLatin1(kConfigLogLevel),
                         QString::fromLatin1(kConfigLogLevelDefault)));
    options.console_pattern = LoadPatternOptions(true);
    options.file_pattern = LoadPatternOptions(false);
    options.console_sink = init_options.console_sink;
    options.redact = cfg.get<bool>(QString::fromLatin1(kConfigLogRedact), kConfigLogRedactDefault);
    return options;
}

void HandleConfigChanged(const QString& key) {
    if (!s_initialized) {
        return;
    }
    const bool level_changed = key == QLatin1String(kConfigLogLevel);
    const bool format_changed = key.startsWith(QString::fromLatin1(kConfigLogFmtPrefix));
    const bool redact_changed = key == QLatin1String(kConfigLogRedact);
    if (!level_changed && !format_changed && !redact_changed) {
        return;
    }
    const LogInitOptions options = BuildCoreOptions(s_init_options);
    s_current_level = options.level;
    LogCore::ApplyOptions(options);
    if (level_changed) {
        QSDK_LOG_INFO("LOGGER", "日志级别已更新为: {}", LevelToString(options.level).toStdString());
    } else if (redact_changed) {
        if (options.redact) {
            QSDK_LOG_INFO("LOGGER", "日志脱敏已开启");
        } else {
            QSDK_LOG_WARN("LOGGER", "日志脱敏已关闭，仅限排障使用");
        }
    } else {
        QSDK_LOG_INFO("LOGGER", "日志格式已更新 [key={}]", key.toStdString());
    }
}

void QtLogMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message) {
    thread_local bool in_handler = false;
    if (in_handler) {
        return;
    }
    in_handler = true;

    const char* category = context.category;
    if (category == nullptr || category[0] == '\0' || std::strcmp(category, "default") == 0) {
        category = "QT";
    }
    spdlog::logger* logger = LogCore::GetLogger(category);
    if (logger != nullptr) {
        spdlog::level::level_enum level = spdlog::level::info;
        switch (type) {
            case QtDebugMsg:
                level = spdlog::level::debug;
                break;
            case QtInfoMsg:
                level = spdlog::level::info;
                break;
            case QtWarningMsg:
                level = spdlog::level::warn;
                break;
            case QtCriticalMsg:
                level = spdlog::level::err;
                break;
            case QtFatalMsg:
                level = spdlog::level::critical;
                break;
        }
        const std::string text = message.toStdString();
        logger->log(spdlog::source_loc{}, level, "{}", text);
    }

    in_handler = false;

    if (type == QtFatalMsg) {
        const std::string redacted = LogRedactor::RedactWithDefaults(message.toStdString());
        LogCore::WriteEmergencyRecord("qt-fatal", redacted.c_str());
        LogCore::Flush();
        std::abort();
    }
}

}  // namespace

bool Logger::Init(const LoggerInitOptions& options) {
    if (s_initialized) {
        return true;
    }
    s_init_options = options;

    const LogInitOptions core_options = BuildCoreOptions(options);
    s_resolved_log_dir = QString::fromStdString(core_options.log_dir);
    s_current_level = core_options.level;

    s_store = new LogStore(5000);
    s_qt_sink = std::make_shared<QtLogSink>(s_store);
    s_qt_sink->set_level(spdlog::level::debug);

    try {
        LogCore::Init(core_options, {s_qt_sink});
    } catch (const std::exception& e) {
        std::fprintf(stderr, "日志系统初始化失败: %s\n", e.what());
        s_qt_sink.reset();
        delete s_store;
        s_store = nullptr;
        return false;
    }

    s_initialized = true;

    s_config_context = new QObject();
    QObject::connect(&ConfigManager::instance(), &ConfigManager::configChanged,
                     s_config_context, [](const QString& key) { HandleConfigChanged(key); });

    if (options.install_message_handler) {
        InstallMessageHandler();
    }
    if (!core_options.redact) {
        QSDK_LOG_WARN("LOGGER", "日志脱敏已关闭，仅限排障使用");
    }
    return true;
}

void Logger::Shutdown() {
    if (!s_initialized) {
        return;
    }
    UninstallMessageHandler();
    if (s_config_context != nullptr) {
        QObject::disconnect(&ConfigManager::instance(), nullptr, s_config_context, nullptr);
        delete s_config_context;
        s_config_context = nullptr;
    }

    QSDK_LOG_INFO("LOGGER", "日志桥接关闭");
    LogCore::Shutdown();

    // 顺序：核心先放掉 sink 引用，再释放桥侧 sink 与 store
    s_qt_sink.reset();
    delete s_store;
    s_store = nullptr;
    s_initialized = false;
}

void Logger::Flush() {
    LogCore::Flush();
}

void Logger::WriteEmergencyRecord(const char* reason, const char* detail) {
    const std::string redacted =
        detail != nullptr ? LogRedactor::RedactWithDefaults(detail) : std::string();
    LogCore::Flush();
    LogCore::WriteEmergencyRecord(reason, redacted.empty() ? detail : redacted.c_str());
}

void Logger::Log(LogLevel level, const char* module, const QString& message) {
    const char* mod = (module != nullptr && module[0] != '\0') ? module : "QT";
    spdlog::logger* logger = LogCore::GetLogger(mod);
    if (logger == nullptr) {
        return;
    }
    const std::string text = message.toStdString();
    logger->log(spdlog::source_loc{}, ToSpdlogLevel(level), "{}", text);
}

void Logger::SetLevel(LogLevel level) {
    s_current_level = level;
    LogCore::SetAllLevel(level);
}

LogLevel Logger::CurrentLevel() {
    return s_current_level;
}

QString Logger::LogDirectory() {
    if (!s_resolved_log_dir.isEmpty()) {
        return s_resolved_log_dir;
    }
    return ResolveLogDir(LoggerInitOptions{});
}

LogStore* Logger::Store() {
    return s_store;
}

void Logger::InstallMessageHandler() {
    if (s_handler_installed) {
        return;
    }
    s_previous_handler = qInstallMessageHandler(QtLogMessageHandler);
    s_handler_installed = true;
}

void Logger::UninstallMessageHandler() {
    if (!s_handler_installed) {
        return;
    }
    qInstallMessageHandler(s_previous_handler);
    s_previous_handler = nullptr;
    s_handler_installed = false;
}
