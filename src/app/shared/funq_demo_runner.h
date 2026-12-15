#ifndef QWIDGET_NEW_UI_SHARED_FUNQ_DEMO_RUNNER_H_
#define QWIDGET_NEW_UI_SHARED_FUNQ_DEMO_RUNNER_H_

#include <QObject>
#include <QString>

class QProcess;
class QTimer;

// 一键演示的执行者：保证内嵌服务端在跑，再用 QProcess 拉起探针脚本。
//
// 探针的每一步进度不经过这里——它自己通过 funq 调 FunqDemoBridge 回传，
// 这里只负责起进程、收尾和报告成败。
class FunqDemoRunner : public QObject {
    Q_OBJECT
public:
    // 动作之间停顿的默认值：约等于一次外部点击涟漪（900ms）
    static constexpr double kDefaultActionDelay = 0.9;

    explicit FunqDemoRunner(QObject* parent = nullptr);

    bool IsRunning() const { return process_ != nullptr; }

    // action_delay 透传给探针的 --delay-action，每个动作之后停这么久。
    // 演示节奏只有这一个旋钮，不进配置、也不读环境变量
    void Start(double action_delay = kDefaultActionDelay);

signals:
    // 服务端就绪，端口给界面显示
    void Started(int port);
    // 探针边跑边输出的原文，浮层实时显示
    void Output(const QString& text);
    void Finished(bool ok, const QString& detail);

private:
    void Finish(bool ok, const QString& detail);

    QProcess* process_ = nullptr;
    QTimer* timeout_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_SHARED_FUNQ_DEMO_RUNNER_H_
