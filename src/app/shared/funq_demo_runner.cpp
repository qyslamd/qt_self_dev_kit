#include "funq_demo_runner.h"

#include "funq_embed/funq_embed.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStringList>
#include <QTimer>

namespace {

// 演示用的备用端口：和 ctest 占的 9021~9026 隔开
constexpr int kDemoPort = 9040;
constexpr int kTimeoutMs = 180 * 1000;

// 失败时把探针输出的最后一行捞出来给界面看，比只显示退出码有用
QString TailLine(const QString& output, int code) {
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    const QString last = lines.isEmpty() ? QString() : lines.last().trimmed();
    if (last.isEmpty()) {
        return QStringLiteral("探针异常退出（退出码 %1）").arg(code);
    }
    return QStringLiteral("探针失败：%1").arg(last);
}

}  // namespace

FunqDemoRunner::FunqDemoRunner(QObject* parent) : QObject(parent) {}

void FunqDemoRunner::Start(double action_delay) {
    if (process_ != nullptr) {
        return;
    }

    // 服务端没开就地开一个：演示不该要求用户先去设置里改配置再重启
    int port = funq_embed::RunningPort();
    if (port <= 0) {
        port = kDemoPort;
        funq_embed::Start(port);
    }

    // 解释器：构建期写进来的路径，允许用环境变量临时替换
    QString python = qEnvironmentVariable("QWIDGET_FUNQ_PYTHON");
    if (python.isEmpty()) {
#ifdef FUNQ_DEMO_PYTHON
        python = QString::fromUtf8(FUNQ_DEMO_PYTHON);
#endif
    }
    if (python.isEmpty() || !QFileInfo::exists(python)) {
        Finish(false, QStringLiteral("找不到 Python 解释器，重新构建或设 QWIDGET_FUNQ_PYTHON 指定路径"));
        return;
    }

    // 探针随 exe 一起拷到 funq/ 下，运行期只认这个位置
    const QString script = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("funq/probe_demo.py"));
    if (!QFileInfo::exists(script)) {
        Finish(false, QStringLiteral("找不到探针脚本：%1").arg(script));
        return;
    }

    process_ = new QProcess(this);
    process_->setProgram(python);
    process_->setArguments({script, QStringLiteral("--port"), QString::number(port), QStringLiteral("--delay-action"),
                            QString::number(action_delay, 'f', 2)});
    // 探针可能边跑边输出，合并两个通道省得漏掉报错
    process_->setProcessChannelMode(QProcess::MergedChannels);
    // Python 写管道时按系统代码页编码，不声明 UTF-8 的话中文全是乱码
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("PYTHONIOENCODING"), QStringLiteral("utf-8"));
    process_->setProcessEnvironment(env);

    connect(process_, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this](int code, QProcess::ExitStatus status) {
                const QString output = QString::fromUtf8(process_->readAll()).trimmed();
                const bool ok = status == QProcess::NormalExit && code == 0;
                Finish(ok, ok ? QStringLiteral("全部步骤通过") : TailLine(output, code));
            });
    // 边跑边把输出推出去：失败时能看到 traceback，而不是等结束才冒一行
    connect(process_, &QProcess::readyReadStandardOutput, this, [this]() {
        if (process_ != nullptr) {
            emit Output(QString::fromUtf8(process_->readAllStandardOutput()));
        }
    });
    connect(process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            Finish(false, QStringLiteral("探针进程启动失败"));
        }
    });

    timeout_ = new QTimer(this);
    timeout_->setSingleShot(true);
    connect(timeout_, &QTimer::timeout, this, [this]() { Finish(false, QStringLiteral("演示超时，已结束探针进程")); });
    timeout_->start(kTimeoutMs);

    process_->start();
    emit Started(port);
}

void FunqDemoRunner::Finish(bool ok, const QString& detail) {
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
