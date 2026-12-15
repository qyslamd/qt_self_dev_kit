#ifndef QWIDGET_NEW_UI_FUNQ_PROBE_PROBE_RUNNER_H_
#define QWIDGET_NEW_UI_FUNQ_PROBE_PROBE_RUNNER_H_

#include "funq_probe/probe_spec.h"

#include <QObject>
#include <QString>

class QProcess;
class QTimer;

namespace funq_probe {

// 通用探针进程运行器：拉起外部命令、流式转发输出、超时收尾。
// 检查器、端口由调用方先准备好，这里只负责进程生命周期。
class Runner : public QObject {
    Q_OBJECT
public:
    explicit Runner(QObject* parent = nullptr);

    bool IsRunning() const { return process_ != nullptr; }
    void Start(const Spec& spec);
    void Stop();

signals:
    void Started();
    void Output(const QString& text);
    void Finished(bool ok, const QString& detail);

private:
    void Finish(bool ok, const QString& detail);

    QProcess* process_ = nullptr;
    QTimer* timeout_ = nullptr;
};

}  // namespace funq_probe

#endif  // QWIDGET_NEW_UI_FUNQ_PROBE_PROBE_RUNNER_H_
