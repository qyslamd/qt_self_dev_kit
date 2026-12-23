#ifndef QWIDGET_NEW_UI_SHELL_RIBBON_MAIN_WINDOW_BASE_H_
#define QWIDGET_NEW_UI_SHELL_RIBBON_MAIN_WINDOW_BASE_H_

#include "SARibbonMainWindow.h"
#include "qt_self_dev_kit_export.h"

#include <QScopedPointer>

class RibbonMainWindowBasePrivate;

// 第二种窗口壳：基于 SARibbon 的功能区主窗口。
// 只负责 SARibbon 资源/翻译初始化、主题适配与刷新；分类、面板、动作和中央内容
// 由应用层通过 ribbonBar() 和公共 SARibbon 头自行建立。不继承 MainWindowBase。
class QT_SELF_DEV_KIT_API RibbonMainWindowBase : public SARibbonMainWindow {
    Q_OBJECT
    Q_PROPERTY(QString windowMaterial READ WindowMaterial)
    Q_PROPERTY(bool backdropActive READ BackdropActive)
    Q_PROPERTY(QString backdropEffect READ BackdropEffect)
public:
    explicit RibbonMainWindowBase(QWidget* parent = nullptr,
                                  SARibbonMainWindowStyles style = SARibbonMainWindowStyleFlag::UseRibbonMenuBar |
                                                                   SARibbonMainWindowStyleFlag::UseRibbonFrame,
                                  const Qt::WindowFlags flags = Qt::WindowFlags());
    ~RibbonMainWindowBase() override;

    // 按当前主题/主题色重套应用样式表与功能区专属样式。构造时自动调用；
    // 主题、主题色、界面字体或系统深浅色变化时也会自动刷新。
    // 应用在 qApp 上再次 setStyleSheet 后可以手动调用它以让功能区样式重新生效。
    void ApplyRibbonAppearance();

    // 窗口材质：windowMaterial 是配置请求值（off / mica / acrylic），backdropActive 是原生材质实际生效，
    // backdropEffect 记录当前用的是 mica / acrylic-material / dwm-blur（空表示未启用）
    QString WindowMaterial() const;
    bool BackdropActive() const;
    QString BackdropEffect() const;

protected:
    void showEvent(QShowEvent* event) override;

private:
    void ApplyWindowMaterial();

    QScopedPointer<RibbonMainWindowBasePrivate> d_ptr;
};

#endif  // QWIDGET_NEW_UI_SHELL_RIBBON_MAIN_WINDOW_BASE_H_
