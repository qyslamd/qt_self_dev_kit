#include "pages/settings/funq_demo_panel.h"

#include "funq_embed/funq_embed.h"
#include "funq_probe/probe_hud.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QProcessEnvironment>
#include <QPushButton>

namespace {

constexpr int kDemoPort = 9040;
constexpr double kDefaultActionDelay = 0.9;

}  // namespace

FunqDemoPanel::FunqDemoPanel(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("funq-demo-panel"));

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    start_ = new QPushButton(QStringLiteral("运行自动化演示"), this);
    start_->setObjectName(QStringLiteral("funq-demo-start"));
    start_->setCursor(Qt::PointingHandCursor);

    auto* hint = new QLabel(QStringLiteral("进度与探针输出显示在右下角浮层"), this);
    hint->setObjectName(QStringLiteral("funq-demo-hint"));

    layout->addWidget(start_);
    layout->addWidget(hint);
    layout->addStretch(1);

    connect(start_, &QPushButton::clicked, this, &FunqDemoPanel::StartDemo);
}

void FunqDemoPanel::StartDemo() {
    if (hud_ == nullptr) {
        // 浮层挂主窗口：演示会切页，只有窗口级控件才一直看得见
        hud_ = new funq_probe::Hud(window());
        connect(hud_, &funq_probe::Hud::RunningChanged, this, [this](bool running) {
            start_->setEnabled(!running);
            start_->setText(running ? QStringLiteral("演示进行中...") : QStringLiteral("运行自动化演示"));
        });
    }
    hud_->Run(BuildProbeSpec());
}

funq_probe::Spec FunqDemoPanel::BuildProbeSpec() const {
    funq_probe::Spec spec;

    // 服务端没开就地开一个：演示不该要求用户先去设置里改配置再重启
    int port = funq_embed::Server::Instance().Port();
    if (port <= 0) {
        port = kDemoPort;
        funq_embed::Server::Instance().Start(port);
    }

    // 解释器：构建期写进来的路径，允许用环境变量临时替换
    QString python = qEnvironmentVariable("QWIDGET_FUNQ_PYTHON");
    if (python.isEmpty()) {
#ifdef APP_FUNQ_PYTHON
        python = QString::fromUtf8(APP_FUNQ_PYTHON);
#endif
    }
    if (python.isEmpty() || !QFileInfo::exists(python)) {
        return spec;
    }

    const QString script = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("funq/probe_demo.py"));
    if (!QFileInfo::exists(script)) {
        return spec;
    }

    spec.program = python;
    spec.arguments = QStringList{script, QStringLiteral("--port"), QString::number(port),
                                 QStringLiteral("--delay-action"), QString::number(kDefaultActionDelay, 'f', 2)};
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("PYTHONIOENCODING"), QStringLiteral("utf-8"));
    spec.env = env;
    spec.timeout_ms = 180 * 1000;
    return spec;
}
