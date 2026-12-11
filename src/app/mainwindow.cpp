#include "mainwindow.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "pages/about_page.h"
#include "pages/dashboard_page.h"
#include "pages/settings_page.h"
#include "ui/tabs/tabbar_style.h"
#include "ui/windowframe/titlebar.h"
#include "ui/windowframe/windowbutton.h"

#include <QCursor>
#include <QEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHoverEvent>
#include <QLabel>
#include <QPoint>
#include <QRect>
#include <QScreen>
#include <QStackedWidget>
#include <QStringList>
#include <QTabBar>
#include <QTimer>
#include <QVBoxLayout>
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

QWidget* MakePlaceholderPage(const QString& title, QWidget* parent) {
    auto* page = new QWidget(parent);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);
    auto* label = new QLabel(title, page);
    label->setObjectName(QStringLiteral("page-placeholder"));
    label->setAlignment(Qt::AlignCenter);
    layout->addWidget(label);
    return page;
}

// 标签条：固定标签、不带关闭按钮；位置（顶部 / 左侧）由配置决定
void ConfigureTabBar(QTabBar* bar, bool at_left) {
    bar->setObjectName(QStringLiteral("main-tabs"));
    bar->setShape(at_left ? QTabBar::RoundedWest : QTabBar::RoundedNorth);
    bar->setMovable(false);
    bar->setTabsClosable(false);
    bar->setExpanding(false);
    bar->setStyle(CreateTabBarStyle(bar));
    ApplyTabBarPalette(bar, !at_left);
}

}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setAttribute(Qt::WA_DontCreateNativeAncestors);

    InstallWindowAgent();

    // 标签位置由配置决定，只存在一个标签条：顶部 Chrome 风格或左侧竖排
    const QString tab_position = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigTabPosition),
                                                                        QString::fromLatin1(kConfigTabPositionDefault));
    const bool tabs_at_left = tab_position == QLatin1String(kAppearanceTabPositionLeft);

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* tabs = new QTabBar(central);
    ConfigureTabBar(tabs, tabs_at_left);

    auto* stack = new QStackedWidget(central);
    stack->setObjectName(QStringLiteral("content-stack"));

    constexpr int kBookingsIndex = 2;
    stack->addWidget(MakePlaceholderPage(QStringLiteral("首页"), stack));
    stack->addWidget(MakePlaceholderPage(QStringLiteral("费率方案"), stack));
    stack->addWidget(new DashboardPage(stack));
    stack->addWidget(MakePlaceholderPage(QStringLiteral("公寓"), stack));
    stack->addWidget(MakePlaceholderPage(QStringLiteral("定价"), stack));
    stack->addWidget(MakePlaceholderPage(QStringLiteral("支持"), stack));
    stack->addWidget(new AboutPage(stack));
    stack->addWidget(new SettingsPage(stack));

    const QStringList page_titles = {
        QStringLiteral("首页"), QStringLiteral("费率方案"), QStringLiteral("预订"), QStringLiteral("公寓"),
        QStringLiteral("定价"), QStringLiteral("支持"),     QStringLiteral("关于"), QStringLiteral("设置"),
    };
    for (const QString& title : page_titles) {
        tabs->addTab(title);
    }

    connect(tabs, &QTabBar::currentChanged, stack, &QStackedWidget::setCurrentIndex);
    tabs->setCurrentIndex(kBookingsIndex);
    stack->setCurrentIndex(kBookingsIndex);

    if (tabs_at_left) {
        auto* content = new QWidget(central);
        auto* content_layout = new QHBoxLayout(content);
        content_layout->setContentsMargins(0, 0, 0, 0);
        content_layout->setSpacing(0);
        content_layout->addWidget(tabs);
        content_layout->addWidget(stack, 1);
        root->addWidget(content, 1);
    } else {
        root->addWidget(tabs);
        root->addWidget(stack, 1);
    }
    setCentralWidget(central);

    setWindowTitle(QStringLiteral("qwidget_new_ui"));
    resize(1180, 760);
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
