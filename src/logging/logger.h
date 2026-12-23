#ifndef QWIDGET_NEW_UI_LOGGING_LOGGER_H_
#define QWIDGET_NEW_UI_LOGGING_LOGGER_H_

#include "logging/log_level.h"
#include "logging/log_store.h"
#include "qt_self_dev_kit_export.h"

#include <QString>

// Qt 侧日志初始化参数。公开类型使用全局命名，与 ConfigManager / MainWindowBase 一致。
struct LoggerInitOptions {
    // 空则读配置 log/dir，仍为空则用 QStandardPaths::AppLocalDataLocation/logs
    QString log_dir;
    // 空则用 QCoreApplication::applicationName()
    QString file_name;
    bool install_message_handler = true;
#ifndef NDEBUG
    bool console_sink = true;
#else
    bool console_sink = false;
#endif
};

// Qt 侧日志门面：路径计算、配置接入、qInstallMessageHandler、历史存储。
// 核心级别/格式/滚动/脱敏在 Qt-free 的 LogCore 中；这里不依赖任何窗口或页面。
class QT_SELF_DEV_KIT_API Logger {
public:
    static bool Init(const LoggerInitOptions& options = LoggerInitOptions{});
    static void Shutdown();
    static void Flush();
    static void WriteEmergencyRecord(const char* reason, const char* detail);

    // 直接按模块写一条日志；应用侧也可以继续用 Qt 日志分类（qInfo/qWarning 等）。
    static void Log(LogLevel level, const char* module, const QString& message);

    static void SetLevel(LogLevel level);
    static LogLevel CurrentLevel();
    static QString LogDirectory();
    static LogStore* Store();

    // 保存并恢复原 Qt message handler；Init 会在未安装时自动调用。
    static void InstallMessageHandler();
    static void UninstallMessageHandler();
};

#endif  // QWIDGET_NEW_UI_LOGGING_LOGGER_H_
