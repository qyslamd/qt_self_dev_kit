#include "funq_embed.h"

#include "funq.h"

#include <QByteArray>
#include <QObject>

namespace funq_embed {

namespace {

// Funq::activate 不幂等：再调一次会挂上第二个事件过滤器，这里记住首次端口。
// 0 表示还没启动过
int g_port = 0;

std::function<void(int)> g_on_started;
std::function<void(int)> g_on_client;
bool g_client_wired = false;

// Funq 是它自己的单例，应用侧拿不到它的构造时机，只能等它建好再把信号接出来
void WireClientSignal() {
    if (g_client_wired) {
        return;
    }
    Funq* funq = Funq::instance();
    if (funq == nullptr) {
        return;
    }
    QObject::connect(funq, &Funq::clientsChanged, funq, [](int count) {
        if (g_on_client) {
            g_on_client(count);
        }
    });
    g_client_wired = true;
}

}  // namespace

void Start(int port) {
    if (g_port > 0) {
        return;
    }
    g_port = port;

    // Funq::activate 从环境变量取端口与主机。主机显式写死回环：不依赖
    // 服务端自己的默认值，避免在任何情况下监听到外部网卡上。
    // check_activation=false 表示不看 FUNQ_ACTIVATION，由调用方决定要不要开
    qputenv("FUNQ_HOST", QByteArrayLiteral("127.0.0.1"));
    qputenv("FUNQ_PORT", QByteArray::number(port));
    Funq::activate(false);

    WireClientSignal();
    if (g_on_started) {
        g_on_started(port);
    }
}

void SetServerStartedCallback(std::function<void(int)> callback) {
    g_on_started = std::move(callback);
    if (g_port > 0 && g_on_started) {
        g_on_started(g_port);
    }
}

void SetClientCountChangedCallback(std::function<void(int)> callback) {
    g_on_client = std::move(callback);
    WireClientSignal();
}

int RunningPort() {
    return g_port;
}

}  // namespace funq_embed
