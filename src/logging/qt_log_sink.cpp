#include "logging/qt_log_sink.h"

#include <QString>

#include "logging/log_store.h"

namespace {

// 防止 sink 格式化/投递期间触发的 Qt 消息递归回 sink
thread_local bool t_in_sink = false;

struct SinkRecursionGuard {
    SinkRecursionGuard() { t_in_sink = true; }
    ~SinkRecursionGuard() { t_in_sink = false; }
};

}  // namespace

QtLogSink::QtLogSink(LogStore* store) : store_(store) {
    set_level(spdlog::level::debug);
}

void QtLogSink::sink_it_(const spdlog::details::log_msg& msg) {
    if (t_in_sink || store_ == nullptr) {
        return;
    }
    SinkRecursionGuard guard;

    spdlog::memory_buf_t formatted;
    formatter_->format(msg, formatted);
    QString text = QString::fromUtf8(formatted.data(), static_cast<int>(formatted.size()));
    // 去掉 spdlog 追加的平台行尾，Qt 每一条消息自成一个文本块
    while (!text.isEmpty() &&
           (text.endsWith(QLatin1Char('\n')) || text.endsWith(QLatin1Char('\r')))) {
        text.chop(1);
    }
    const QString module =
        QString::fromUtf8(msg.logger_name.data(), static_cast<int>(msg.logger_name.size()));
    store_->Push(static_cast<int>(msg.level), module, text);
}

void QtLogSink::flush_() {}
