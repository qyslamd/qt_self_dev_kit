#include "funq_embed.h"

#include "config/config_defs.h"
#include "config/config_manager.h"
#include "funq.h"
#include "pick.h"
#include "widgets/click_feedback.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QEvent>
#include <QObject>
#include <QPoint>
#include <QWidget>
#include <utility>

namespace funq_embed {

namespace {

// 把 funq 自带的 Pick 挂到应用级事件过滤器上：只观察 Shift+Ctrl 左键点击，
// 不消费事件，因此可以和服务端同时工作，也能在运行中开关。
class PickEventFilter : public QObject {
public:
    explicit PickEventFilter(QObject* parent) : QObject(parent), pick_(new Pick(new PickFormatter, this)) {}

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (watched != nullptr) {
            pick_->handleEvent(watched, event);
        }
        return false;
    }

private:
    Pick* pick_;
};

}  // namespace

PickMode& PickMode::Instance() {
    static PickMode instance;
    return instance;
}

bool PickMode::Start() {
    if (filter_ != nullptr) {
        return true;
    }
    QCoreApplication* app = QCoreApplication::instance();
    if (app == nullptr) {
        return false;
    }
    filter_ = new PickEventFilter(app);
    app->installEventFilter(filter_);
    return true;
}

void PickMode::Stop() {
    if (filter_ == nullptr) {
        return;
    }
    if (QCoreApplication* app = QCoreApplication::instance()) {
        app->removeEventFilter(filter_);
    }
    filter_->deleteLater();
    filter_ = nullptr;
}

bool PickMode::IsActive() const {
    return filter_ != nullptr;
}

Server& Server::Instance() {
    static Server instance;
    return instance;
}

Server::Server(QObject* parent) : QObject(parent) {}

QString EnableEnv() {
    const QString value = qEnvironmentVariable("QSDK_FUNQ").trimmed();
    return value.isEmpty() ? qEnvironmentVariable("QWIDGET_FUNQ").trimmed() : value;
}

int PortEnv() {
    const int port = qEnvironmentVariableIntValue("QSDK_FUNQ_PORT");
    return port > 0 ? port : qEnvironmentVariableIntValue("QWIDGET_FUNQ_PORT");
}

QString PythonEnv() {
    const QString value = qEnvironmentVariable("QSDK_FUNQ_PYTHON").trimmed();
    return value.isEmpty() ? qEnvironmentVariable("QWIDGET_FUNQ_PYTHON").trimmed() : value;
}

int StartFromConfig() {
    const ConfigManager& config = ConfigManager::instance();
    const QString enable_env = EnableEnv();
    const bool enabled = enable_env.isEmpty()
                             ? config.get<bool>(QString::fromLatin1(kConfigFunqEnabled), kConfigFunqDefaultEnabled)
                             : enable_env == QLatin1String("1");
    if (!enabled) {
        return 0;
    }
    int port = PortEnv();
    if (port <= 0) {
        port = config.get<int>(QString::fromLatin1(kConfigFunqPort), kConfigFunqDefaultPort);
    }
    Server::Instance().Start(port);
    return Server::Instance().Port();
}

bool Server::Start(int port) {
    if (started_) {
        return true;
    }
    if (port <= 0) {
        return false;
    }
    port_ = port;
    started_ = true;

    // 外部驱动点击时默认显示点击反馈：由库自己安装并接线，应用无需在 main 里显式调用
    ClickFeedback::Install();
    Funq::setClickFeedbackHook([](QObject* target, const QPoint& global_pos) {
        if (auto* widget = qobject_cast<QWidget*>(target)) {
            ClickFeedback::Show(widget, global_pos);
        }
    });

    // Funq::activate 从环境变量取端口与主机。主机显式写死回环：不依赖
    // 服务端自己的默认值，避免在任何情况下监听到外部网卡上。
    // check_activation=false 表示不看 FUNQ_ACTIVATION，由宿主决定要不要开
    qputenv("FUNQ_HOST", QByteArrayLiteral("127.0.0.1"));
    qputenv("FUNQ_PORT", QByteArray::number(port));
    Funq::activate(false);

    WireClientSignal();
    emit ServerStarted(port_);
    return true;
}

void Server::WireClientSignal() {
    if (client_wired_) {
        return;
    }
    Funq* funq = Funq::instance();
    if (funq == nullptr) {
        return;
    }
    connect(funq, &Funq::clientsChanged, this, [this](int count) { emit ClientCountChanged(count); });
    client_wired_ = true;
}

int Server::Port() const {
    return started_ ? port_ : 0;
}

bool Server::IsRunning() const {
    return started_;
}

}  // namespace funq_embed
