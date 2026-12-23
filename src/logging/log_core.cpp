#include "logging/log_core.h"

#include <spdlog/async.h>
#include <spdlog/sinks/base_sink.h>
#include <spdlog/sinks/null_sink.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

#include <chrono>
#include <cstdio>
#include <ctime>
#include <exception>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "logging/log_pattern.h"
#include "logging/log_redactor.h"

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace {

bool g_initialized = false;
std::mutex g_mutex;
std::mutex g_config_mutex;
// 模块名用 string_view 查：C++17 无序容器不支持异构查找，这里用透明比较器
std::map<std::string, spdlog::logger*, std::less<>> g_module_loggers;
spdlog::sink_ptr g_console_sink;
spdlog::sink_ptr g_file_sink;
std::vector<spdlog::sink_ptr> g_extra_sinks;
std::shared_ptr<LogRedactor> g_redactor;

// 紧急文件：固定路径与低层 fd，供异常退出路径写入
std::string g_emergency_path;
int g_emergency_fd = -1;
int g_emergency_pid = 0;

constexpr const char* kPreRegisterModules[] = {
    "APP", "CONFIG", "FUNQ", "LOGGER", "MAIN", "MARKDOWN",
    "QT", "THEME", "TOUR", "UI",
};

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

void CloseEmergencyFd() {
    if (g_emergency_fd >= 0) {
#ifdef _WIN32
        _close(g_emergency_fd);
#else
        ::close(g_emergency_fd);
#endif
        g_emergency_fd = -1;
    }
}

int OpenEmergencyFd() {
    if (g_emergency_path.empty()) {
        return -1;
    }
#ifdef _WIN32
    return _open(g_emergency_path.c_str(),
                 _O_WRONLY | _O_CREAT | _O_APPEND | _O_BINARY,
                 _S_IREAD | _S_IWRITE);
#else
    return ::open(g_emergency_path.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
#endif
}

// 把日志 sink 包一层脱敏：所有 sink 在格式化前拿到同一份已脱敏 payload。
// 继承 base_sink 后 log()/flush()/set_pattern() 的串行化由 spdlog 负责，
// 我们把 pattern/formatter 转发给内部真实 sink。
class RedactingSink : public spdlog::sinks::base_sink<std::mutex> {
public:
    RedactingSink(spdlog::sink_ptr inner, std::shared_ptr<LogRedactor> redactor)
        : inner_(std::move(inner)), redactor_(std::move(redactor)) {
        set_level(spdlog::level::debug);
        if (inner_) {
            inner_->set_level(spdlog::level::debug);
        }
    }

protected:
    void sink_it_(const spdlog::details::log_msg& msg) override {
        if (!inner_) {
            return;
        }
        std::string redacted;
        const std::string_view payload(msg.payload.data(), msg.payload.size());
        if (redactor_) {
            redacted = redactor_->Redact(payload);
        } else {
            redacted.assign(payload);
        }
        spdlog::details::log_msg out(msg);
        out.payload = spdlog::string_view_t(redacted.data(), redacted.size());
        out.color_range_start = 0;
        out.color_range_end = 0;
        inner_->log(out);
    }

    void flush_() override {
        if (inner_) {
            inner_->flush();
        }
    }

    void set_pattern_(const std::string& pattern) override {
        if (inner_) {
            inner_->set_pattern(pattern);
        }
    }

    void set_formatter_(std::unique_ptr<spdlog::formatter> sink_formatter) override {
        if (inner_) {
            inner_->set_formatter(std::move(sink_formatter));
        }
    }

private:
    spdlog::sink_ptr inner_;
    std::shared_ptr<LogRedactor> redactor_;
};

// 清掉 keep_days 天之前的当前应用日志（只删 <file_name>*.log，不误删别的程序）
void RemoveExpiredLogs(const std::string& log_dir, int keep_days, const std::string& file_name) {
    if (keep_days <= 0 || log_dir.empty()) {
        return;
    }
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::file_time_type now = fs::file_time_type::clock::now();
    for (fs::directory_iterator it(log_dir, ec), end; !ec && it != end; it.increment(ec)) {
        const fs::directory_entry& entry = *it;
        std::error_code type_ec;
        if (!entry.is_regular_file(type_ec) || type_ec) {
            continue;
        }
        if (entry.path().extension() != ".log") {
            continue;
        }
        if (!file_name.empty()) {
            const std::string name = entry.path().filename().string();
            if (name.rfind(file_name, 0) != 0) {
                continue;
            }
        }
        std::error_code time_ec;
        const fs::file_time_type mtime = fs::last_write_time(entry.path(), time_ec);
        if (time_ec) {
            continue;
        }
        const auto age_hours =
            std::chrono::duration_cast<std::chrono::hours>(now - mtime).count();
        if (age_hours / 24 > keep_days) {
            std::error_code remove_ec;
            fs::remove(entry.path(), remove_ec);
        }
    }
}

// Init() 之前打的日志先收在这里；Init 结束后按原级别与时间戳回放。
class BootstrapLog : public spdlog::sinks::base_sink<std::mutex> {
public:
    struct Record {
        std::string module;
        spdlog::level::level_enum level = spdlog::level::info;
        spdlog::log_clock::time_point time;
        std::string text;
    };

    std::vector<Record> Drain(std::size_t* dropped = nullptr) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<Record> out;
        out.swap(records_);
        if (dropped != nullptr) {
            *dropped = dropped_;
        }
        dropped_ = 0;
        return out;
    }

    std::vector<Record> Snapshot() {
        std::lock_guard<std::mutex> lock(mutex_);
        return records_;
    }

protected:
    void sink_it_(const spdlog::details::log_msg& msg) override {
        // 启动期配置还没读，使用默认开启的内置脱敏规则
        if (records_.size() >= kMaxRecords) {
            ++dropped_;
            return;
        }
        Record record;
        record.module.assign(msg.logger_name.data(), msg.logger_name.size());
        record.level = msg.level;
        record.time = msg.time;
        record.text = LogRedactor::RedactWithDefaults(
            std::string_view(msg.payload.data(), msg.payload.size()));
        records_.push_back(std::move(record));
    }

    void flush_() override {}

private:
    static constexpr std::size_t kMaxRecords = 1024;
    std::vector<Record> records_;
    std::size_t dropped_ = 0;
};

std::shared_ptr<BootstrapLog> BootstrapSink() {
    static std::shared_ptr<BootstrapLog> sink = std::make_shared<BootstrapLog>();
    return sink;
}

std::shared_ptr<spdlog::logger> MakeBootstrapLogger(const std::string& module) {
    auto logger = std::make_shared<spdlog::logger>(module, BootstrapSink());
    // 先全收下来，回放时由真正的 logger 按配置级别过滤
    logger->set_level(spdlog::level::trace);
    return logger;
}

spdlog::logger* GetBootstrapLogger(std::string_view module) {
    static std::mutex mutex;
    static std::map<std::string, std::shared_ptr<spdlog::logger>, std::less<>> loggers;
    std::lock_guard<std::mutex> lock(mutex);
    auto it = loggers.find(module);
    if (it != loggers.end()) {
        return it->second.get();
    }
    auto logger = MakeBootstrapLogger(std::string(module));
    spdlog::logger* raw = logger.get();
    loggers.emplace(std::string(module), std::move(logger));
    return raw;
}

}  // namespace

