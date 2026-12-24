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

    // 按当前 ThemePalette 刷新本窗口的功能区样式与代码绘制颜色（不写全局主题）。
    // 构造时及 ThemeManager::ThemeApplied 时自动调用；应用在 qApp 上重设样式表后
    // 应让 ThemeManager 重新应用主题，再调用本方法刷新本地。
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
