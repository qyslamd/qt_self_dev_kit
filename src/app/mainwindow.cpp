#include "mainwindow.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "pages/about_page.h"
#include "pages/settings_page.h"
#include "style/style_sheet.h"
#include "ui/tabs/tabbar_style.h"
#include "ui/windowframe/titlebar.h"
#include "ui/windowframe/windowbutton.h"

#include <QColor>
#include <QCursor>
#include <QEvent>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHoverEvent>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPoint>
#include <QProcess>
#include <QPushButton>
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

// 把白色描边图标染成指定颜色（选中/未选中用不同色）
QPixmap TintPixmap(const QPixmap& source, const QColor& color) {
    QPixmap result(source.size());
    result.fill(Qt::transparent);
    QPainter painter(&result);
    painter.drawPixmap(0, 0, source);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(result.rect(), color);
    return result;
}

// 标签条：固定标签、不带关闭按钮；位置（顶部 / 左侧）由配置决定
void ConfigureTabBar(QTabBar* bar, bool at_left) {
    bar->setObjectName(QStringLiteral("main-tabs"));
    bar->setShape(at_left ? QTabBar::RoundedWest : QTabBar::RoundedNorth);
    bar->setMovable(true);
    bar->setTabsClosable(false);
    bar->setExpanding(false);
    bar->setStyle(CreateTabBarStyle(bar));
    ApplyTabBarPalette(bar);
}

}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setAttribute(Qt::WA_DontCreateNativeAncestors);

    InstallWindowAgent();
    BuildUi();

    // 标签位置即时生效：配置一变就重建中央区。延后一拍执行，
    // 避免在设置页自己的信号栈里把它删掉
    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        if (key == QLatin1String(kConfigTabPosition)) {
            QTimer::singleShot(0, this, &MainWindow::RebuildUi);
        }
    });

    setWindowTitle(QStringLiteral("qwidget_new_ui"));
    resize(1180, 760);
}

void MainWindow::BuildUi() {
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

    // 只保留三页：首页、关于、设置（最后两页固定）
    stack->addWidget(MakePlaceholderPage(QStringLiteral("首页"), stack));
    stack->addWidget(new AboutPage(stack));
    stack->addWidget(new SettingsPage(stack));

    const QStringList page_titles = {
        QStringLiteral("首页"),
        QStringLiteral("关于"),
        QStringLiteral("设置"),
    };
    for (const QString& title : page_titles) {
        tabs->addTab(title);
    }

    connect(tabs, &QTabBar::currentChanged, stack, &QStackedWidget::setCurrentIndex);

    // 标签可拖动：顺序变了要把页面按新索引搬过去，并保持当前页不变
    connect(tabs, &QTabBar::tabMoved, this, [tabs, stack](int from, int to) {
        QWidget* page = stack->widget(from);
        if (page == nullptr) {
            return;
        }
        QWidget* current = stack->currentWidget();
        stack->removeWidget(page);
        stack->insertWidget(to, page);
        if (current != nullptr) {
            stack->setCurrentWidget(current);
        }
        stack->setCurrentIndex(tabs->currentIndex());
    });

    const int page = qBound(0, current_page_, stack->count() - 1);
    tabs->setCurrentIndex(page);
    stack->setCurrentIndex(page);

    // 顶部/左侧都带图标：未选白描边，选中染成主色
    const AccentPalette accent = CurrentAccentPalette();
    const QStringList icon_paths = {
        QStringLiteral(":/icons/home.svg"),
        QStringLiteral(":/icons/info.svg"),
        QStringLiteral(":/icons/settings.svg"),
    };
    const auto update_icons = [tabs, icon_paths, accent](int current) {
        for (int i = 0; i < tabs->count(); ++i) {
            const QColor color = (i == current) ? accent.accent : accent.text;
            const QPixmap base = QIcon(icon_paths.at(i)).pixmap(16, 16);
            tabs->setTabIcon(i, QIcon(TintPixmap(base, color)));
        }
    };
    connect(tabs, &QTabBar::currentChanged, this, update_icons);
    update_icons(tabs->currentIndex());
    if (tabs_at_left) {
        tabs->setFixedWidth(190);
    }

    if (tabs_at_left) {
        // 竖标签条只占自己需要的高度，套一层主色底板让它铺满整列
        auto* side = new QWidget(central);
        side->setObjectName(QStringLiteral("tab-side-panel"));
        side->setFixedWidth(190);
        auto* side_layout = new QVBoxLayout(side);
        side_layout->setContentsMargins(0, 0, 0, 0);
        side_layout->setSpacing(0);
        side_layout->addWidget(tabs);
        side_layout->addStretch(1);

        auto* content = new QWidget(central);
        auto* content_layout = new QHBoxLayout(content);
        content_layout->setContentsMargins(0, 0, 0, 0);
        content_layout->setSpacing(0);
        content_layout->addWidget(side);
        content_layout->addWidget(stack, 1);
        root->addWidget(content, 1);
    } else {
        root->addWidget(tabs);
        root->addWidget(stack, 1);
    }

    // setCentralWidget 会删掉旧的中央区（连同旧的标签条/页面），
    // 指针必须在删除之后再更新
    setCentralWidget(central);
    central_ = central;
    tabs_ = tabs;
    stack_ = stack;
    BuildRestartBar(central);
}

