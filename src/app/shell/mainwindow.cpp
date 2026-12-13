#include "mainwindow.h"

#include "pages/about/about_page.h"
#include "pages/gallery/style_gallery_page.h"
#include "pages/guide/guide_page.h"
#include "pages/home/home_page.h"
#include "pages/settings/settings_page.h"
#include "pages/tetris/tetris_page.h"
#include "pages/toast/toast_page.h"
#include "pages/toolbox/toolbox_page.h"

#include <QIcon>

MainWindow::MainWindow(QWidget* parent) : MainWindowBase(parent) {
    setWindowTitle(QStringLiteral("qwidget_new_ui"));
    resize(1180, 760);

    AddPage(QStringLiteral("首页"), new HomePage(this), QIcon(QStringLiteral(":/icons/home.svg")));
    AddPage(QStringLiteral("引导演示"), new GuidePage(this), QIcon(QStringLiteral(":/icons/guide.svg")));
    AddPage(QStringLiteral("控件工具箱"), new ToolboxPage(this), QIcon(QStringLiteral(":/icons/toolbox.svg")));
    AddPage(QStringLiteral("Toast 浮层"), new ToastPage(this), QIcon(QStringLiteral(":/icons/toast.svg")));
    AddPage(QStringLiteral("俄罗斯方块"), new TetrisPage(this), QIcon(QStringLiteral(":/icons/tetris.svg")));
    AddPage(QStringLiteral("样式墙"), new StyleGalleryPage(this), QIcon(QStringLiteral(":/icons/toolbox.svg")));
    AddPage(QStringLiteral("关于"), new AboutPage(this), QIcon(QStringLiteral(":/icons/info.svg")));
    AddPage(QStringLiteral("设置"), new SettingsPage(this), QIcon(QStringLiteral(":/icons/settings.svg")));
}

MainWindow::~MainWindow() = default;
