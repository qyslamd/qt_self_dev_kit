#include "funq_demo_panel.h"

#include "pages/settings/funq_demo_hud.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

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
        hud_ = new FunqDemoHud(window());
        connect(hud_, &FunqDemoHud::RunningChanged, this, [this](bool running) {
            start_->setEnabled(!running);
            start_->setText(running ? QStringLiteral("演示进行中...") : QStringLiteral("运行自动化演示"));
        });
    }
    hud_->Run();
}
