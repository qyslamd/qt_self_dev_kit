#ifndef QWIDGET_NEW_UI_FUNQ_EMBED_FUNQ_EMBED_H_
#define QWIDGET_NEW_UI_FUNQ_EMBED_FUNQ_EMBED_H_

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

}  // namespace funq_embed

#endif  // QWIDGET_NEW_UI_FUNQ_EMBED_FUNQ_EMBED_H_
