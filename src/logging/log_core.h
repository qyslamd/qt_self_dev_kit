#ifndef QWIDGET_NEW_UI_LOGGING_LOG_CORE_H_
#define QWIDGET_NEW_UI_LOGGING_LOG_CORE_H_

#include <string_view>
#include <vector>

#include <spdlog/spdlog.h>

#include "logging/log_types.h"

// 日志核心：不依赖 Qt，只链 spdlog 与标准库。
//
// 与 Qt 有关的三件事都被挡在门外：
//   - 路径：日志目录由调用方算好放进 LogInitOptions
//   - 配置：级别/pattern/脱敏由调用方填好，变更后调 ApplyOptions 整份重放
//   - 界面 sink：通过 extra_sinks 注入，核心只认 spdlog::sink_ptr
class LogCore {
public:
    // extra_sinks 的 pattern 一律按 options.console_pattern 设置。
    static void Init(const LogInitOptions& options,
                     const std::vector<spdlog::sink_ptr>& extra_sinks = {});
    static void Shutdown();
    static bool IsInitialized();

    // 模块名用 string_view，调用点字面量直接传，不产生字符串分配
    static spdlog::logger* GetLogger(std::string_view module);

    static void SetLevel(std::string_view module, LogLevel level);
    static void SetAllLevel(LogLevel level);

    // 配置热更新：级别、两套 pattern、脱敏规则整份重放。
    // 实现必须经 spdlog::set_level 遍历 registry，已存在的模块 logger 才会跟随。
    static void ApplyOptions(const LogInitOptions& options);

    // 尽量把异步队列中的日志刷新到 sink。
    static void Flush();

    // 低层紧急写入：固定栈缓冲 + 已打开 fd，不做堆分配、不取 spdlog 锁，
    // 写入独立的 <file_name>-crash.log，供异常退出/崩溃路径使用。
    static void WriteEmergencyRecord(const char* reason, const char* detail);

    // Init 前退出时把启动缓冲输出到 stderr（不清空缓冲，便于随后 Init 回放）。
    static void DumpBootstrapToStderr();

private:
    static spdlog::logger* GetOrCreateModuleLogger(const std::string& module_name);
    static void ApplyPatternToSinks(const LogInitOptions& options);
    static void ReplayBootstrapLogs();
};

#define QSDK_LOG_DEBUG(module, ...)                                    \
    do {                                                               \
        auto* _l = LogCore::GetLogger(module);                         \
        if (_l) {                                                      \
            _l->log(spdlog::source_loc{__FILE__, __LINE__, ""},        \
                    spdlog::level::debug, __VA_ARGS__);                \
        }                                                              \
    } while (0)

#define QSDK_LOG_INFO(module, ...)                                     \
    do {                                                               \
        auto* _l = LogCore::GetLogger(module);                         \
        if (_l) {                                                      \
            _l->log(spdlog::source_loc{__FILE__, __LINE__, ""},        \
                    spdlog::level::info, __VA_ARGS__);                 \
        }                                                              \
    } while (0)

#define QSDK_LOG_WARN(module, ...)                                     \
    do {                                                               \
        auto* _l = LogCore::GetLogger(module);                         \
        if (_l) {                                                      \
            _l->log(spdlog::source_loc{__FILE__, __LINE__, ""},        \
                    spdlog::level::warn, __VA_ARGS__);                 \
        }                                                              \
    } while (0)

#define QSDK_LOG_ERROR(module, ...)                                    \
    do {                                                               \
        auto* _l = LogCore::GetLogger(module);                         \
        if (_l) {                                                      \
            _l->log(spdlog::source_loc{__FILE__, __LINE__, ""},        \
                    spdlog::level::err, __VA_ARGS__);                  \
        }                                                              \
    } while (0)

#define QSDK_LOG_FATAL(module, ...)                                    \
    do {                                                               \
        auto* _l = LogCore::GetLogger(module);                         \
        if (_l) {                                                      \
            _l->log(spdlog::source_loc{__FILE__, __LINE__, ""},        \
                    spdlog::level::critical, __VA_ARGS__);             \
        }                                                              \
    } while (0)

#endif  // QWIDGET_NEW_UI_LOGGING_LOG_CORE_H_
