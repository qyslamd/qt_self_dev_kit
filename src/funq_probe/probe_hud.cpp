#include "funq_probe/probe_hud.h"

#include "funq_probe/probe_runner.h"

#include <QEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QVBoxLayout>

namespace funq_probe {

namespace {

constexpr int kMargin = 24;
constexpr int kWidth = 420;
constexpr int kLogHeight = 210;

}  // namespace

Hud::Hud(QWidget* host, QWidget* parent) : QWidget(parent), host_(host) {
    setObjectName(QStringLiteral("funq-probe-hud"));
    // 顶层小窗：Tool 让它压在所属主窗口之上，但不会盖过别的程序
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
    title->setObjectName(QStringLiteral("funq-probe-hud-title"));
    status_ = new QLabel(QStringLiteral("未运行"), this);
    status_->setObjectName(QStringLiteral("funq-probe-status"));
    auto* close = new QPushButton(QStringLiteral("关闭"), this);
    close->setObjectName(QStringLiteral("funq-probe-close"));
    close->setCursor(Qt::PointingHandCursor);
    header->addWidget(title);
    header->addWidget(status_);
    header->addStretch(1);
    header->addWidget(close);
    layout->addLayout(header);

    log_ = new QPlainTextEdit(this);
    log_->setObjectName(QStringLiteral("funq-probe-log"));
    log_->setReadOnly(true);
    log_->setFrameShape(QFrame::NoFrame);
    log_->setFixedHeight(kLogHeight);
    layout->addWidget(log_);

    runner_ = new Runner(this);
    connect(runner_, &Runner::Started, this, [this]() { status_->setText(QStringLiteral("运行中")); });
    connect(runner_, &Runner::Output, this, &Hud::AppendOutput);
    connect(runner_, &Runner::Finished, this, &Hud::Finish);
    connect(close, &QPushButton::clicked, this, &QWidget::hide);

    if (host_ != nullptr) {
        host_->installEventFilter(this);
    }
    hide();
}

void Hud::Run(const Spec& spec) {
    if (runner_->IsRunning()) {
        return;
    }
    log_->clear();
    status_->setText(QStringLiteral("启动中..."));
    Reposition();
    show();
    raise();
    emit RunningChanged(true);
    runner_->Start(spec);
}

bool Hud::IsRunning() const {
    return runner_->IsRunning();
}

QVariant Hud::reportStatus(const QVariant& params) {
    const QVariantMap args = params.toMap();
    AppendStatus(args.value(QStringLiteral("index")).toInt(), args.value(QStringLiteral("text")).toString());

    QVariantMap result;
    result[QStringLiteral("ok")] = true;
    return result;
}

void Hud::AppendStatus(int index, const QString& text) {
    log_->appendPlainText(QStringLiteral("%1. %2").arg(index).arg(text));
}

void Hud::AppendOutput(const QString& text) {
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        return;
    }
    log_->appendPlainText(QStringLiteral("> %1").arg(trimmed));
}

void Hud::Finish(bool ok, const QString& detail) {
    status_->setText(ok ? QStringLiteral("通过") : QStringLiteral("失败"));
    log_->appendPlainText(detail);
    emit RunningChanged(false);
}

bool Hud::eventFilter(QObject* watched, QEvent* event) {
    if (watched == host_ && (event->type() == QEvent::Move || event->type() == QEvent::Resize)) {
        if (isVisible()) {
            Reposition();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void Hud::Reposition() {
    if (host_ == nullptr) {
        return;
    }
    adjustSize();
    const QRect host_rect = host_->frameGeometry();
    QPoint top_left(host_rect.right() - width() - kMargin, host_rect.bottom() - height() - kMargin);

    // 贴到屏幕外就往回拉
    QScreen* screen = QGuiApplication::screenAt(host_rect.center());
    if (screen == nullptr) {
        screen = QGuiApplication::primaryScreen();
    }
    if (screen != nullptr) {
        const QRect area = screen->availableGeometry();
        top_left.setX(qBound(area.left(), top_left.x(), area.right() - width()));
        top_left.setY(qBound(area.top(), top_left.y(), area.bottom() - height()));
    }
    move(top_left);
}

}  // namespace funq_probe
