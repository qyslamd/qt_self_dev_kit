#ifndef QWIDGET_NEW_UI_FUNQ_EMBED_FUNQ_EMBED_H_
#define QWIDGET_NEW_UI_FUNQ_EMBED_FUNQ_EMBED_H_

#include <functional>

// 把 funq 的测试服务端编进程序本身，替代 DLL 注入。
//
// 注入版由 DllMain 调 Funq::activate()；这里由 main() 显式调用一次。
// 只监听 127.0.0.1，端口由调用方给；端口占用只会让服务端起不来，
// 不影响程序本身。
namespace funq_embed {

// 必须在 GUI 线程、QApplication 建好之后调用；重复调用只认第一次。
void Start(int port);

// 已经在监听的端口；没启动过返回 0。供"运行时再开服务端"的调用方取端口
int RunningPort();

// 服务端起来时回调一次（带端口），已经有客户端连过之后再注册会立刻收到。
// 用来给界面挂"调试服务已开启"的提示条
void SetServerStartedCallback(std::function<void(int)> callback);

// 外部客户端数量变化时回调（连上 / 断开）。用来提示"正在被自动化工具控制"，
// 数量回到 0 时界面要把提示收回
void SetClientCountChangedCallback(std::function<void(int)> callback);

}  // namespace funq_embed

#endif  // QWIDGET_NEW_UI_FUNQ_EMBED_FUNQ_EMBED_H_
