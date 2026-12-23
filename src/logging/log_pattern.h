#ifndef QWIDGET_NEW_UI_LOGGING_LOG_PATTERN_H_
#define QWIDGET_NEW_UI_LOGGING_LOG_PATTERN_H_

#include <string>

#include "logging/log_types.h"

// 按开关拼出 spdlog 的 pattern 字符串。只做“怎么拼”，开关来源在 Qt 桥。
std::string BuildLogPattern(const LogPatternOptions& options);

#endif  // QWIDGET_NEW_UI_LOGGING_LOG_PATTERN_H_
