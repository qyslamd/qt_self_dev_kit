#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include "logging/log_core.h"
#include "logging/log_redactor.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

namespace fs = std::filesystem;

fs::path PrepareLogDir(const std::string& name) {
    const fs::path dir = fs::temp_directory_path() / "qsdk_log_core_test" / name;
    std::error_code ec;
    fs::remove_all(dir, ec);
    return dir;
}

std::string ReadFile(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

LogInitOptions MakeOptions(const fs::path& log_dir, const std::string& file_name) {
    LogInitOptions options;
    options.log_dir = log_dir.string();
    options.file_name = file_name;
    options.pid = 4242;
    options.level = LogLevel::kDebug;
    options.keep_days = 7;
    return options;
}

}  // namespace

TEST(LogCoreTest, WorksWithoutQtAndReplaysBootstrap) {
    LogCore::Shutdown();
    const fs::path log_dir = PrepareLogDir("bootstrap");
    ASSERT_FALSE(fs::exists(log_dir));

    // Init 前这条走启动期缓冲，且经过默认脱敏
    QSDK_LOG_INFO("MAIN", "pre-init-sentinel password=bootstrap-secret");

    LogInitOptions options = MakeOptions(log_dir, "log_core_test");
    options.level = LogLevel::kInfo;
    LogCore::Init(options);

    QSDK_LOG_INFO("MAIN", "post-init-sentinel");
    QSDK_LOG_INFO("MAIN", "before-quiet-sentinel");

    LogInitOptions quiet = options;
    quiet.level = LogLevel::kError;
    LogCore::ApplyOptions(quiet);
    QSDK_LOG_WARN("MAIN", "filtered-warn-sentinel");
    QSDK_LOG_ERROR("MAIN", "kept-error-sentinel");

    LogCore::Shutdown();

    const fs::path file = log_dir / "log_core_test.log";
    ASSERT_TRUE(fs::exists(file)) << "日志目录没建起来，或文件没落盘";
    const std::string content = ReadFile(file);

    EXPECT_NE(std::string::npos, content.find("post-init-sentinel")) << content;
    EXPECT_NE(std::string::npos, content.find("pre-init-sentinel")) << content;
    EXPECT_NE(std::string::npos, content.find("[启动期]")) << content;
    EXPECT_EQ(std::string::npos, content.find("bootstrap-secret")) << content;
    EXPECT_NE(std::string::npos, content.find("password=***")) << content;

    EXPECT_NE(std::string::npos, content.find("before-quiet-sentinel")) << content;
    EXPECT_EQ(std::string::npos, content.find("filtered-warn-sentinel")) << content;
    EXPECT_NE(std::string::npos, content.find("kept-error-sentinel")) << content;
}

TEST(LogCoreTest, KeepsLoggingAfterDefaultNameCollision) {
    LogCore::Shutdown();
    const fs::path log_dir = PrepareLogDir("collision");
    LogInitOptions options = MakeOptions(log_dir, "collision");
    LogCore::Init(options);

    QSDK_LOG_INFO("MAIN", "registered-sentinel");
    QSDK_LOG_WARN("default", "default-category-sentinel");
    QSDK_LOG_INFO("LATE_MODULE", "late-module-sentinel");

    LogCore::Shutdown();

    const std::string content = ReadFile(log_dir / "collision.log");
    EXPECT_NE(std::string::npos, content.find("registered-sentinel")) << content;
    EXPECT_NE(std::string::npos, content.find("default-category-sentinel")) << content;
    EXPECT_NE(std::string::npos, content.find("late-module-sentinel")) << content;
}

TEST(LogCoreTest, RedactorMasksCommonCredentials) {
    LogRedactor redactor(true);

    EXPECT_EQ("password=***", redactor.Redact("password=secret123"));
    EXPECT_EQ("pwd: ***", redactor.Redact("pwd: hunter2"));
    EXPECT_EQ("{\"token\":\"***\"}", redactor.Redact("{\"token\":\"abcd\"}"));
    EXPECT_EQ("Authorization: ***", redactor.Redact("Authorization: Bearer abc.def"));
    EXPECT_EQ("Bearer ***", redactor.Redact("Bearer abc123"));
    EXPECT_EQ("https://user:***@example.com", redactor.Redact("https://user:pass@example.com"));
    EXPECT_EQ("--token=***", redactor.Redact("--token=abc"));
    EXPECT_EQ("--password ***", redactor.Redact("--password abc"));
    EXPECT_EQ("api_key=***", redactor.Redact("api_key=xyz"));
    EXPECT_EQ("user=alice path=/tmp/a", redactor.Redact("user=alice path=/tmp/a"));

    // 幂等：重复脱敏不破坏掩码
    const std::string once = redactor.Redact("token=abc");
    EXPECT_EQ(once, redactor.Redact(once));

    LogRedactor disabled(false);
    EXPECT_EQ("password=abc", disabled.Redact("password=abc"));

    LogRedactor extra(true, {"[0-9]{4}-[0-9]{4}"});
    EXPECT_EQ("card *** end", extra.Redact("card 1234-5678 end"));
}

