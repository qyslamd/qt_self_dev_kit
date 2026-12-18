#ifndef QWIDGET_NEW_UI_APP_FUNQ_DEMO_DEMO_RUNNER_H_
#define QWIDGET_NEW_UI_APP_FUNQ_DEMO_DEMO_RUNNER_H_

#include "funq_demo/demo_spec.h"

#include <QObject>
#include <QString>

class QProcess;
class QTimer;

namespace funq_demo {

// 演示脚本进程运行器：拉起外部命令、流式转发输出、超时收尾。
// 程序、参数和环境由调用方准备好，这里只负责进程生命周期。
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

}  // namespace funq_demo

#endif  // QWIDGET_NEW_UI_APP_FUNQ_DEMO_DEMO_RUNNER_H_
