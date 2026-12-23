#ifndef QWIDGET_NEW_UI_LOGGING_QT_LOG_SINK_H_
#define QWIDGET_NEW_UI_LOGGING_QT_LOG_SINK_H_

#include <mutex>

#include <spdlog/sinks/base_sink.h>

class LogStore;

// spdlog sink：把格式化后的日志写进 LogStore（供界面面板消费）。
// 运行于 spdlog 后台线程；不创建/访问任何 QWidget。
class QtLogSink : public spdlog::sinks::base_sink<std::mutex> {
public:
    explicit QtLogSink(LogStore* store);
    ~QtLogSink() override = default;

protected:
    void sink_it_(const spdlog::details::log_msg& msg) override;
    void flush_() override;

private:
    LogStore* store_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_LOGGING_QT_LOG_SINK_H_
