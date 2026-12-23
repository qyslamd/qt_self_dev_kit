#ifndef QWIDGET_NEW_UI_APP_FUNQ_DEMO_DEMO_HUD_H_
#define QWIDGET_NEW_UI_APP_FUNQ_DEMO_DEMO_HUD_H_

#include "funq_demo/demo_spec.h"

#include <QVariant>
#include <QWidget>

class QLabel;
class QPlainTextEdit;

namespace funq_demo {

class Runner;

// 演示进度浮层：钉在宿主窗口右下角的顶层小窗，显示进度与输出，同时兼任
// 外部脚本的回传口（脚本调 reportStatus 把每一步打上来）。
class Hud : public QWidget {
    Q_OBJECT
public:
    explicit Hud(QWidget* host, QWidget* parent = nullptr);

    void Run(const Spec& spec);
    bool IsRunning() const;

    // 入参 {"index", "text"}，返回 {"ok": true}
    Q_INVOKABLE QVariant reportStatus(const QVariant& params);

signals:
    void RunningChanged(bool running);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void AppendStatus(int index, const QString& text);
    void AppendOutput(const QString& text);
    void Finish(bool ok, const QString& detail);
    void Reposition();

    QWidget* host_ = nullptr;
    Runner* runner_ = nullptr;
    QLabel* status_ = nullptr;
    QPlainTextEdit* log_ = nullptr;
};

}  // namespace funq_demo

#endif  // QWIDGET_NEW_UI_APP_FUNQ_DEMO_DEMO_HUD_H_
