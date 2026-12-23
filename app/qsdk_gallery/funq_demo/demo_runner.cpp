#include "funq_demo/demo_runner.h"

#include <QProcess>
#include <QTimer>

namespace funq_demo {

namespace {

QStringList SplitNonEmptyLines(const QString& output) {
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    return output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
#else
    return output.split(QLatin1Char('\n'), QString::SkipEmptyParts);
#endif
}

QString TailLine(const QString& output, int code) {
    const QStringList lines = SplitNonEmptyLines(output);
    const QString last = lines.isEmpty() ? QString() : lines.last().trimmed();
    if (last.isEmpty()) {
        return QStringLiteral("演示脚本异常退出（退出码 %1）").arg(code);
    }
    return QStringLiteral("演示脚本失败：%1").arg(last);
}

}  // namespace

Runner::Runner(QObject* parent) : QObject(parent) {}

void Runner::Start(const Spec& spec) {
    if (process_ != nullptr) {
        return;
    }
    if (spec.program.trimmed().isEmpty()) {
        emit Finished(false, QStringLiteral("找不到可执行的演示程序"));
        return;
    }

    process_ = new QProcess(this);
    process_->setProgram(spec.program);
    process_->setArguments(spec.arguments);
    if (!spec.env.isEmpty()) {
        process_->setProcessEnvironment(spec.env);
    }
    // 演示脚本可能边跑边输出，合并两个通道省得漏掉报错
    process_->setProcessChannelMode(QProcess::MergedChannels);

    connect(process_, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this](int code, QProcess::ExitStatus status) {
                const QString output = QString::fromUtf8(process_->readAll()).trimmed();
                const bool ok = status == QProcess::NormalExit && code == 0;
                Finish(ok, ok ? QStringLiteral("全部步骤通过") : TailLine(output, code));
            });
    connect(process_, &QProcess::readyReadStandardOutput, this, [this]() {
        if (process_ != nullptr) {
            emit Output(QString::fromUtf8(process_->readAllStandardOutput()));
        }
    });
    connect(process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            Finish(false, QStringLiteral("演示进程启动失败"));
        }
    });

    timeout_ = new QTimer(this);
    timeout_->setSingleShot(true);
    connect(timeout_, &QTimer::timeout, this, [this]() { Finish(false, QStringLiteral("演示超时，已结束脚本进程")); });
    timeout_->start(spec.timeout_ms);

    emit Started();
    process_->start();
}

void Runner::Stop() {
    if (process_ == nullptr) {
        return;
    }
    if (process_->state() != QProcess::NotRunning) {
        process_->kill();
        process_->waitForFinished(1000);
    }
    process_->deleteLater();
    process_ = nullptr;
    if (timeout_ != nullptr) {
        timeout_->stop();
        timeout_->deleteLater();
        timeout_ = nullptr;
    }
}

void Runner::Finish(bool ok, const QString& detail) {
    if (timeout_ != nullptr) {
        timeout_->stop();
        timeout_->deleteLater();
        timeout_ = nullptr;
    }
    if (process_ != nullptr) {
        if (process_->state() != QProcess::NotRunning) {
            process_->kill();
            process_->waitForFinished(1000);
        }
        process_->deleteLater();
        process_ = nullptr;
    }
    emit Finished(ok, detail);
}

}  // namespace funq_demo
