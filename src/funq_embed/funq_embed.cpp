#include "funq_embed.h"

#include "funq.h"

#include <QByteArray>
#include <QObject>
#include <utility>

namespace funq_embed {

void SetClickFeedbackHook(ClickFeedbackHook hook) {
    Funq::setClickFeedbackHook(std::move(hook));
}

Server& Server::Instance() {
    static Server instance;
    return instance;
}

Server::Server(QObject* parent) : QObject(parent) {}

bool Server::Start(int port) {
    if (started_) {
        return true;
    }
    if (port <= 0) {
        return false;
    }
    port_ = port;
    started_ = true;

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
