#include "logging/log_redactor.h"

#include <array>
#include <cctype>
#include <utility>

namespace {

// 常见敏感键，按大小写不敏感匹配；authorization 单独处理 Bearer/Basic
constexpr const char* kCredentialKeys =
    "password|passwd|pwd|secret|token|access_token|refresh_token|"
    "api[_-]?key|apikey|cookie|session(?:_id)?";

constexpr const char* kCliKeys = "password|passwd|pwd|secret|token|api[_-]?key";

std::regex MakeRegex(const std::string& pattern) {
    return std::regex(pattern, std::regex::ECMAScript | std::regex::icase);
}

std::vector<std::pair<std::regex, std::string>> BuildBuiltinRules() {
    std::vector<std::pair<std::regex, std::string>> rules;

    // URL 中的 user:password@host
    rules.emplace_back(
        MakeRegex("(\\b[a-zA-Z][a-zA-Z0-9+.-]*://[^/\\s:@]+:)([^/\\s@]+)(@)"),
        "$1***$3");

    // JSON 里的带引号键：保留键名和引号
    rules.emplace_back(
        std::regex(std::string("(\"(") + kCredentialKeys + "|authorization)\"\\s*:\\s*\")([^\"]*)(\")",
                   std::regex::ECMAScript | std::regex::icase),
        "$1***$4");

    // Authorization / Basic / Bearer
    rules.emplace_back(
        MakeRegex("(\\bauthorization\\b\\s*[:=]\\s*)(?:\"[^\"]*\"|'[^']*'|[^\\r\\n,;&]+)"),
        "$1***");
    rules.emplace_back(
        MakeRegex("(\\bBearer\\s+)([A-Za-z0-9._~+/=-]+)"),
        "$1***");
    rules.emplace_back(
        MakeRegex("(\\bBasic\\s+)([A-Za-z0-9+/=]{8,})"),
        "$1***");

    // 普通 key=value（双引号、单引号、裸值分开处理以保留引号）
    rules.emplace_back(
        std::regex(std::string("(\\b(") + kCredentialKeys +
                       ")\\b\\s*[:=]\\s*\")([^\"]*)(\")",
                   std::regex::ECMAScript | std::regex::icase),
        "$1***$4");
    rules.emplace_back(
        std::regex(std::string("(\\b(") + kCredentialKeys +
                       ")\\b\\s*[:=]\\s*')([^']*)(')",
                   std::regex::ECMAScript | std::regex::icase),
        "$1***$4");
    rules.emplace_back(
        std::regex(std::string("(\\b(") + kCredentialKeys + ")\\b\\s*[:=]\\s*)([^\\s,;&]+)",
                   std::regex::ECMAScript | std::regex::icase),
        "$1***");

    // 命令行：--password xxx / --token=xxx（引号值优先于裸值）
    rules.emplace_back(
        MakeRegex("((?:^|\\s)--(?:" + std::string(kCliKeys) +
                  ")(?:\\s+|=))(\"[^\"]*\"|'[^']*'|[^\\s]+)"),
        "$1***");

    return rules;
}

const std::vector<std::pair<std::regex, std::string>>& BuiltinRules() {
    static const std::vector<std::pair<std::regex, std::string>> rules = BuildBuiltinRules();
    return rules;
}

bool HasRedactionCandidate(std::string_view text) {
    // 快速路径：绝大多数日志没有敏感形态，避免每条日志跑多趟正则
    static constexpr std::array<const char*, 11> kNeedles = {
        "password", "passwd", "pwd", "secret", "token",
        "api",      "authorization", "cookie", "session", "bearer", "basic",
    };
    std::string lower;
    lower.reserve(text.size());
    for (char ch : text) {
        lower.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
    for (const char* needle : kNeedles) {
        if (lower.find(needle) != std::string::npos) {
            return true;
        }
    }
    return lower.find("://") != std::string::npos || lower.find("--") != std::string::npos;
}

std::string RedactBuiltin(std::string_view text) {
    if (text.empty()) {
        return std::string();
    }
    if (!HasRedactionCandidate(text)) {
        return std::string(text);
    }
    std::string result(text);
    for (const auto& rule : BuiltinRules()) {
        result = std::regex_replace(result, rule.first, rule.second);
    }
    return result;
}

}  // namespace

LogRedactor::LogRedactor(bool enabled, const std::vector<std::string>& extra_patterns) {
    Configure(enabled, extra_patterns);
}

void LogRedactor::Configure(bool enabled, const std::vector<std::string>& extra_patterns) {
    std::vector<std::regex> compiled;
    compiled.reserve(extra_patterns.size());
    for (const std::string& pattern : extra_patterns) {
        if (pattern.empty()) {
            continue;
        }
        try {
            compiled.emplace_back(pattern, std::regex::ECMAScript);
        } catch (const std::regex_error&) {
            // 非法自定义规则忽略，不影响启动与内置脱敏
        }
    }
    std::lock_guard<std::mutex> lock(mutex_);
    enabled_ = enabled;
    extra_patterns_ = std::move(compiled);
}

bool LogRedactor::enabled() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return enabled_;
}

std::string LogRedactor::Redact(std::string_view text) const {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!enabled_) {
            return std::string(text);
        }
    }
    std::string result = RedactBuiltin(text);
    std::vector<std::regex> extra;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        extra = extra_patterns_;
    }
    for (const std::regex& re : extra) {
        result = std::regex_replace(result, re, "***");
    }
    return result;
}

std::string LogRedactor::RedactWithDefaults(std::string_view text) {
    return RedactBuiltin(text);
}
