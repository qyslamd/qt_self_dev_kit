#ifndef QWIDGET_NEW_UI_SHARED_THEME_MANAGER_H_
#define QWIDGET_NEW_UI_SHARED_THEME_MANAGER_H_

#include "qt_self_dev_kit_export.h"
#include "theme/theme_style.h"

#include <QObject>
#include <QString>

// 应用级主题管理器：唯一负责监听主题相关配置与系统主题变化、合并刷新请求、
// 对 qApp 应用一次全局 ThemePalette，并广播 ThemeApplied。
// 窗口壳只订阅 ThemeApplied 刷新自身局部表现，不再直接写全局主题。
class QT_SELF_DEV_KIT_API ThemeManager : public QObject {
    Q_OBJECT
public:
    static ThemeManager& Instance();

    // 在 QApplication 和 ConfigManager 就绪、样式提供者注册完成后调用一次；
    // 初始化资源与监听并立即应用一次全局主题；重复调用无副作用。
    void Install();

    // 请求刷新全局主题；同一事件循环内的多次请求合并为一次。
    void Refresh();

    // 当前已经应用的 palette（未安装时返回当前解析结果）
    const theme_style::ThemePalette& Palette() const;

Q_SIGNALS:
    void ThemeApplied(const theme_style::ThemePalette& palette);

private:
    explicit ThemeManager(QObject* parent = nullptr);
    ~ThemeManager() override;

    void ApplyNow();
    void OnConfigChanged(const QString& key);
    void OnSystemInfoChanged();

    bool installed_ = false;
    bool refresh_pending_ = false;
    theme_style::ThemePalette palette_;
};

#endif  // QWIDGET_NEW_UI_SHARED_THEME_MANAGER_H_
