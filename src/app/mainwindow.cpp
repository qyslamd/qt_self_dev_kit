#include "mainwindow.h"

#include "pages/about_page.h"
#include "pages/settings_page.h"
#include "pages/tetris_page.h"

#include <QIcon>
#include <QLabel>
#include <QVBoxLayout>

namespace {

// 首页暂时留白：换成实际业务页面时，把这里替换成自己的 QWidget 即可
QWidget* MakeHomePage(QWidget* parent) {
    auto* page = new QWidget(parent);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);
    auto* label = new QLabel(QStringLiteral("首页"), page);
    label->setObjectName(QStringLiteral("page-placeholder"));
    label->setAlignment(Qt::AlignCenter);
    layout->addWidget(label);
    return page;
}

}  // namespace

MainWindow::MainWindow(QWidget* parent) : MainWindowBase(parent) {
    setWindowTitle(QStringLiteral("qwidget_new_ui"));
    resize(1180, 760);

    AddPage(QStringLiteral("首页"), MakeHomePage(this), QIcon(QStringLiteral(":/icons/home.svg")));
    AddPage(QStringLiteral("俄罗斯方块"), new TetrisPage(this), QIcon(QStringLiteral(":/icons/tetris.svg")));
    AddPage(QStringLiteral("关于"), new AboutPage(this), QIcon(QStringLiteral(":/icons/info.svg")));
    AddPage(QStringLiteral("设置"), new SettingsPage(this), QIcon(QStringLiteral(":/icons/settings.svg")));
}

MainWindow::~MainWindow() = default;
