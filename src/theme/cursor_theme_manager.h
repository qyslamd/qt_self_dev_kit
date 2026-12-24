#ifndef QWIDGET_NEW_UI_SHARED_CURSOR_THEME_MANAGER_H_
#define QWIDGET_NEW_UI_SHARED_CURSOR_THEME_MANAGER_H_

#include "qt_self_dev_kit_export.h"

#include <QCursor>
#include <QHash>
#include <QObject>

class QWidget;

// 全局自定义光标：把常用系统形状替换成 Naiwa 点阵主题。
// 只处理由本类改过的光标；关闭时恢复记录下来的系统形状。
// 移植自 eph205-new 的 CursorThemeManager，逻辑保持一致。
class QT_SELF_DEV_KIT_API CursorThemeManager : public QObject {
    Q_OBJECT
public:
    explicit CursorThemeManager(QObject* parent = nullptr);
    ~CursorThemeManager() override;

    // 在 QApplication 创建之后调用一次；读取配置并开始监听变更。
    void Install();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void OnConfigChanged(const QString& key);
    void ApplyEnabled(bool enabled);
    void RebuildCursors();
    void ApplyAll();
    void ApplyToWidget(QWidget* widget);
    void RestoreAll();
    void RestoreWidget(QWidget* widget);

    QHash<Qt::CursorShape, QCursor> cursors_;
    bool enabled_ = false;
    int size_px_ = 48;
};

#endif  // QWIDGET_NEW_UI_SHARED_CURSOR_THEME_MANAGER_H_
