#ifndef QWIDGET_NEW_UI_PAGES_SETTINGS_FUNQ_DEMO_HUD_H_
#define QWIDGET_NEW_UI_PAGES_SETTINGS_FUNQ_DEMO_HUD_H_

#include <QStringList>
#include <QVariant>
#include <QWidget>

class QLabel;
class QPlainTextEdit;
class FunqDemoRunner;

// 演示浮层：钉在主窗口右下角的顶层小窗。
//
// 演示一开始探针就会切到别的页面，进度放在页面里必然被藏起来，所以它做成
// 独立顶层窗口：切到哪一页都看得见，同时兼任 funq 的回传口（探针调
// reportStatus 把每一步打上来）。
class FunqDemoHud : public QWidget {
    Q_OBJECT
public:
    explicit FunqDemoHud(QWidget* host);

    void Run();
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
    FunqDemoRunner* runner_ = nullptr;
    QLabel* status_ = nullptr;
    QPlainTextEdit* log_ = nullptr;
    QStringList lines_;
};

#endif  // QWIDGET_NEW_UI_PAGES_SETTINGS_FUNQ_DEMO_HUD_H_
