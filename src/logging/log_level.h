#ifndef QWIDGET_NEW_UI_LOGGING_LOG_LEVEL_H_
#define QWIDGET_NEW_UI_LOGGING_LOG_LEVEL_H_

// 日志级别：核心与公开门面共用，不依赖 Qt 或 spdlog
enum class LogLevel {
    kDebug = 0,
    kInfo = 1,
    kWarn = 2,
    kError = 3,
    kFatal = 4,
};

#endif  // QWIDGET_NEW_UI_LOGGING_LOG_LEVEL_H_
