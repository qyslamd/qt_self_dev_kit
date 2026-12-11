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
#include <QEasingCurve>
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
#include <QStyle>
#include <QTabBar>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVariantAnimation>
#include <QWKWidgets/widgetwindowagent.h>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {

// 左侧竖标签的收起/展开尺寸；布局里只留窄活动栏的占位，面板浮在内容之上
constexpr int kSideRailWidth = 56;
constexpr int kSideExpandedWidth = 190;
constexpr int kSideAnimationMs = 180;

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
    // 旧标签条可能挂在标题栏或旧抽屉里，先摘下来再删；抽屉本身也要回收
    if (tabs_ != nullptr) {
        tabs_->setParent(nullptr);
        tabs_->deleteLater();
        tabs_ = nullptr;
    }
    if (side_panel_ != nullptr) {
        side_panel_->hide();
        side_panel_->deleteLater();
        side_panel_ = nullptr;
    }
    side_toggle_ = nullptr;
    side_spacer_ = nullptr;
    side_reserving_ = false;
    if (side_animation_ != nullptr) {
        side_animation_->stop();
        delete side_animation_;
        side_animation_ = nullptr;
    }

    // 标签位置由配置决定，只存在一个标签条：顶部 Chrome 风格或左侧竖排
    const QString tab_position = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigTabPosition),
                                                                        QString::fromLatin1(kConfigTabPositionDefault));
    const bool tabs_at_left = tab_position == QLatin1String(kAppearanceTabPositionLeft);

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* tabs = new QTabBar();
    ConfigureTabBar(tabs, tabs_at_left);

    auto* stack = new QStackedWidget();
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
        // 竖标签做成可收起的抽屉：布局里只占一条窄活动栏，面板从窗口顶边
        // 悬在标题栏和内容之上，展开时只动它自己的宽度
        title_bar_->SetTitleVisible(true);
        // 竖标签模式：标题栏也与左侧主色列同色，顶部连成一条
        title_bar_->setProperty("fullAccent", true);
        title_bar_->style()->unpolish(title_bar_);
        title_bar_->style()->polish(title_bar_);

        side_spacer_ = new QWidget(central);
        side_spacer_->setFixedWidth(side_pinned_ ? kSideExpandedWidth : kSideRailWidth);

        tabs->setMinimumWidth(0);
        tabs->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

        // 面板挂在中央区里：从标题栏下方开始，不占用标题栏
        side_panel_ = new QWidget(central);
        side_panel_->setObjectName(QStringLiteral("tab-side-panel"));
        side_panel_->setFixedWidth(side_pinned_ ? kSideExpandedWidth : kSideRailWidth);
        side_panel_->installEventFilter(this);

        auto* side_layout = new QVBoxLayout(side_panel_);
        side_layout->setContentsMargins(0, 0, 0, 0);
        side_layout->setSpacing(0);
        side_layout->addWidget(tabs);
        side_layout->addStretch(1);

        side_toggle_ = new QToolButton(side_panel_);
        side_toggle_->setObjectName(QStringLiteral("side-toggle"));
        side_toggle_->setText(side_pinned_ ? QStringLiteral("«") : QStringLiteral("»"));
        side_toggle_->setToolTip(QStringLiteral("收起/展开侧栏"));
        side_toggle_->setCursor(Qt::PointingHandCursor);
        side_layout->addWidget(side_toggle_);

        side_animation_ = new QVariantAnimation(this);
        side_animation_->setDuration(kSideAnimationMs);
        side_animation_->setEasingCurve(QEasingCurve::OutCubic);
        connect(side_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
            if (side_panel_ == nullptr) {
                return;
            }
            side_panel_->setFixedWidth(value.toInt());
            // 固定展开/收起时布局让位，内容跟着平移；悬停抽屉只动面板
            if (side_reserving_ && side_spacer_ != nullptr) {
                side_spacer_->setFixedWidth(value.toInt());
            }
        });
        connect(side_animation_, &QVariantAnimation::finished, this, [this] {
            if (side_reserving_ && side_panel_ != nullptr && side_spacer_ != nullptr) {
                side_spacer_->setFixedWidth(side_panel_->width());
            }
        });
        connect(side_toggle_, &QToolButton::clicked, this, [this]() {
            side_pinned_ = !side_pinned_;
            side_reserving_ = true;
            if (side_toggle_ != nullptr) {
                side_toggle_->setText(side_pinned_ ? QStringLiteral("«") : QStringLiteral("»"));
            }
            // 先按当前面板宽度占位，避免从悬停抽屉切到固定时内容跳一下
            if (side_spacer_ != nullptr && side_panel_ != nullptr) {
                side_spacer_->setFixedWidth(side_panel_->width());
            }
            AnimateSidePanel(side_pinned_ ? kSideExpandedWidth : kSideRailWidth);
        });

        auto* content = new QWidget(central);
        auto* content_layout = new QHBoxLayout(content);
        content_layout->setContentsMargins(0, 0, 0, 0);
        content_layout->setSpacing(0);
        content_layout->addWidget(side_spacer_);
        content_layout->addWidget(stack, 1);
        root->addWidget(content, 1);
    } else {
        // 水平标签直接进标题栏：隐藏标题文字，标签占标题栏左侧
        title_bar_->SetTitleVisible(false);
        // 顶部模式：整条标题栏跟标签条同色，标签与系统按钮无缝连成一条
        title_bar_->setProperty("fullAccent", true);
        title_bar_->style()->unpolish(title_bar_);
        title_bar_->style()->polish(title_bar_);
        AddTitleBarWidget(tabs);
        root->addWidget(stack, 1);
    }

    // setCentralWidget 会删掉旧的中央区（标签条已先摘走，不受影响）
    setCentralWidget(central);
    central_ = central;
    tabs_ = tabs;
    stack_ = stack;
    if (side_panel_ != nullptr) {
        LayoutSidePanel();
        // 动态重建时新控件默认是隐藏的，setCentralWidget 只显示中央区
        side_panel_->show();
        side_panel_->raise();
    }
    // 水平模式下标签挂在标题栏扩展区里，同样需要显式显示
    tabs->show();
    BuildRestartBar(central);
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    LayoutSidePanel();
}

