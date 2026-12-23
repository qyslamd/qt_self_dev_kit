#ifndef QWIDGET_NEW_UI_LOGGING_LOG_TYPES_H_
#define QWIDGET_NEW_UI_LOGGING_LOG_TYPES_H_

#include <cstddef>
#include <string>
#include <vector>

#include "logging/log_level.h"

// 日志核心的公共类型：只依赖 std 与 spdlog，不依赖 Qt。
// 日志目录、应用名、进程号由调用方算好传入，核心不做平台路径推导。

// 日志 pattern 的字段开关，每项独立控制一段是否输出。
struct LogPatternOptions {
    bool time = true;
    bool level = true;
    bool thread = false;
    bool module = true;
    bool source = false;  // 源文件:行号（%s:%#）
    bool func = false;    // 函数名（%!）
    bool message = true;

    // 控制台与界面 sink 用彩色级别（%^%l%$），文件 sink 用 %l
    bool colored_level = false;
};

struct LogInitOptions {
    std::string log_dir;
    std::string file_name;  // 不含扩展名，一般是 applicationName
    // 主日志文件被别的实例占用时，退到 <file_name>-<pid>.log
    int pid = 0;
    std::size_t max_file_size = 10 * 1024 * 1024;
    std::size_t max_file_count = 20;
    int keep_days = 7;  // 启动时清掉更早的当前应用 *.log
    LogLevel level = LogLevel::kInfo;

    // 控制台/界面 sink 与文件 sink 各一套 pattern（差别在是否着色）
    LogPatternOptions console_pattern;
    LogPatternOptions file_pattern;

    // 控制台 sink：默认关闭，桥按构建类型/配置打开
    bool console_sink = false;

    // 敏感信息脱敏：默认开启；extra_patterns 匹配到的整段替换为 ***
    bool redact = true;
    std::vector<std::string> redact_extra_patterns;
};

#endif  // QWIDGET_NEW_UI_LOGGING_LOG_TYPES_H_
