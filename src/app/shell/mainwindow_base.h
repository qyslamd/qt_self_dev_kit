#ifndef QWIDGET_NEW_UI_MAINWINDOW_BASE_H_
#define QWIDGET_NEW_UI_MAINWINDOW_BASE_H_

#include "shell/banner.h"

#include <QIcon>
#include <QMainWindow>
#include <QString>
#include <QVariant>
#include <QVector>

class QFrame;
class QLabel;
class QPushButton;
class QStackedWidget;
class QTabBar;
class QToolButton;
class QVariantAnimation;
class QVBoxLayout;
class TabBarStyle;
class TabScrollFrame;
class TitleBar;

namespace QWK {
class WidgetWindowAgent;
}  // namespace QWK

// 无边框主窗口基类：窗口代理、标题栏、标签页、侧栏抽屉与重启提示都由这里管，
// 业务只负责用 AddPage 登记页面、需要时往标题栏塞控件
class MainWindowBase : public QMainWindow {
    Q_OBJECT
    // 只读状态快照：供 funq 断言主题、置顶与自定义光标是否真正生效
    Q_PROPERTY(bool darkTheme READ DarkTheme)
    Q_PROPERTY(QString chromeColor READ ChromeColor)
    Q_PROPERTY(bool alwaysOnTop READ AlwaysOnTop)
    Q_PROPERTY(bool customCursorActive READ CustomCursorActive)
    Q_PROPERTY(int customCursorSize READ CustomCursorSize)
    Q_PROPERTY(bool tabRipple READ TabRipple)
    Q_PROPERTY(QString windowMaterial READ WindowMaterial)
    Q_PROPERTY(bool backdropActive READ BackdropActive)
    Q_PROPERTY(QString backdropEffect READ BackdropEffect)
    Q_PROPERTY(QString uiFont READ UiFont)
    Q_PROPERTY(bool sidePanelDrawer READ SidePanelDrawer)
    Q_PROPERTY(QString tabPosition READ TabPosition)
public:
    explicit MainWindowBase(QWidget* parent = nullptr);
    ~MainWindowBase() override;

    bool DarkTheme() const;
    QString ChromeColor() const;
    bool AlwaysOnTop() const;
    bool CustomCursorActive() const;
    int CustomCursorSize() const;
    bool TabRipple() const;
    // 窗口材质：windowMaterial 是配置请求值（off / mica / acrylic），backdropActive 是原生材质实际生效，
    // backdropEffect 记录当前用的是 mica / acrylic-material / dwm-blur（空表示未启用）
    QString WindowMaterial() const;
    bool BackdropActive() const;
    QString BackdropEffect() const;
    // 当前实际生效的界面字体族名（随包字体或系统默认），供 funq 断言
    QString UiFont() const;
    // 侧栏当前是否作为悬浮抽屉盖在内容上（未固定且展开）
    bool SidePanelDrawer() const;
    // 标签位置：top / left / right
    QString TabPosition() const;

    // 业务页面：按调用顺序进标签条；page 交给本窗口管理。
    // 第一个页面是首页，始终存在且不可关闭（拖动标签后仍按对象识别）。
    // wrap_scroll 为 false 时页面直接铺满内容区，不再套外层滚动容器
    void AddPage(const QString& title, QWidget* page, const QIcon& icon = QIcon(), bool wrap_scroll = true);
    // 关掉一个页面：摘掉标签、从栈里移除并 deleteLater。
    // 关的是当前页时先回到首页，避免栈里出现空位
    void RemovePage(QWidget* page);
    // funq 用：page 传页面 objectName、标题或下标（首页不能关），返回是否关掉
    Q_INVOKABLE QVariant RemovePage(const QVariant& page);
    int PageCount() const;
    QWidget* PageAt(int index) const;
    int CurrentPage() const;
    void SetCurrentPage(int index);

    // 标题栏：扩展区里的控件会放行鼠标事件，可以直接放业务按钮
    void AddTitleBarWidget(QWidget* widget);
    void SetTitleVisible(bool visible);

    // 标签条与页面栈：确需自定义时再动，常规扩展走 AddPage 即可
    QTabBar* TabBar() const;
    // 外部驱动（演示脚本）用：第 index 个标签在标签条里的矩形，标签条局部坐标
    Q_INVOKABLE QVariant TabRect(const QVariant& index) const;
    QStackedWidget* PageStack() const;

    // 窗口级横幅：调用方只描述内容，位置与排序由配置和 BannerHost 决定。
    // 同 id 再 Add 就是更新
    void AddBanner(const BannerSpec& spec);
    void RemoveBanner(const QString& id);
    // funq 用：invokeMethod 固定按 QVariant 传参与取返回，所以单独开一个重载
    Q_INVOKABLE QVariant RemoveBanner(const QVariant& id);
    // funq 用：params 是 {id, text, kind} 的 map，kind 取 info/warning/action
    Q_INVOKABLE QVariant AddBanner(const QVariant& params);
    // funq 用：funq 无法投递 Enter/Leave，测试侧栏悬停抽屉时由这里补事件
    Q_INVOKABLE QVariant HoverSidePanel(const QVariant& hovered);
    // funq 用：call_slot 只支持单个 QVariant 入参，调不了无参的 showNormal
    Q_INVOKABLE QVariant RestoreWindow(const QVariant& unused);

signals:
    // 页面被关闭（已经脱离标签与页面栈，随后会被销毁）
    void PageRemoved(QWidget* page);

protected:
    void changeEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;

