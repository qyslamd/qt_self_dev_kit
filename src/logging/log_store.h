#ifndef QWIDGET_NEW_UI_LOGGING_LOG_STORE_H_
#define QWIDGET_NEW_UI_LOGGING_LOG_STORE_H_

#include "qt_self_dev_kit_export.h"

#include <QMutex>
#include <QObject>
#include <QString>

#include <deque>

// 单条历史日志：格式化后的文本 + 级别 + 单调序号。
struct QT_SELF_DEV_KIT_API LogEntry {
    int level = 0;           // spdlog::level::level_enum 的整数值
    QString module;          // 模块/category 名
    QString text;            // 格式化后的文本（已脱敏）
    quint64 sequence = 0;    // 单调递增序号，便于 UI 去重/排序
};

// 线程安全、定容的环形日志存储。
// - Push() 由 spdlog 工作线程或任意线程调用，容量满丢最老。
// - Snapshot() 返回当前快照，不消费历史（关闭/重开面板都能再次读取）。
// - EntryAppended 可从后台线程发射；UI 连接时用 Qt::QueuedConnection（或 Auto）。
class QT_SELF_DEV_KIT_API LogStore : public QObject {
    Q_OBJECT
public:
    explicit LogStore(int capacity = 5000, QObject* parent = nullptr);
    ~LogStore() override;

    void Push(int level, const QString& module, const QString& text);
    QList<LogEntry> Snapshot() const;
    int Capacity() const { return capacity_; }
    quint64 LastSequence() const;

Q_SIGNALS:
    void entryAppended(int level, const QString& module, const QString& text, quint64 sequence);

private:
    mutable QMutex mutex_;
    std::deque<LogEntry> entries_;
    int capacity_ = 5000;
    quint64 next_sequence_ = 1;
};

#endif  // QWIDGET_NEW_UI_LOGGING_LOG_STORE_H_
