#include "mainwindow.h"

#include "pages/about/about_page.h"
#include "pages/gallery/style_gallery_page.h"
#include "pages/guide/guide_page.h"
#include "pages/guide/tour_bridge.h"
#include "pages/home/home_page.h"
#include "pages/settings/settings_page.h"
#include "pages/tetris/tetris_page.h"
#include "pages/toast/toast_page.h"
#include "pages/toolbox/toolbox_page.h"

#include <QList>

MainWindow::MainWindow(QWidget* parent) : MainWindowBase(parent) {
    setWindowTitle(QStringLiteral("qwidget_new_ui"));
    resize(1180, 760);

    // 页面清单只管"怎么造"；建出来的实例由 open_pages_ 记账，关掉时删掉
    specs_ = {
        {QStringLiteral("guide"), QStringLiteral("引导演示"),
         QStringLiteral("聚光灯遮罩加气泡提示；几何是纯函数，可以单独测。"), QIcon(QStringLiteral(":/icons/guide.svg")),
         [this]() { return new GuidePage(this); }},
        {QStringLiteral("toolbox"), QStringLiteral("控件工具箱"),
         QStringLiteral("自绘开关、悬停按钮、无阴影下拉，配色全部取自 QPalette。"),
         QIcon(QStringLiteral(":/icons/toolbox.svg")), [this]() { return new ToolboxPage(this); }},
        {QStringLiteral("toast"), QStringLiteral("Toast 浮层"),
         QStringLiteral("挂在主窗口上的临时提示，淡入淡出、自动消失。"), QIcon(QStringLiteral(":/icons/toast.svg")),
         [this]() { return new ToastPage(this); }},
        {QStringLiteral("tetris"), QStringLiteral("俄罗斯方块"),
         QStringLiteral("纯模型加自绘棋盘；固定种子时可以用 funq 自动对局。"),
         QIcon(QStringLiteral(":/icons/tetris.svg")), [this]() { return new TetrisPage(this); }},
        {QStringLiteral("gallery"), QStringLiteral("样式墙"),
         QStringLiteral("底座样式表覆盖到的控件总览，右侧同步显示对应的 QSS 原文。"),
         QIcon(QStringLiteral(":/icons/toolbox.svg")), [this]() { return new StyleGalleryPage(this); }},
        {QStringLiteral("about"), QStringLiteral("关于"), QStringLiteral("版本、Qt 版本与半色调字标。"),
         QIcon(QStringLiteral(":/icons/info.svg")), [this]() { return new AboutPage(this); }},
        {QStringLiteral("settings"), QStringLiteral("设置"), QStringLiteral("主题、强调色、界面缩放与调试服务。"),
         QIcon(QStringLiteral(":/icons/settings.svg")), [this]() { return new SettingsPage(this); }},
    };

    QList<HomePageEntry> entries;
    for (const PageSpec& spec : specs_) {
        entries.append(HomePageEntry{spec.id, spec.title, spec.description, spec.icon});
    }
    // 外部驱动桥常驻：脚本可以高亮任意控件，和引导页开没开无关
    new TourBridge(this);

    auto* home = new HomePage(entries, this);
    AddPage(QStringLiteral("首页"), home, QIcon(QStringLiteral(":/icons/home.svg")));
    connect(home, &HomePage::PageRequested, this, &MainWindow::OpenPage);

    // 页面被叉掉时把账本里的记录清掉，下次点卡片重新构造
    connect(this, &MainWindowBase::PageRemoved, this, [this](QWidget* page) {
        for (auto it = open_pages_.begin(); it != open_pages_.end(); ++it) {
            if (it.value() == page) {
                open_pages_.erase(it);
                break;
            }
        }
    });
}

MainWindow::~MainWindow() = default;

void MainWindow::OpenPage(const QString& id) {
    // 已经开着就切过去，不重复造
    if (QWidget* opened = open_pages_.value(id, nullptr)) {
        for (int i = 0; i < PageCount(); ++i) {
            if (PageAt(i) == opened) {
                SetCurrentPage(i);
                return;
            }
        }
        open_pages_.remove(id);
    }

    for (const PageSpec& spec : specs_) {
        if (spec.id != id || !spec.create) {
            continue;
        }
        QWidget* page = spec.create();
        if (page == nullptr) {
            return;
        }
        AddPage(spec.title, page, spec.icon);
        open_pages_.insert(id, page);
        SetCurrentPage(PageCount() - 1);
        return;
    }
}
