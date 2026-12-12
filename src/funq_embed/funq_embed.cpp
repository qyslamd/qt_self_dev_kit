#include "funq_embed.h"

#include "funq.h"

#include <QByteArray>

namespace funq_embed {

namespace {

// Funq::activate 不幂等：再调一次会挂上第二个事件过滤器，这里记住首次端口。
// 0 表示还没启动过
int g_port = 0;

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
}

int RunningPort() {
    return g_port;
}

}  // namespace funq_embed
