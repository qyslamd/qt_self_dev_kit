#ifndef QWIDGET_NEW_UI_LOGGING_LOG_REDACTOR_H_
#define QWIDGET_NEW_UI_LOGGING_LOG_REDACTOR_H_

#include <mutex>
#include <regex>
#include <string>
#include <string_view>
#include <vector>

// 敏感信息脱敏：在日志进入任何 sink 前统一处理。
// 默认识别常见凭据形态并把值替换为 ***，保留键名与分隔符。
class LogRedactor {
public:
    explicit LogRedactor(bool enabled = true,
                         const std::vector<std::string>& extra_patterns = {});

    void Configure(bool enabled, const std::vector<std::string>& extra_patterns = {});
    bool enabled() const;

    std::string Redact(std::string_view text) const;

    // 启动期缓冲（Init 前）还没有配置，使用默认开启的内置规则。
    static std::string RedactWithDefaults(std::string_view text);

private:
    struct Rule {
        std::regex regex;
        std::string replacement;
    };

    mutable std::mutex mutex_;
    bool enabled_ = true;
    std::vector<std::regex> extra_patterns_;
};

#endif  // QWIDGET_NEW_UI_LOGGING_LOG_REDACTOR_H_