    // 重建标签条与布局（标签位置切换时自动调用），页面本身不重建
    void RebuildUi();

private:
    struct PageEntry {
        QString title;
        QIcon icon;
        QWidget* widget = nullptr;
        // 页面外面套的滚动容器：页面最小高度不再撑住整个窗口
        QWidget* scroll = nullptr;
    };

    void InstallWindowAgent();
    void ToggleFullScreen();
    void UpdateFullScreenChrome();
    void BuildUi();
    void ShowRestartBar();
    void PerformRestart();
    void LayoutSidePanel();
    // 内容列在侧栏一侧给浮层让出的宽度
    void UpdateContentInset(int width);
    // 统一计算内容列四边留白：侧栏占位 + 普通窗口的 1px 画布边框
    void UpdateContentMargins();
    // 侧栏顶部的固定按钮：固定时是 pin，悬停抽屉时是 un_pin
    void UpdateSidePinIcon();
    // 未固定且展开成悬浮抽屉时，侧栏需要不透明底盖住下面的内容
    void UpdateSidePanelDrawerProperty(int width);
    // 按配置把横幅组插到内容列的顶部或底部，并更新组内方向
    void ApplyBannerPlacement();
    void AnimateSidePanel(int target_width);
    void SetTabPosition(const QString& position);
    void ToggleSidePanel();
    // 显式传标签条：重建期间成员 tabs_ 还指着旧对象/为空，不能依赖它
    // 按当前配置重套样式表，并刷新依赖配色的位图
    void ApplyAppearance();
    // 读配置并套用原生窗口材质（云母 / 亚克力，失败或 Win10 退回模糊背景）
    void ApplyWindowMaterial();
    void UpdateTabIcons(QTabBar* bar = nullptr);
    // 首页在 pages_ 里的当前下标（拖动标签后不再是 0）
    int HomePageIndex() const;
    // 给非首页的标签挂自绘关闭按钮，并同步每个标签的完整标题提示；重建与新增页面后各调一次
    void UpdateCloseButtons(QTabBar* bar);
    // 关闭按钮自己管几何：贴标签右边、垂直居中
    void RepositionCloseButtons(QTabBar* bar);
    bool HasBanner() const;

private:
    QWK::WidgetWindowAgent* window_agent_ = nullptr;
    // 系统深浅色变化的监听：只有配置是 system 时才重套样式表
    TitleBar* title_bar_ = nullptr;
    QWidget* central_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    QTabBar* tabs_ = nullptr;
    // 主标签条的样式对象：切外观时直接替换它持有的外观，不走全局单例
    TabBarStyle* tab_style_ = nullptr;
    TabScrollFrame* tab_scroll_ = nullptr;
    // 横幅容器：跨布局重建存活，增删与排序都交给它
    BannerHost* banner_host_ = nullptr;
    BannerAnchor banner_anchor_ = BannerAnchor::kTop;
    BannerGrowth banner_growth_ = BannerGrowth::kDown;
    // 标签上的自绘关闭按钮，按创建顺序记账，避免按类型查找
    QList<QWidget*> close_buttons_;
    QVector<PageEntry> pages_;
    // 第一个 AddPage 的页面：常驻且不可关闭，拖动标签后仍按对象认
    QWidget* home_page_ = nullptr;
    int current_page_ = 0;
    QWidget* side_panel_ = nullptr;
    QToolButton* side_pin_button_ = nullptr;
    // 内容列的布局：横幅和页面栈都在里面，四边留白统一由 UpdateContentMargins 计算
    QVBoxLayout* content_layout_ = nullptr;
    int content_side_inset_ = 0;
    QVariantAnimation* side_animation_ = nullptr;
    bool side_pinned_ = true;
    // 竖标签停靠在哪一侧；顶部模式为 false
    bool side_panel_at_right_ = false;
    QString tab_position_ = QStringLiteral("top");
    // 动画期间是否让布局占位跟着面板走：固定展开/收起时跟，悬停抽屉时不跟
    bool side_reserving_ = false;
    // 进入全屏前是否最大化：退出全屏按原状态恢复
    bool fullscreen_was_maximized_ = false;
    QString window_material_ = QStringLiteral("off");
    // 上一次实际套进样式表的材质档位：mica/acrylic 切换时 backdrop 仍然为真，也要重套样式
    QString applied_material_ = QStringLiteral("off");
    bool backdrop_active_ = false;
    QString backdrop_effect_;
};

#endif  // QWIDGET_NEW_UI_MAINWINDOW_BASE_H_
