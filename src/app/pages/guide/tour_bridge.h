#ifndef QWIDGET_NEW_UI_TOUR_BRIDGE_H_
#define QWIDGET_NEW_UI_TOUR_BRIDGE_H_

#include <QVariant>
#include <QWidget>

class TourOverlay;

// 外部驱动桥（funq 等）：脚本按控件路径请求高亮，不需要点页面按钮。
//
// 它是主窗口下 0 尺寸的普通子控件：被父窗口带着显示，但不占布局、
// 不接收鼠标，也不会像 Tool 窗口那样在屏幕上留一块透明区域。
// funq 要求控件可见，槽一个 QVariant 进一个 QVariant 出。
class TourBridge : public QWidget {
    Q_OBJECT
public:
    explicit TourBridge(QWidget* host);
    ~TourBridge() override;

    // 入参 {"path", "title", "text"} 或 {"name", "title", "text"}：
    // path 用 funq 那样的完整路径，name 是 objectName（窗口内递归查找）。
    // 返回 {"ok", "message", "rect", "overlay"}；rect 是目标全局矩形。
    Q_INVOKABLE QVariant showHighlight(const QVariant& params);
    Q_INVOKABLE QVariant hideHighlight(const QVariant& params);

private:
    TourOverlay* EnsureOverlay();

    QWidget* host_ = nullptr;
    TourOverlay* overlay_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_TOUR_BRIDGE_H_