void MainWindow::showEvent(QShowEvent* event) {
    QMainWindow::showEvent(event);
#ifdef Q_OS_WIN
    // QWindowKit 会剥掉 WS_SYSMENU（避免 mica 下露出系统按钮），
    // 但原生系统菜单依赖它；这里在窗口显示后补回，showSystemMenu 才有菜单可弹
    static bool sysmenu_added = false;
    if (!sysmenu_added) {
        const HWND hwnd = reinterpret_cast<HWND>(winId());
        const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style | WS_SYSMENU);
        sysmenu_added = true;
    }
#endif
}

void MainWindow::RebuildUi() {
    if (tabs_ != nullptr) {
        current_page_ = tabs_->currentIndex();
    }
    BuildUi();
}

void MainWindow::LayoutSidePanel() {
    if (side_panel_ == nullptr || central_ == nullptr) {
        return;
    }
    side_panel_->setGeometry(0, 0, side_panel_->width(), central_->height());
}

void MainWindow::AnimateSidePanel(int target_width) {
    if (side_panel_ == nullptr || side_animation_ == nullptr) {
        return;
    }
    side_animation_->stop();
    side_animation_->setStartValue(side_panel_->width());
    side_animation_->setEndValue(target_width);
    side_animation_->start();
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
    if (watched == central_ && event->type() == QEvent::Resize) {
        LayoutRestartBar();
        LayoutSidePanel();
        return QMainWindow::eventFilter(watched, event);
    }
    if (watched == side_panel_) {
        // 收起状态下鼠标移入：抽屉展开；移出且没固定时缩回
        if (event->type() == QEvent::Enter && !side_pinned_ && side_panel_->width() < kSideExpandedWidth) {
            side_reserving_ = false;
            AnimateSidePanel(kSideExpandedWidth);
        } else if (event->type() == QEvent::Leave && !side_pinned_) {
            side_reserving_ = false;
            AnimateSidePanel(kSideRailWidth);
        }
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
    window_agent_->setHitTestVisible(title_bar_->icon_widget(), true);
    window_agent_->setHitTestVisible(title_bar_->pin_button(), true);
    // 应用图标左键：交给 QWindowKit 弹 Windows 原生系统菜单
    connect(title_bar_, &TitleBar::SystemMenuRequested, this,
            [this](const QPoint& global_pos) { window_agent_->showSystemMenu(global_pos); });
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