bool LogCore::IsInitialized() {
    return g_initialized;
}

void LogCore::ApplyPatternToSinks(const LogInitOptions& options) {
    const std::string console_pattern = BuildLogPattern(options.console_pattern);
    const std::string file_pattern = BuildLogPattern(options.file_pattern);

    if (g_console_sink) {
        g_console_sink->set_pattern(console_pattern);
    }
    for (const spdlog::sink_ptr& sink : g_extra_sinks) {
        sink->set_pattern(console_pattern);
    }
    if (g_file_sink) {
        g_file_sink->set_pattern(file_pattern);
    }
}

void LogCore::Init(const LogInitOptions& options, const std::vector<spdlog::sink_ptr>& extra_sinks) {
    if (g_initialized) {
        return;
    }

    // 核心负责建日志目录：rotating_file_sink 自己不建目录
    std::error_code ec;
    std::filesystem::create_directories(options.log_dir, ec);

    const std::string file_name =
        options.file_name.empty() ? std::string("app") : options.file_name;
    RemoveExpiredLogs(options.log_dir, options.keep_days, file_name);

    const std::size_t max_file_size =
        options.max_file_size > 0 ? options.max_file_size : 10 * 1024 * 1024;
    const std::size_t max_file_count = options.max_file_count > 0 ? options.max_file_count : 20;

    {
        std::lock_guard<std::mutex> lock(g_config_mutex);
        g_redactor = std::make_shared<LogRedactor>(options.redact, options.redact_extra_patterns);
    }

    // 紧急文件路径与句柄：崩溃路径不分配内存，直接写这个 fd
    g_emergency_path = options.log_dir + "/" + file_name + "-crash.log";
    g_emergency_pid = options.pid;
    CloseEmergencyFd();
    g_emergency_fd = OpenEmergencyFd();

    spdlog::init_thread_pool(8192, 1);

    std::vector<spdlog::sink_ptr> sinks;

    if (options.console_sink) {
        auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        console_sink->set_level(spdlog::level::debug);
        g_console_sink = std::make_shared<RedactingSink>(console_sink, g_redactor);
        sinks.push_back(g_console_sink);
    }

    // 滚动文件 sink；文件被占用时退到 pid 文件，再失败降级无文件，绝不抛出主流程
    const std::vector<std::string> candidates = {
        options.log_dir + "/" + file_name + ".log",
        options.log_dir + "/" + file_name + "-" + std::to_string(options.pid) + ".log",
    };
    for (const std::string& candidate : candidates) {
        try {
            auto raw = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
                candidate, max_file_size, max_file_count, true);
            raw->set_level(spdlog::level::debug);
            g_file_sink = std::make_shared<RedactingSink>(raw, g_redactor);
            sinks.push_back(g_file_sink);
            break;
        } catch (const std::exception& e) {
            // 此刻日志系统还没起来，只能直接写 stderr
            std::fprintf(stderr, "日志文件不可用（%s）：%s\n", e.what(), candidate.c_str());
        }
    }

    for (const spdlog::sink_ptr& sink : extra_sinks) {
        if (!sink) {
            continue;
        }
        sink->set_level(spdlog::level::debug);
        auto wrapped = std::make_shared<RedactingSink>(sink, g_redactor);
        g_extra_sinks.push_back(wrapped);
        sinks.push_back(wrapped);
    }

    if (sinks.empty()) {
        sinks.push_back(std::make_shared<spdlog::sinks::null_sink_mt>());
    }

    ApplyPatternToSinks(options);

    auto default_logger = std::make_shared<spdlog::async_logger>(
        "default", sinks.begin(), sinks.end(), spdlog::thread_pool(),
        spdlog::async_overflow_policy::block);
    default_logger->flush_on(spdlog::level::err);
    spdlog::register_logger(default_logger);
    spdlog::set_default_logger(default_logger);

    spdlog::set_level(ToSpdlogLevel(options.level));
    spdlog::flush_every(std::chrono::seconds(1));

    g_initialized = true;

    {
        std::lock_guard<std::mutex> lock(g_mutex);
        for (const char* name : kPreRegisterModules) {
            GetOrCreateModuleLogger(name);
        }
    }

    ReplayBootstrapLogs();

    QSDK_LOG_INFO("LOGGER", "日志系统初始化完成，日志目录: {}", options.log_dir);
}