TEST(LogCoreTest, RedactionFollowsOptions) {
    LogCore::Shutdown();
    const fs::path log_dir = PrepareLogDir("redaction");
    LogInitOptions options = MakeOptions(log_dir, "redaction");
    LogCore::Init(options);
    QSDK_LOG_INFO("MAIN", "secret password=file-secret");
    LogCore::Shutdown();
    std::string content = ReadFile(log_dir / "redaction.log");
    EXPECT_EQ(std::string::npos, content.find("file-secret")) << content;
    EXPECT_NE(std::string::npos, content.find("password=***")) << content;

    options.redact = false;
    LogCore::Init(options);
    QSDK_LOG_INFO("MAIN", "plain password=plain-secret");
    LogCore::Shutdown();
    content = ReadFile(log_dir / "redaction.log");
    EXPECT_NE(std::string::npos, content.find("plain-secret")) << content;
}

TEST(LogCoreTest, RemovesOnlyExpiredOwnLogs) {
    LogCore::Shutdown();
    const fs::path log_dir = PrepareLogDir("cleanup");
    fs::create_directories(log_dir);
    const fs::path expired_app = log_dir / "app-expired.log";
    const fs::path fresh_app = log_dir / "app-fresh.log";
    const fs::path expired_other = log_dir / "other.log";
    {
        std::ofstream(expired_app) << "old";
        std::ofstream(fresh_app) << "new";
        std::ofstream(expired_other) << "old";
    }
    const auto old_time = fs::file_time_type::clock::now() - std::chrono::hours(49);
    fs::last_write_time(expired_app, old_time);
    fs::last_write_time(expired_other, old_time);

    LogInitOptions options = MakeOptions(log_dir, "app");
    options.keep_days = 1;
    LogCore::Init(options);
    LogCore::Shutdown();

    EXPECT_FALSE(fs::exists(expired_app));
    EXPECT_TRUE(fs::exists(fresh_app));
    EXPECT_TRUE(fs::exists(expired_other));
}

TEST(LogCoreTest, EmergencyRecordIsWrittenWithoutSpdlog) {
    LogCore::Shutdown();
    const fs::path log_dir = PrepareLogDir("emergency");
    LogInitOptions options = MakeOptions(log_dir, "emergency");
    LogCore::Init(options);

    LogCore::WriteEmergencyRecord("unit-reason", "unit-detail");
    LogCore::Flush();
    LogCore::Shutdown();

    const fs::path crash_file = log_dir / "emergency-crash.log";
    ASSERT_TRUE(fs::exists(crash_file));
    const std::string content = ReadFile(crash_file);
    EXPECT_NE(std::string::npos, content.find("unit-reason")) << content;
    EXPECT_NE(std::string::npos, content.find("unit-detail")) << content;
}

TEST(LogCoreTest, ConcurrentWritesAndApplyOptions) {
    LogCore::Shutdown();
    const fs::path log_dir = PrepareLogDir("concurrency");
    LogInitOptions options = MakeOptions(log_dir, "concurrency");
    options.level = LogLevel::kInfo;
    LogCore::Init(options);

    std::atomic<bool> stop{false};
    std::vector<std::thread> workers;
    for (int t = 0; t < 4; ++t) {
        workers.emplace_back([t]() {
            for (int i = 0; i < 100; ++i) {
                QSDK_LOG_WARN("STRESS", "stress-marker thread={} index={}", t, i);
            }
        });
    }

    std::thread config_thread([&]() {
        for (int i = 0; i < 30 && !stop.load(); ++i) {
            LogInitOptions updated = options;
            updated.level = (i % 2 == 0) ? LogLevel::kInfo : LogLevel::kWarn;
            updated.file_pattern.thread = (i % 3 == 0);
            updated.file_pattern.message = true;
            LogCore::ApplyOptions(updated);
        }
    });

    for (auto& worker : workers) {
        worker.join();
    }
    stop.store(true);
    config_thread.join();
    LogCore::Flush();
    LogCore::Shutdown();

    const std::string content = ReadFile(log_dir / "concurrency.log");
    std::size_t count = 0;
    std::size_t pos = 0;
    while ((pos = content.find("stress-marker", pos)) != std::string::npos) {
        ++count;
        pos += 13;
    }
    EXPECT_EQ(400u, count);
}

#ifdef _WIN32
TEST(LogCoreTest, FallsBackToPidFileWhenLogFileLocked) {
    LogCore::Shutdown();
    const fs::path log_dir = PrepareLogDir("locked");
    fs::create_directories(log_dir);
    const fs::path locked_path = fs::absolute(log_dir / "locked.log");

    HANDLE handle = CreateFileA(locked_path.string().c_str(),
                                GENERIC_READ | GENERIC_WRITE,
                                0,
                                nullptr,
                                CREATE_ALWAYS,
                                FILE_ATTRIBUTE_NORMAL,
                                nullptr);
    ASSERT_NE(INVALID_HANDLE_VALUE, handle);

    LogInitOptions options = MakeOptions(log_dir, "locked");
    options.pid = 7777;
    LogCore::Init(options);
    QSDK_LOG_INFO("MAIN", "fallback-sentinel");
    LogCore::Shutdown();

    CloseHandle(handle);

    const fs::path fallback = log_dir / "locked-7777.log";
    ASSERT_TRUE(fs::exists(fallback));
    const std::string content = ReadFile(fallback);
    EXPECT_NE(std::string::npos, content.find("fallback-sentinel")) << content;
}
#else
TEST(LogCoreTest, FallsBackToPidFileWhenLogFileLocked) {
    GTEST_SKIP() << "仅 Windows 覆盖文件占用降级";
}
#endif