void MainWindow::RebuildUi() {
    if (tabs_ != nullptr) {
        current_page_ = tabs_->currentIndex();
    }
    BuildUi();
}

void MainWindow::BuildRestartBar(QWidget* central) {
    // 浮在中央区底部，不塞进布局：多包一层容器会改变标签页/页面栈的父链
    restart_bar_ = new QFrame(central);
    restart_bar_->setObjectName(QStringLiteral("restartHintBar"));
    auto* layout = new QHBoxLayout(restart_bar_);
    layout->setContentsMargins(16, 8, 16, 8);
    layout->setSpacing(10);

    auto* text = new QLabel(QStringLiteral("有设置需要重启才能生效"), restart_bar_);
    text->setObjectName(QStringLiteral("restartHintText"));
    layout->addWidget(text);
    layout->addStretch();

    restart_now_button_ = new QPushButton(QStringLiteral("立即重启"), restart_bar_);
    restart_now_button_->setObjectName(QStringLiteral("restartNowButton"));
    restart_now_button_->setCursor(Qt::PointingHandCursor);
    restart_later_button_ = new QPushButton(QStringLiteral("稍后"), restart_bar_);
    restart_later_button_->setObjectName(QStringLiteral("restartLaterButton"));
    restart_later_button_->setCursor(Qt::PointingHandCursor);
    layout->addWidget(restart_now_button_);
    layout->addWidget(restart_later_button_);

    restart_bar_->hide();
    central->installEventFilter(this);

    connect(restart_later_button_, &QPushButton::clicked, restart_bar_, &QWidget::hide);
    connect(restart_now_button_, &QPushButton::clicked, this, &MainWindow::PerformRestart);
    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        for (const char* item : kConfigRestartRequiredKeys) {
            if (key == QLatin1String(item)) {
                ShowRestartBar();
                return;
            }
        }
    });
}

void MainWindow::LayoutRestartBar() {
    if (restart_bar_ == nullptr) {
        return;
    }
    QWidget* central = restart_bar_->parentWidget();
    if (central == nullptr) {
        return;
    }
    const int height = restart_bar_->sizeHint().height();
    restart_bar_->setGeometry(0, central->height() - height, central->width(), height);
    restart_bar_->raise();
}

void MainWindow::ShowRestartBar() {
    LayoutRestartBar();
    restart_bar_->show();
    restart_bar_->raise();
}

void MainWindow::PerformRestart() {
    // ConfigManager::set 只写 QSettings 缓冲，新进程会赶在前面读 INI，先落盘
    ConfigManager::instance().sync();
    if (!QProcess::startDetached(QCoreApplication::applicationFilePath(), QCoreApplication::arguments().mid(1))) {
        QMessageBox::warning(this, QStringLiteral("重启失败"), QStringLiteral("未能启动新的进程，程序继续运行。"));
        return;
    }
    close();
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    if (restart_bar_ != nullptr && watched == restart_bar_->parentWidget() && event->type() == QEvent::Resize) {
        LayoutRestartBar();
    }
    return QMainWindow::eventFilter(watched, event);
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