void LogCore::ReplayBootstrapLogs() {
    std::size_t dropped = 0;
    const std::vector<BootstrapLog::Record> records = BootstrapSink()->Drain(&dropped);
    if (records.empty() && dropped == 0) {
        return;
    }

    for (const BootstrapLog::Record& record : records) {
        spdlog::logger* logger = GetLogger(record.module);
        if (logger == nullptr) {
            continue;
        }
        // 保留原始时间戳，并标出这是启动期缓冲回放的行
        std::string text = "[启动期] ";
        text += record.text;
        logger->log(record.time, spdlog::source_loc{},
                    record.level,
                    spdlog::string_view_t(text.data(), text.size()));
    }
    if (dropped > 0) {
        QSDK_LOG_WARN("LOGGER", "启动期日志超过上限，丢弃 {} 条", dropped);
    }
}

void LogCore::Shutdown() {
    if (!g_initialized) {
        return;
    }
    QSDK_LOG_INFO("LOGGER", "日志系统关闭");
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_module_loggers.clear();
        g_initialized = false;
    }
    spdlog::shutdown();
    CloseEmergencyFd();
    g_console_sink.reset();
    g_file_sink.reset();
    g_extra_sinks.clear();
    {
        std::lock_guard<std::mutex> lock(g_config_mutex);
        g_redactor.reset();
    }
}

void LogCore::SetLevel(std::string_view module, LogLevel level) {
    if (!g_initialized) {
        return;
    }
    std::lock_guard<std::mutex> lock(g_mutex);
    const auto it = g_module_loggers.find(module);
    if (it != g_module_loggers.end()) {
        it->second->set_level(ToSpdlogLevel(level));
    }
}

