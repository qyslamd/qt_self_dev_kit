#include "mainwindow.h"

#include "common/common.h"
#include "style/style_sheet.h"
#include "ui/tabs/tabbar_style.h"
#include "ui/windowframe/titlebar.h"
#include "ui/windowframe/windowbutton.h"

#include <QColor>
#include <QCursor>
#include <QEvent>
#include <QGuiApplication>
#include <QHoverEvent>
#include <QIcon>
#include <QLabel>
#include <QPalette>
#include <QPoint>
#include <QRect>
#include <QScreen>
#include <QTabBar>
#include <QTabWidget>
#include <QTimer>
#include <QWKWidgets/widgetwindowagent.h>

namespace {

// 最大化按钮 clicked 触发窗口状态切换后，按钮会停在 hover 态直到鼠标移动；
// 主动补一个 Leave 事件把它复位
void EmulateLeaveEvent(QWidget* widget) {
    Q_ASSERT(widget);
    if (!widget) {
        return;
    }
    QTimer::singleShot(0, widget, [widget]() {
        const QScreen* screen = widget->screen();
        const QPoint global_pos = QCursor::pos(screen);
        if (QRect(widget->mapToGlobal(QPoint{0, 0}), widget->size()).contains(global_pos)) {
            return;
        }
        QCoreApplication::postEvent(widget, new QEvent(QEvent::Leave));
        if (widget->testAttribute(Qt::WA_Hover)) {
            const QPoint local_pos = widget->mapFromGlobal(global_pos);
            const QPoint old_pos;
            const Qt::KeyboardModifiers modifiers = QGuiApplication::keyboardModifiers();
            QCoreApplication::postEvent(widget, new QHoverEvent(QEvent::HoverLeave, local_pos, old_pos, modifiers));
        }
    });
}

}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setAttribute(Qt::WA_DontCreateNativeAncestors);

    InstallWindowAgent();

    auto* tabs = new QTabWidget(this);
    tabs->setObjectName(QStringLiteral("main-tabs"));
    tabs->setDocumentMode(true);
    tabs->setTabPosition(QTabWidget::North);

    const bool dark = IsDarkTheme();

    // 标签条用 qlitemd 移植过来的样式；样式自己画形状/文字，颜色从 palette 取
    auto* tab_bar = tabs->tabBar();
    tab_bar->setDrawBase(false);
    // 标签条背景用 palette 的 Window 色，不靠 QSS（自定义样式会绕开样式表）
    tab_bar->setAutoFillBackground(true);
    tab_bar->setStyle(CreateTabBarStyle(tab_bar));
    QPalette strip = tab_bar->palette();
    strip.setColor(QPalette::Window, dark ? QColor(0x26, 0x26, 0x29) : QColor(0xf7, 0xf7, 0xf9));
    strip.setColor(QPalette::Base, dark ? QColor(0x1e, 0x1e, 0x1e) : QColor(0xff, 0xff, 0xff));
    strip.setColor(QPalette::AlternateBase, dark ? QColor(0x2f, 0x2f, 0x33) : QColor(0xe8, 0xe8, 0xec));
    strip.setColor(QPalette::Mid, dark ? QColor(0x3a, 0x3a, 0x3e) : QColor(0xd0, 0xd0, 0xd4));
    strip.setColor(QPalette::Text, dark ? QColor(0xb8, 0xb8, 0xbd) : QColor(0x20, 0x21, 0x24));
    strip.setColor(QPalette::HighlightedText, dark ? QColor(0xff, 0xff, 0xff) : QColor(0x20, 0x21, 0x24));
    tab_bar->setPalette(strip);

    // 深色主题配白色图标，浅色主题配深色图标
    const QString icon_dir = dark ? QStringLiteral(":/tab") : QStringLiteral(":/tab/light");

    auto* home = new QLabel(tabs);
    home->setObjectName(QStringLiteral("content-label"));
    home->setAlignment(Qt::AlignCenter);
    home->setText(QString::fromStdString("hello from skeleton, version " + common::version_string()));
    tabs->addTab(home, QIcon(icon_dir + QStringLiteral("/home.svg")), QStringLiteral("主页"));

    auto* example = new QWidget(tabs);
    example->setObjectName(QStringLiteral("example-page"));
    tabs->addTab(example, QIcon(icon_dir + QStringLiteral("/example.svg")), QStringLiteral("示例"));

    setCentralWidget(tabs);

    setWindowTitle(QStringLiteral("qwidget_new_ui"));
    resize(900, 600);
}

MainWindow::~MainWindow() = default;

void MainWindow::AddTitleBarWidget(QWidget* widget) {
    if (!widget || !title_bar_) {
        return;
    }
    title_bar_->AddExtraWidget(widget);
    window_agent_->setHitTestVisible(widget, true);
}

void MainWindow::InstallWindowAgent() {
    window_agent_ = new QWK::WidgetWindowAgent(this);
    window_agent_->setup(this);

    title_bar_ = new TitleBar(this, this);
    window_agent_->setTitleBar(title_bar_);
    window_agent_->setHitTestVisible(title_bar_->pin_button(), true);
    window_agent_->setSystemButton(QWK::WindowAgentBase::Minimize, title_bar_->min_button());
    window_agent_->setSystemButton(QWK::WindowAgentBase::Maximize, title_bar_->max_button());
    window_agent_->setSystemButton(QWK::WindowAgentBase::Close, title_bar_->close_button());

    setMenuWidget(title_bar_);

    connect(title_bar_, &TitleBar::PinRequested, this, [this](bool pin) {
        if (isHidden() || isMinimized() || isMaximized() || isFullScreen()) {
            return;
        }
        setWindowFlag(Qt::WindowStaysOnTopHint, pin);
        show();
        title_bar_->pin_button()->setChecked(pin);
    });
    connect(title_bar_, &TitleBar::MinimizeRequested, this, &QWidget::showMinimized);
    connect(title_bar_, &TitleBar::MaximizeRequested, this, [this](bool max) {
        if (max) {
            showMaximized();
        } else {
            showNormal();
        }
        EmulateLeaveEvent(title_bar_->max_button());
    });
    connect(title_bar_, &TitleBar::CloseRequested, this, &QWidget::close);
}
