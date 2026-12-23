#ifndef QWIDGET_NEW_UI_SHARED_SYSTEM_THEME_H_
#define QWIDGET_NEW_UI_SHARED_SYSTEM_THEME_H_

#include "qt_self_dev_kit_export.h"

#include <QColor>
#include <QObject>
#include <QPalette>

class QApplication;
class QEvent;

namespace system_theme {

// 系统主题信息：深浅、强调色、Windows 标题栏是否使用强调色
struct Info {
    bool dark = false;
    bool window_frame_colorized = false;
    QColor accent;
};

// 在第一次覆盖 app palette 前调用：保存平台给的原始系统调色板
QT_SELF_DEV_KIT_API void CaptureBasePalette(QApplication& app);
QT_SELF_DEV_KIT_API const QPalette& BasePalette();

// 当前系统主题信息（Windows 走 QWK StyleAgent；Linux 等回退到系统 palette）
QT_SELF_DEV_KIT_API Info CurrentInfo();

// 常驻通知器：唯一持有 QWK::StyleAgent；Linux/Unix 下监听 palette/theme 事件兜底
class QT_SELF_DEV_KIT_API Watcher : public QObject {
    Q_OBJECT
public:
    static Watcher& Instance();
    Info ReadCurrent() const;
    void SetApplyingStyleSheet(bool applying);

signals:
    void SystemInfoChanged();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    explicit Watcher(QObject* parent = nullptr);
    ~Watcher() override = default;

    void OnPlatformChanged();

    QObject* agent_ = nullptr;  // QWK::StyleAgent
    bool applying_style_sheet_ = false;
    bool has_last_ = false;
    Info last_info_;
};

// 套样式表期间屏蔽由我们自己的 app.setPalette 触发的 palette 事件
QT_SELF_DEV_KIT_API void SetApplyingStyleSheet(bool applying);

}  // namespace system_theme

#endif  // QWIDGET_NEW_UI_SHARED_SYSTEM_THEME_H_
