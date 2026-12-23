#ifndef QWIDGET_NEW_UI_FUNQ_EMBED_FUNQ_EMBED_H_
#define QWIDGET_NEW_UI_FUNQ_EMBED_FUNQ_EMBED_H_

#include "qt_self_dev_kit_export.h"

#include <QObject>
#include <QPoint>
#include <functional>

// 把 funq 的测试服务端编进程序本身，替代 DLL 注入。
//
// 注入版由 DllMain 调 Funq::activate()；这里由宿主显式调用一次 Server::Start。
// 只监听 127.0.0.1，端口由调用方给；端口占用只会让服务端起不来，不影响程序。
namespace funq_embed {

// 点击前反馈钩子：funq 投递模拟鼠标事件前调用，宿主可在此期间先展示点击反馈
using ClickFeedbackHook = std::function<void(QObject* target, const QPoint& global_pos)>;
QT_SELF_DEV_KIT_API void SetClickFeedbackHook(ClickFeedbackHook hook);

// 控件拾取模式（PICK）：按住 Ctrl+Shift 并左键点击界面控件，把控件路径与属性
// 打印到控制台和 Qt 日志。与服务端互不干扰，可运行中开关。
class QT_SELF_DEV_KIT_API PickMode {
public:
    static PickMode& Instance();

    // 在 QApplication 建好后调用；重复 Start 无副作用
    bool Start();
    void Stop();
    bool IsActive() const;

private:
    PickMode() = default;
    PickMode(const PickMode&) = delete;
    PickMode& operator=(const PickMode&) = delete;

    QObject* filter_ = nullptr;
};

class QT_SELF_DEV_KIT_API Server : public QObject {
    Q_OBJECT
public:
    // 进程内单例；不依赖 QApplication，可在 main 里直接使用
    static Server& Instance();

    // 必须在 GUI 线程、QApplication 建好之后调用；重复调用只认第一次
    bool Start(int port);

    // 已经在监听的端口；没启动过返回 0
    int Port() const;
    bool IsRunning() const;

signals:
    // 服务端起来时发一次；已经启动过之后再连也立即在 Start 返回前发出
    void ServerStarted(int port);
    // 外部客户端数量变化（连上 / 断开）
    void ClientCountChanged(int count);

private:
    explicit Server(QObject* parent = nullptr);
    void WireClientSignal();

    bool started_ = false;
    int port_ = 0;
    bool client_wired_ = false;
};

}  // namespace funq_embed

#endif  // QWIDGET_NEW_UI_FUNQ_EMBED_FUNQ_EMBED_H_
