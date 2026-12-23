#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>

#include <QCoreApplication>
#include <QDir>
#include <QLoggingCategory>
#include <QStandardPaths>
#include <QString>

#include "config/config_defs.h"
#include "config/config_manager.h"
#include "logging/logger.h"
#include "logging/log_store.h"

Q_LOGGING_CATEGORY(lcBridgeTest, "BRIDGE")

namespace {

namespace fs = std::filesystem;

QCoreApplication& App() {
    static QCoreApplication* app = nullptr;
    if (app == nullptr) {
        QStandardPaths::setTestModeEnabled(true);
        static int argc = 1;
        static char name[] = "log_bridge_test";
        static char* argv[] = {name, nullptr};
        app = new QCoreApplication(argc, argv);
    }
    return *app;
}

QString ConfigPath() {
    static const QString path = []() {
        const fs::path dir = fs::temp_directory_path() / "qsdk_log_bridge_test";
        std::error_code ec;
        fs::remove_all(dir, ec);
        fs::create_directories(dir, ec);
        return QDir(QString::fromStdString(dir.string())).filePath(QStringLiteral("test.ini"));
    }();
    return path;
}

ConfigManager& Cfg() {
    App();
    return ConfigManager::instance(ConfigPath());
}

void ResetConfig() {
    ConfigManager& cfg = Cfg();
    cfg.set<QString>(QString::fromLatin1(kConfigLogLevel),
                     QString::fromLatin1(kConfigLogLevelInfo));
    cfg.set<QString>(QString::fromLatin1(kConfigLogDir), QString());
    cfg.set<bool>(QString::fromLatin1(kConfigLogFmtTime), kConfigLogFmtDefaultTime);
    cfg.set<bool>(QString::fromLatin1(kConfigLogFmtLevel), kConfigLogFmtDefaultLevel);
    cfg.set<bool>(QString::fromLatin1(kConfigLogFmtThread), kConfigLogFmtDefaultThread);
    cfg.set<bool>(QString::fromLatin1(kConfigLogFmtModule), kConfigLogFmtDefaultModule);
    cfg.set<bool>(QString::fromLatin1(kConfigLogFmtSource), kConfigLogFmtDefaultSource);
    cfg.set<bool>(QString::fromLatin1(kConfigLogFmtFunc), kConfigLogFmtDefaultFunc);
    cfg.set<bool>(QString::fromLatin1(kConfigLogFmtMessage), kConfigLogFmtDefaultMessage);
    cfg.set<bool>(QString::fromLatin1(kConfigLogRedact), kConfigLogRedactDefault);
    cfg.sync();
}

fs::path PrepareDir(const std::string& name) {
    const fs::path dir = fs::temp_directory_path() / "qsdk_log_bridge_test" / name;
    std::error_code ec;
    fs::remove_all(dir, ec);
    return dir;
}

std::string ReadFile(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

LoggerInitOptions OptionsFor(const fs::path& dir) {
    LoggerInitOptions options;
    options.log_dir = QString::fromStdString(dir.string());
    options.file_name = QStringLiteral("bridge");
    options.install_message_handler = true;
    options.console_sink = false;
    return options;
}

}  // namespace

TEST(LogBridgeTest, QtHandlerMapsLevelsCategoriesAndStore) {
    Logger::Shutdown();
    ResetConfig();
    const fs::path dir = PrepareDir("handler");
    ASSERT_TRUE(Logger::Init(OptionsFor(dir)));
    ASSERT_NE(nullptr, Logger::Store());

    qInfo().noquote() << QStringLiteral("qt-info-sentinel");
    qWarning().noquote() << QStringLiteral("qt-warn-sentinel password=bridge-secret");
    qCritical().noquote() << QStringLiteral("qt-critical-sentinel");
    qCWarning(lcBridgeTest) << "category-sentinel";

    // 异步 logger 需要等后台线程把消息写进 LogStore
    Logger::Flush();
    QList<LogEntry> snapshot;
    for (int attempt = 0; attempt < 100; ++attempt) {
        snapshot = Logger::Store()->Snapshot();
        bool got_all = false;
        for (const LogEntry& entry : snapshot) {
            if (entry.text.contains(QStringLiteral("category-sentinel")) &&
                entry.text.contains(QStringLiteral("password=***"))) {
                got_all = true;
                break;
            }
        }
        if (got_all) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    ASSERT_FALSE(snapshot.isEmpty());
    bool found_info = false;
    bool found_category = false;
    bool found_redacted = false;
    for (const LogEntry& entry : snapshot) {
        EXPECT_FALSE(entry.text.endsWith(QLatin1Char('\n')));
        if (entry.text.contains(QStringLiteral("qt-info-sentinel"))) {
            found_info = true;
        }
        if (entry.text.contains(QStringLiteral("category-sentinel")) &&
            entry.text.contains(QStringLiteral("BRIDGE"))) {
            found_category = true;
        }
        if (entry.text.contains(QStringLiteral("password=***")) &&
            entry.text.contains(QStringLiteral("bridge-secret")) == false) {
            found_redacted = true;
        }
        EXPECT_FALSE(entry.text.contains(QStringLiteral("bridge-secret")));
    }
    EXPECT_TRUE(found_info);
    EXPECT_TRUE(found_category);
    EXPECT_TRUE(found_redacted);

    Logger::Flush();
    Logger::Shutdown();

    const std::string content = ReadFile(dir / "bridge.log");
    EXPECT_NE(std::string::npos, content.find("qt-info-sentinel")) << content;
    EXPECT_NE(std::string::npos, content.find("qt-warn-sentinel")) << content;
    EXPECT_NE(std::string::npos, content.find("qt-critical-sentinel")) << content;
    EXPECT_NE(std::string::npos, content.find("[BRIDGE] category-sentinel")) << content;
    EXPECT_EQ(std::string::npos, content.find("bridge-secret")) << content;
}

TEST(LogBridgeTest, ConfigHotUpdateAndDirectoryOverride) {
    Logger::Shutdown();
    ResetConfig();
    const fs::path dir = PrepareDir("config_dir");
    Cfg().set<QString>(QString::fromLatin1(kConfigLogDir),
                       QString::fromStdString(dir.string()));

    LoggerInitOptions options;
    options.log_dir = QString();
    options.file_name = QStringLiteral("config_bridge");
    options.install_message_handler = false;
    options.console_sink = false;
    ASSERT_TRUE(Logger::Init(options));
    EXPECT_EQ(QDir::cleanPath(QString::fromStdString(dir.string())),
              QDir::cleanPath(Logger::LogDirectory()));

    Logger::Log(LogLevel::kInfo, "TEST", QStringLiteral("before-level-change"));
    Cfg().set<QString>(QString::fromLatin1(kConfigLogLevel),
                       QString::fromLatin1(kConfigLogLevelWarn));
    Logger::Log(LogLevel::kInfo, "TEST", QStringLiteral("dropped-info"));
    Logger::Log(LogLevel::kWarn, "TEST", QStringLiteral("kept-warn"));

    Cfg().set<bool>(QString::fromLatin1(kConfigLogFmtTime), false);
    Logger::Log(LogLevel::kWarn, "TEST", QStringLiteral("no-time-warn"));

    Logger::Flush();
    Logger::Shutdown();

    const std::string content = ReadFile(dir / "config_bridge.log");
    EXPECT_NE(std::string::npos, content.find("before-level-change")) << content;
    EXPECT_EQ(std::string::npos, content.find("dropped-info")) << content;
    EXPECT_NE(std::string::npos, content.find("kept-warn")) << content;
    EXPECT_NE(std::string::npos, content.find("[warning] [TEST] no-time-warn")) << content;
}

TEST(LogBridgeTest, RedactOptionCanBeDisabledByConfig) {
    Logger::Shutdown();
    ResetConfig();
    const fs::path dir = PrepareDir("redact_off");
    Cfg().set<bool>(QString::fromLatin1(kConfigLogRedact), false);

    LoggerInitOptions options = OptionsFor(dir);
    options.install_message_handler = false;
    ASSERT_TRUE(Logger::Init(options));
    Logger::Log(LogLevel::kInfo, "TEST", QStringLiteral("password=plain-secret"));
    Logger::Flush();
    Logger::Shutdown();

    const std::string content = ReadFile(dir / "bridge.log");
    EXPECT_NE(std::string::npos, content.find("plain-secret")) << content;
    EXPECT_NE(std::string::npos, content.find("日志脱敏已关闭")) << content;
}

TEST(LogBridgeTest, EmergencyRecordIsRedactedAndWritten) {
    Logger::Shutdown();
    ResetConfig();
    const fs::path dir = PrepareDir("emergency");
    LoggerInitOptions options = OptionsFor(dir);
    options.install_message_handler = false;
    ASSERT_TRUE(Logger::Init(options));
    Logger::WriteEmergencyRecord("unit-emergency", "detail password=emergency-secret");
    Logger::Shutdown();

    const std::string content = ReadFile(dir / "bridge-crash.log");
    EXPECT_NE(std::string::npos, content.find("unit-emergency")) << content;
    EXPECT_EQ(std::string::npos, content.find("emergency-secret")) << content;
}

TEST(LogStoreTest, SnapshotKeepsCapacityAndSignalsAppend) {
    LogStore store(2);
    int signal_count = 0;
    quint64 last_sequence = 0;
    QObject::connect(&store, &LogStore::entryAppended,
                     [&](int, const QString&, const QString&, quint64 sequence) {
                         ++signal_count;
                         last_sequence = sequence;
                     });

    store.Push(1, QStringLiteral("TEST"), QStringLiteral("one"));
    store.Push(2, QStringLiteral("TEST"), QStringLiteral("two"));
    store.Push(3, QStringLiteral("TEST"), QStringLiteral("three"));

    EXPECT_EQ(3, signal_count);
    EXPECT_EQ(3u, last_sequence);
    EXPECT_EQ(3u, store.LastSequence());

    const QList<LogEntry> snapshot = store.Snapshot();
    ASSERT_EQ(2, snapshot.size());
    EXPECT_EQ(QStringLiteral("two"), snapshot.at(0).text);
    EXPECT_EQ(QStringLiteral("three"), snapshot.at(1).text);
    EXPECT_EQ(2u, snapshot.at(0).sequence);
    EXPECT_EQ(3u, snapshot.at(1).sequence);
}
