#include "mainwindow.h"

#include "pages/dashboard_page.h"
#include "ui/sidebar/sidebar.h"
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

}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setAttribute(Qt::WA_DontCreateNativeAncestors);

    InstallWindowAgent();

    auto* central = new QWidget(this);
    auto* layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto* sidebar = new SideBar(central);
    auto* stack = new QStackedWidget(central);

    constexpr int kBookingsIndex = 2;
    stack->addWidget(MakePlaceholderPage(QStringLiteral("首页"), stack));
    stack->addWidget(MakePlaceholderPage(QStringLiteral("费率方案"), stack));
    stack->addWidget(new DashboardPage(stack));
    stack->addWidget(MakePlaceholderPage(QStringLiteral("公寓"), stack));
    stack->addWidget(MakePlaceholderPage(QStringLiteral("定价"), stack));
    stack->addWidget(MakePlaceholderPage(QStringLiteral("支持"), stack));
    stack->addWidget(MakePlaceholderPage(QStringLiteral("退出登录"), stack));

    sidebar->AddNavItem(QStringLiteral(":/icons/home.svg"), QStringLiteral("首页"), QStringLiteral("nav-home"));
    sidebar->AddNavItem(QStringLiteral(":/icons/rate.svg"), QStringLiteral("费率方案"), QStringLiteral("nav-rate"));
    sidebar->AddNavItem(QStringLiteral(":/icons/bookings.svg"), QStringLiteral("预订"), QStringLiteral("nav-bookings"));
    sidebar->AddNavItem(QStringLiteral(":/icons/apartments.svg"), QStringLiteral("公寓"),
                        QStringLiteral("nav-apartments"));
    sidebar->AddNavItem(QStringLiteral(":/icons/pricing.svg"), QStringLiteral("定价"), QStringLiteral("nav-pricing"));
    sidebar->AddNavItem(QStringLiteral(":/icons/support.svg"), QStringLiteral("支持"), QStringLiteral("nav-support"));
    sidebar->AddNavItem(QStringLiteral(":/icons/logout.svg"), QStringLiteral("退出登录"), QStringLiteral("nav-logout"));

    connect(sidebar, &SideBar::NavigationChanged, stack, &QStackedWidget::setCurrentIndex);
    sidebar->SetCurrentIndex(kBookingsIndex);
    stack->setCurrentIndex(kBookingsIndex);

    layout->addWidget(sidebar);
    layout->addWidget(stack, 1);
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
