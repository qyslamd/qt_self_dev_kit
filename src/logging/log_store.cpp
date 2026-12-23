#include "logging/log_store.h"

LogStore::LogStore(int capacity, QObject* parent)
    : QObject(parent), capacity_(capacity > 0 ? capacity : 1) {}

LogStore::~LogStore() = default;

void LogStore::Push(int level, const QString& module, const QString& text) {
    quint64 sequence = 0;
    {
        QMutexLocker locker(&mutex_);
        sequence = next_sequence_++;
        if (static_cast<int>(entries_.size()) >= capacity_) {
            entries_.pop_front();
        }
        entries_.push_back(LogEntry{level, module, text, sequence});
    }
    // 锁外发射：接收者在 GUI 线程时由 Qt 自动排队
    emit entryAppended(level, module, text, sequence);
}

QList<LogEntry> LogStore::Snapshot() const {
    QMutexLocker locker(&mutex_);
    QList<LogEntry> out;
    out.reserve(static_cast<int>(entries_.size()));
    for (const LogEntry& entry : entries_) {
        out.append(entry);
    }
    return out;
}

quint64 LogStore::LastSequence() const {
    QMutexLocker locker(&mutex_);
    return next_sequence_ - 1;
}