void LogCore::SetAllLevel(LogLevel level) {
    if (!g_initialized) {
        return;
    }
    spdlog::set_level(ToSpdlogLevel(level));
    std::lock_guard<std::mutex> lock(g_mutex);
    for (auto& pair : g_module_loggers) {
        pair.second->set_level(ToSpdlogLevel(level));
    }
}

void LogCore::ApplyOptions(const LogInitOptions& options) {
    if (!g_initialized) {
        return;
    }
    std::lock_guard<std::mutex> lock(g_config_mutex);
    if (g_redactor) {
        g_redactor->Configure(options.redact, options.redact_extra_patterns);
    }
    spdlog::set_level(ToSpdlogLevel(options.level));
    ApplyPatternToSinks(options);
    std::lock_guard<std::mutex> module_lock(g_mutex);
    for (auto& pair : g_module_loggers) {
        pair.second->set_level(ToSpdlogLevel(options.level));
    }
}

void LogCore::Flush() {
    if (!g_initialized) {
        return;
    }
    auto logger = spdlog::default_logger();
    if (logger) {
        logger->flush();
    }
}

void LogCore::WriteEmergencyRecord(const char* reason, const char* detail) {
    if (g_emergency_path.empty()) {
        return;
    }
    if (g_emergency_fd < 0) {
        g_emergency_fd = OpenEmergencyFd();
    }
    if (g_emergency_fd < 0) {
        return;
    }

    char timestamp[32];
    const std::time_t now = std::time(nullptr);
    std::tm tm_buf{};
#ifdef _WIN32
    localtime_s(&tm_buf, &now);
#else
    localtime_r(&now, &tm_buf);
#endif
    if (std::strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", &tm_buf) == 0) {
        timestamp[0] = '\0';
    }

    char buffer[1024];
    const int len = std::snprintf(buffer, sizeof(buffer), "[%s] [pid=%d] [%s] %s\n",
                                  timestamp, g_emergency_pid,
                                  reason != nullptr ? reason : "crash",
                                  detail != nullptr ? detail : "");
    if (len <= 0) {
        return;
    }
    const std::size_t write_len =
        static_cast<std::size_t>(len) < sizeof(buffer) ? static_cast<std::size_t>(len)
                                                       : sizeof(buffer) - 1;
#ifdef _WIN32
    const int written = _write(g_emergency_fd, buffer, static_cast<unsigned int>(write_len));
    if (written > 0) {
        _commit(g_emergency_fd);
    }
#else
    const ssize_t written = ::write(g_emergency_fd, buffer, write_len);
    (void)written;
#endif
}

void LogCore::DumpBootstrapToStderr() {
    const std::vector<BootstrapLog::Record> records = BootstrapSink()->Snapshot();
    for (const BootstrapLog::Record& record : records) {
        const auto level_name = spdlog::level::to_string_view(record.level);
        std::fprintf(stderr, "[启动期] [%.*s] [%s] %s\n",
                     static_cast<int>(level_name.size()), level_name.data(),
                     record.module.c_str(), record.text.c_str());
    }
}

spdlog::logger* LogCore::GetOrCreateModuleLogger(const std::string& module_name) {
    const auto it = g_module_loggers.find(module_name);
    if (it != g_module_loggers.end()) {
        return it->second;
    }

    auto default_logger = spdlog::default_logger();
    if (!default_logger) {
        return nullptr;
    }

    if (module_name.empty()) {
        return default_logger.get();
    }
    // 与 spdlog 内建 logger（如 default）撞名时复用，绝不先 drop 再注册
    if (auto existing = spdlog::get(module_name)) {
        auto* existing_ptr = existing.get();
        g_module_loggers[module_name] = existing_ptr;
        return existing_ptr;
    }

    auto module_logger = std::make_shared<spdlog::async_logger>(
        module_name, default_logger->sinks().begin(), default_logger->sinks().end(),
        spdlog::thread_pool(), spdlog::async_overflow_policy::block);
    module_logger->set_level(default_logger->level());
    module_logger->flush_on(spdlog::level::err);

    spdlog::register_logger(module_logger);
    auto* raw_ptr = module_logger.get();
    g_module_loggers[module_name] = raw_ptr;
    return raw_ptr;
}

spdlog::logger* LogCore::GetLogger(std::string_view module) {
    if (!g_initialized) {
        return GetBootstrapLogger(module);
    }
    std::lock_guard<std::mutex> lock(g_mutex);
    const auto it = g_module_loggers.find(module);
    if (it != g_module_loggers.end()) {
        return it->second;
    }
    return GetOrCreateModuleLogger(std::string(module));
}
