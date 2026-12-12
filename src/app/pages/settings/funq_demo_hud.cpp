#include "funq_demo_hud.h"

#include "shared/funq_demo_runner.h"

#include <QEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QShowEvent>
#include <QVBoxLayout>

namespace {

constexpr int kMargin = 24;
constexpr int kWidth = 420;
constexpr int kLogHeight = 210;

}  // namespace

FunqDemoHud::FunqDemoHud(QWidget* host) : QWidget(host), host_(host) {
    setObjectName(QStringLiteral("funq-demo-hud"));
    // 顶层小窗：Tool 让它压在所属主窗口之上，但不会盖过别的程序——
    // 加 WindowStaysOnTop 会连 Alt+Tab 切走之后还挂在所有窗口前面
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedWidth(kWidth);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(8);

    auto* header = new QHBoxLayout();
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(8);
    auto* title = new QLabel(QStringLiteral("自动化演示"), this);
    title->setObjectName(QStringLiteral("funq-demo-hud-title"));
    status_ = new QLabel(QStringLiteral("未运行"), this);
    status_->setObjectName(QStringLiteral("funq-demo-status"));
    auto* close = new QPushButton(QStringLiteral("关闭"), this);
    close->setObjectName(QStringLiteral("funq-demo-close"));
    close->setCursor(Qt::PointingHandCursor);
    header->addWidget(title);
    header->addWidget(status_);
    header->addStretch(1);
    header->addWidget(close);
    layout->addLayout(header);

    log_ = new QPlainTextEdit(this);
    log_->setObjectName(QStringLiteral("funq-demo-log"));
    log_->setReadOnly(true);
    log_->setFrameShape(QFrame::NoFrame);
    log_->setFixedHeight(kLogHeight);
    layout->addWidget(log_);

    runner_ = new FunqDemoRunner(this);
    connect(runner_, &FunqDemoRunner::Started, this,
            [this](int port) { status_->setText(QStringLiteral("运行中，端口 %1").arg(port)); });
    connect(runner_, &FunqDemoRunner::Output, this, &FunqDemoHud::AppendOutput);
    connect(runner_, &FunqDemoRunner::Finished, this, &FunqDemoHud::Finish);
    connect(close, &QPushButton::clicked, this, &QWidget::hide);

    if (host_ != nullptr) {
        host_->installEventFilter(this);
    }
    hide();
}

void FunqDemoHud::Run() {
    if (runner_->IsRunning()) {
        return;
    }
    lines_.clear();
    log_->clear();
    status_->setText(QStringLiteral("启动中..."));
    Reposition();
    show();
    raise();
    emit RunningChanged(true);
    runner_->Start();
}

bool FunqDemoHud::IsRunning() const {
    return runner_->IsRunning();
}

QVariant FunqDemoHud::reportStatus(const QVariant& params) {
    const QVariantMap args = params.toMap();
    AppendStatus(args.value(QStringLiteral("index")).toInt(), args.value(QStringLiteral("text")).toString());

    QVariantMap result;
    result[QStringLiteral("ok")] = true;
    return result;
}

void FunqDemoHud::AppendStatus(int index, const QString& text) {
    lines_ << QStringLiteral("%1. %2").arg(index).arg(text);
    log_->setPlainText(lines_.join(QLatin1Char('\n')));
}

void FunqDemoHud::AppendOutput(const QString& text) {
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        return;
    }
    lines_ << QStringLiteral("> %1").arg(trimmed);
    log_->setPlainText(lines_.join(QLatin1Char('\n')));
}

void FunqDemoHud::Finish(bool ok, const QString& detail) {
    status_->setText(ok ? QStringLiteral("通过") : QStringLiteral("失败"));
    lines_ << detail;
    log_->setPlainText(lines_.join(QLatin1Char('\n')));
    emit RunningChanged(false);
}

bool FunqDemoHud::eventFilter(QObject* watched, QEvent* event) {
    if (watched == host_ && (event->type() == QEvent::Move || event->type() == QEvent::Resize)) {
        if (isVisible()) {
            Reposition();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void FunqDemoHud::Reposition() {
    if (host_ == nullptr) {
        return;
    }
    adjustSize();
    const QRect host_rect = host_->frameGeometry();
    QPoint top_left(host_rect.right() - width() - kMargin, host_rect.bottom() - height() - kMargin);

    // 贴到屏幕外就往回拉
    if (QScreen* screen = host_->screen()) {
        const QRect area = screen->availableGeometry();
        top_left.setX(qBound(area.left(), top_left.x(), area.right() - width()));
        top_left.setY(qBound(area.top(), top_left.y(), area.bottom() - height()));
    }
    move(top_left);
}
