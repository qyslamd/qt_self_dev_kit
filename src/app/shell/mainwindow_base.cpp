#include "mainwindow_base.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "funq_embed/funq_embed.h"
#include "shared/click_ripple.h"
#include "shared/design_tokens.h"
#include "shared/style_sheet.h"
#include "shared/tooltip_bubble.h"
#include "shell/tab_scroll_frame.h"
#include "shell/tabbar_style.h"
#include "shell/titlebar.h"
#include "shell/windowbutton.h"

#include <QApplication>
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
#include <QPointer>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QRect>
#include <QScreen>
#include <QScrollArea>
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
constexpr int kSideAnimationMs = 180;
// 顶部标签条的高度，与 TitleBar 的栏高一致
constexpr int kTabStripHeight = 36;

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

// 标签上的小叉：QTabBar 自带的关闭按钮是原生外观，压在自绘标签上很突兀，
// 这里自己画一个 16x16 的叉，颜色跟着标签的选中态走
class TabCloseButton : public QAbstractButton {
public:
    explicit TabCloseButton(QWidget* parent) : QAbstractButton(parent) {
        setCursor(Qt::PointingHandCursor);
        setFixedSize(16, 16);
        setFocusPolicy(Qt::NoFocus);
        setAttribute(Qt::WA_Hover, true);
    }

protected:
    void paintEvent(QPaintEvent* event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(Qt::NoPen);
        if (underMouse()) {
            QColor halo = color();
            halo.setAlpha(38);
            painter.setBrush(halo);
            painter.drawEllipse(rect().adjusted(1, 1, -1, -1));
        }
        QColor ink = color();
        ink.setAlpha(underMouse() ? 235 : 165);
        painter.setPen(QPen(ink, 1.4, Qt::SolidLine, Qt::RoundCap));
        const int inset = 5;
        painter.drawLine(inset, inset, width() - inset - 1, height() - inset - 1);
        painter.drawLine(width() - inset - 1, inset, inset, height() - inset - 1);
    }

private:
    // 选中标签的底色是内容色，未选中是主色：叉的颜色要跟着标签文字走
    QColor color() const {
        const auto* bar = qobject_cast<const QTabBar*>(parentWidget());
        if (bar == nullptr) {
            return palette().color(QPalette::Text);
        }
        const bool selected = property("tabIndex").toInt() == bar->currentIndex();
        return bar->palette().color(selected ? QPalette::HighlightedText : QPalette::Text);
    }
};

// 内容区顶部的调试提示条：默认隐藏，服务端开着或被外部接管时才出现
QLabel* MakeFunqNotice(QWidget* parent) {
    auto* label = new QLabel(parent);
    label->setObjectName(QStringLiteral("funq-notice"));
    label->setAlignment(Qt::AlignCenter);
    label->hide();
    return label;
}

// 标签条：固定标签、不带关闭按钮；位置（顶部 / 左侧）由配置决定
void ConfigureTabBar(QTabBar* bar, bool at_left) {
    ReloadTabAppearance();
    bar->setObjectName(QStringLiteral("main-tabs"));
    bar->setShape(at_left ? QTabBar::RoundedWest : QTabBar::RoundedNorth);
    bar->setMovable(true);
    bar->setTabsClosable(false);
    bar->setExpanding(false);
    bar->setUsesScrollButtons(false);
    bar->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    bar->setStyle(CreateTabBarStyle(bar));
    ApplyTabBarPalette(bar);
}

}  // namespace

MainWindowBase::MainWindowBase(QWidget* parent) : QMainWindow(parent) {
    setAttribute(Qt::WA_DontCreateNativeAncestors);

    // 页面栈跨布局重建存活：业务登记的页面不会因为切换标签位置而重建
    stack_ = new QStackedWidget();
    stack_->setObjectName(QStringLiteral("content-stack"));

    InstallWindowAgent();
    BuildUi();

    // 外部驱动的点击可视化：装在窗口上，funq 点控件时出圈
    ClickRipple::Install(this);
    // 自绘提示气泡：拦下 QEvent::ToolTip，配置关掉就回退到 Qt 默认
    TooltipBubble::Install();

    // 调试提示条：服务端开了就提示，客户端一连上再升级成"正在被控制"
    QPointer<MainWindowBase> self(this);
    funq_embed::SetServerStartedCallback([self](int) {
        if (self != nullptr) {
            self->UpdateFunqNotice();
        }
    });
    funq_embed::SetClientCountChangedCallback([self](int count) {
        if (self != nullptr) {
            self->automation_client_count_ = count;
            self->UpdateFunqNotice();
        }
    });
    UpdateFunqNotice();

    // 标签位置即时生效：配置一变就重建布局。延后一拍执行，
    // 避免在设置页自己的信号栈里把它删掉
    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        if (key == QLatin1String(kConfigTabPosition)) {
            QTimer::singleShot(0, this, &MainWindowBase::RebuildUi);
        }
    });
    // 改了需要重启的项就浮出提示条；连一次即可，提示条本身会随重建换新
    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        for (const char* item : kConfigRestartRequiredKeys) {
            if (key == QLatin1String(item)) {
                ShowRestartBar();
                return;
            }
        }
    });
}

MainWindowBase::~MainWindowBase() = default;

void MainWindowBase::AddPage(const QString& title, QWidget* page, const QIcon& icon) {
    if (page == nullptr) {
        return;
    }
    // 每个页面各自套一层滚动区：页面的最小高度只影响滚动内容，不再顶住
    // 整个窗口的最小高度，窗口才能被拖小
    auto* scroll = new QScrollArea();
    scroll->setObjectName(page->objectName().isEmpty() ? QStringLiteral("page-scroll")
                                                       : page->objectName() + QStringLiteral("-scroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    // 用动态属性把"页面滚动容器"和业务自己用的 QScrollArea 区分开：
    // 底座给 QScrollArea 配了边框和圆角，套在页面外面会在选中标签下方
    // 多出一条横线。QSS 侧按这个属性覆盖成无边框无底色
    scroll->setProperty("pageScroll", true);
    // 容器自己不上底色：页面的背景（或内容区的背景）该透出来
    scroll->setBackgroundRole(QPalette::NoRole);
    scroll->viewport()->setAutoFillBackground(false);
    scroll->setWidget(page);

    pages_.append(PageEntry{title, icon, page, scroll});
    if (stack_ != nullptr) {
        stack_->addWidget(scroll);
    }
    if (tabs_ != nullptr) {
        tabs_->addTab(title);
        UpdateTabIcons();
        UpdateCloseButtons(tabs_);
        if (pages_.size() == 1) {
            tabs_->setCurrentIndex(0);
            stack_->setCurrentIndex(0);
        }
    }
    if (tab_scroll_ != nullptr) {
        tab_scroll_->Refresh();
    }
}

int MainWindowBase::PageCount() const {
    return pages_.size();
}

QWidget* MainWindowBase::PageAt(int index) const {
    if (index < 0 || index >= pages_.size()) {
        return nullptr;
    }
    return pages_.at(index).widget;
}

int MainWindowBase::CurrentPage() const {
    if (stack_ == nullptr) {
        return current_page_;
    }
    return stack_->currentIndex();
}

void MainWindowBase::SetCurrentPage(int index) {
    if (index < 0 || index >= pages_.size()) {
        return;
    }
    if (tabs_ != nullptr) {
        // currentChanged 会把页面栈一起切过去
        tabs_->setCurrentIndex(index);
        return;
    }
    stack_->setCurrentIndex(index);
}

void MainWindowBase::SetTitleVisible(bool visible) {
    if (title_bar_ != nullptr) {
        title_bar_->SetTitleVisible(visible);
    }
}

QTabBar* MainWindowBase::TabBar() const {
    return tabs_;
}

QVariant MainWindowBase::TabRect(const QVariant& index) const {
    QVariantMap rect;
    if (tabs_ == nullptr) {
        return rect;
    }
    const int i = index.toInt();
    if (i < 0 || i >= tabs_->count()) {
        return rect;
    }
    const QRect r = tabs_->tabRect(i);
    rect[QStringLiteral("x")] = r.x();
    rect[QStringLiteral("y")] = r.y();
    rect[QStringLiteral("width")] = r.width();
    rect[QStringLiteral("height")] = r.height();
    return rect;
}

QStackedWidget* MainWindowBase::PageStack() const {
    return stack_;
}

void MainWindowBase::BuildUi() {
    // 旧标签条可能挂在标题栏或旧抽屉里，先摘下来再删；抽屉本身也要回收
    if (tabs_ != nullptr) {
        tabs_->setParent(nullptr);
        tabs_->deleteLater();
        tabs_ = nullptr;
    }
    close_buttons_.clear();
    if (side_panel_ != nullptr) {
        side_panel_->hide();
        side_panel_->deleteLater();
        side_panel_ = nullptr;
    }
    if (tab_scroll_ != nullptr) {
        // 顶部模式下容器挂在标题栏里，不主动删会随着每次重建越积越多
        tab_scroll_->setParent(nullptr);
        tab_scroll_->deleteLater();
        tab_scroll_ = nullptr;
    }
    content_layout_ = nullptr;
    side_reserving_ = false;
    if (side_animation_ != nullptr) {
        side_animation_->stop();
        delete side_animation_;
        side_animation_ = nullptr;
    }
    // 页面栈先脱离旧中央区，否则 setCentralWidget 会连它一起删掉
    if (central_ != nullptr && stack_ != nullptr) {
        stack_->setParent(nullptr);
    }

    // 标签位置由配置决定，只存在一个标签条：顶部 Chrome 风格或左侧竖排
    const QString tab_position = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigTabPosition),
                                                                        QString::fromLatin1(kConfigTabPositionDefault));
    const bool tabs_at_left = tab_position == QLatin1String(kAppearanceTabPositionLeft);

    auto* central = new QWidget(this);
    // 固定名字：funq 别名表用稳定路径定位页面
    central->setObjectName(QStringLiteral("central-area"));
    auto* central_area_layout = new QVBoxLayout(central);
    central_area_layout->setContentsMargins(0, 0, 0, 0);
    central_area_layout->setSpacing(0);

    auto* tabs = new QTabBar();
    ConfigureTabBar(tabs, tabs_at_left);
    for (const PageEntry& entry : pages_) {
        tabs->addTab(entry.title);
    }

    connect(tabs, &QTabBar::currentChanged, stack_, &QStackedWidget::setCurrentIndex);

    // 标签可拖动：顺序变了要把页面按新索引搬过去，并保持当前页不变
    connect(tabs, &QTabBar::tabMoved, this, [this, tabs](int from, int to) {
        QWidget* page = stack_->widget(from);
        if (page == nullptr) {
            return;
        }
        QWidget* current = stack_->currentWidget();
        stack_->removeWidget(page);
        stack_->insertWidget(to, page);
        if (current != nullptr) {
            stack_->setCurrentWidget(current);
        }
        stack_->setCurrentIndex(tabs->currentIndex());
        if (from >= 0 && from < pages_.size() && to >= 0 && to < pages_.size()) {
            pages_.move(from, to);
        }
    });

    const int page = qBound(0, current_page_, qMax(0, tabs->count() - 1));
    if (tabs->count() > 0) {
        tabs->setCurrentIndex(page);
        stack_->setCurrentIndex(page);
    }

    // 顶部/左侧都带图标：未选白描边，选中染成主色
    connect(tabs, &QTabBar::currentChanged, this, [this, tabs](int) { UpdateTabIcons(tabs); });
    UpdateTabIcons(tabs);
    UpdateCloseButtons(tabs);
    // 标签条变宽变窄（侧栏收起/展开）时按钮要跟着重新贴边
    tabs->installEventFilter(this);

    title_bar_->SetLayoutAtLeft(tabs_at_left);
    title_bar_->SetSideToggleVisible(tabs_at_left);
    title_bar_->SetSideCollapsed(!side_pinned_);
    title_bar_->setProperty("fullAccent", true);

    if (tabs_at_left) {
        stack_->setContentsMargins(0, 8, 10, 10);
        stack_top_inset_ = 8;
        // 竖标签做成可收起的抽屉：布局里只占一条窄活动栏，面板从窗口顶边
        // 悬在标题栏和内容之上，展开时只动它自己的宽度。
        // 标签不在标题栏里，标题栏空着，正好把应用标题显示出来
        title_bar_->SetTitleVisible(true);
        title_bar_->style()->unpolish(title_bar_);
        title_bar_->style()->polish(title_bar_);

        tabs->setMinimumWidth(0);

        // 面板挂在中央区里：从标题栏下方开始，不占用标题栏
        side_panel_ = new QWidget(central);
        side_panel_->setObjectName(QStringLiteral("tab-side-panel"));
        side_panel_->setFixedWidth(side_pinned_ ? design_tokens::kSideExpandedWidth : kSideRailWidth);
        side_panel_->installEventFilter(this);

        auto* side_layout = new QVBoxLayout(side_panel_);
        side_layout->setContentsMargins(0, 40, 0, 0);
        side_layout->setSpacing(0);
        tab_scroll_ = new TabScrollFrame(Qt::Vertical, side_panel_);
        tab_scroll_->SetTabBar(tabs);
        side_layout->addWidget(tab_scroll_, 1);

        side_animation_ = new QVariantAnimation(this);
        side_animation_->setDuration(kSideAnimationMs);
        side_animation_->setEasingCurve(QEasingCurve::OutCubic);
        connect(side_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
            if (side_panel_ == nullptr) {
                return;
            }
            side_panel_->setFixedWidth(value.toInt());
            // 固定展开/收起时内容跟着平移；悬停抽屉只动面板
            if (side_reserving_) {
                UpdateContentInset(value.toInt());
            }
        });
        connect(side_animation_, &QVariantAnimation::finished, this, [this] {
            if (side_reserving_ && side_panel_ != nullptr) {
                UpdateContentInset(side_panel_->width());
            }
        });

        auto* content = new QWidget(central);
        content->setObjectName(QStringLiteral("content-area"));
        // 横幅和页面栈同处一列：左侧内边距就是侧栏浮层占用的宽度，
        // 两者一起被推开，横幅不会再被面板盖住
        content_layout_ = new QVBoxLayout(content);
        content_layout_->setContentsMargins(side_pinned_ ? design_tokens::kSideExpandedWidth : kSideRailWidth, 0, 0, 0);
        content_layout_->setSpacing(design_tokens::kSpaceXs);
        funq_notice_ = MakeFunqNotice(content);
        content_layout_->addWidget(funq_notice_);
        content_layout_->addWidget(stack_, 1);
        central_area_layout->addWidget(content, 1);
    } else {
        stack_->setContentsMargins(0, 0, 0, 0);
        stack_top_inset_ = 0;
        // 水平标签直接进标题栏：隐藏标题文字，标签占标题栏左侧
        title_bar_->SetTitleVisible(false);
        title_bar_->style()->unpolish(title_bar_);
        title_bar_->style()->polish(title_bar_);
        // 标签条套一层滚动容器：溢出时两端出现箭头，标签条本身不再画滚动按钮
        tab_scroll_ = new TabScrollFrame(Qt::Horizontal, this);
        tab_scroll_->SetTabBar(tabs);
        tab_scroll_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        tab_scroll_->setFixedHeight(kTabStripHeight);
        // 只放行可见标签区和两端箭头；容器本身不注册，否则整条标题栏都不能拖
        if (title_bar_ != nullptr) {
            title_bar_->AddExtraWidget(tab_scroll_);
            window_agent_->setHitTestVisible(tab_scroll_->HitTestArea(), true);
            window_agent_->setHitTestVisible(tab_scroll_->PrevButton(), true);
            window_agent_->setHitTestVisible(tab_scroll_->NextButton(), true);
        }
        // 顶部模式也包一层同名容器，页面栈路径与左侧模式保持一致
        auto* content = new QWidget(central);
        content->setObjectName(QStringLiteral("content-area"));
        content_layout_ = new QVBoxLayout(content);
        content_layout_->setContentsMargins(0, 0, 0, 0);
        content_layout_->setSpacing(design_tokens::kSpaceXs);
        funq_notice_ = MakeFunqNotice(content);
        content_layout_->addWidget(funq_notice_);
        content_layout_->addWidget(stack_, 1);
        central_area_layout->addWidget(content, 1);
    }

    // setCentralWidget 会删掉旧的中央区（页面栈已先摘走，不受影响）
    setCentralWidget(central);
    central_ = central;
    tabs_ = tabs;
    if (side_panel_ != nullptr) {
        LayoutSidePanel();
        // 动态重建时新控件默认是隐藏的，setCentralWidget 只显示中央区
        side_panel_->show();
        side_panel_->raise();
    }
    // 水平模式下标签挂在标题栏扩展区里，同样需要显式显示
    tabs->show();
    // 中央区尺寸变化时要重排侧栏浮层；横幅自己进布局，不用再算几何
    central->installEventFilter(this);
    BuildRestartBar(content_layout_ != nullptr ? content_layout_->parentWidget() : central);
    // 提示条每次重建都是新的隐藏控件：换布局（重建）之后要按当前状态再显示回来，
    // 否则演示切过标签位置，横幅就再也不会出现
    UpdateFunqNotice();
    UpdateStackTopInset();
}

void MainWindowBase::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    LayoutSidePanel();
}

void MainWindowBase::showEvent(QShowEvent* event) {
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

void MainWindowBase::RebuildUi() {
    if (tabs_ != nullptr) {
        current_page_ = tabs_->currentIndex();
    }
    BuildUi();
}

void MainWindowBase::LayoutSidePanel() {
    if (side_panel_ == nullptr || central_ == nullptr) {
        return;
    }
    side_panel_->setGeometry(0, 0, side_panel_->width(), central_->height());
}

void MainWindowBase::UpdateContentInset(int width) {
    if (content_layout_ == nullptr) {
        return;
    }
    const QMargins margins = content_layout_->contentsMargins();
    content_layout_->setContentsMargins(width, margins.top(), margins.right(), margins.bottom());
}

void MainWindowBase::UpdateStackTopInset() {
    if (stack_ == nullptr) {
        return;
    }
    // 有横幅时它自己就隔开了画布，卡片顶部再留一条会变成两道缝
    const bool has_banner = (funq_notice_ != nullptr && !funq_notice_->isHidden()) ||
                            (restart_bar_ != nullptr && !restart_bar_->isHidden());
    const QMargins margins = stack_->contentsMargins();
    stack_->setContentsMargins(margins.left(), has_banner ? 0 : stack_top_inset_, margins.right(), margins.bottom());
}

void MainWindowBase::AnimateSidePanel(int target_width) {
    if (side_panel_ == nullptr || side_animation_ == nullptr) {
        return;
    }
    side_animation_->stop();
    side_animation_->setStartValue(side_panel_->width());
    side_animation_->setEndValue(target_width);
    side_animation_->start();
}

void MainWindowBase::ToggleTabPosition() {
    const QString current = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigTabPosition),
                                                                   QString::fromLatin1(kConfigTabPositionDefault));
    const QString next = current == QLatin1String(kAppearanceTabPositionLeft)
                             ? QString::fromLatin1(kAppearanceTabPositionTop)
                             : QString::fromLatin1(kAppearanceTabPositionLeft);
    ConfigManager::instance().set(QString::fromLatin1(kConfigTabPosition), next);
    ConfigManager::instance().sync();
}

void MainWindowBase::ToggleSidePanel() {
    if (side_panel_ == nullptr) {
        return;
    }
    side_pinned_ = !side_pinned_;
    side_reserving_ = true;
    if (title_bar_ != nullptr) {
        title_bar_->SetSideCollapsed(!side_pinned_);
    }
    // 先按当前面板宽度定住内边距，避免从悬停抽屉切到固定时内容跳一下
    UpdateContentInset(side_panel_->width());
    AnimateSidePanel(side_pinned_ ? design_tokens::kSideExpandedWidth : kSideRailWidth);
}

void MainWindowBase::BuildRestartBar(QWidget* parent) {
    // 横幅进内容列顶部：和调试提示共用同一套布局，不再浮层、不手算几何
    restart_bar_ = new QFrame(parent);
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

    // 排在调试提示之下
    if (content_layout_ != nullptr) {
        content_layout_->insertWidget(1, restart_bar_);
    }
    restart_bar_->hide();

    connect(restart_later_button_, &QPushButton::clicked, this, [this]() {
        restart_bar_->hide();
        UpdateStackTopInset();
    });
    connect(restart_now_button_, &QPushButton::clicked, this, &MainWindowBase::PerformRestart);
}

void MainWindowBase::ShowRestartBar() {
    if (restart_bar_ == nullptr) {
        return;
    }
    restart_bar_->show();
    UpdateStackTopInset();
}

void MainWindowBase::PerformRestart() {
    // ConfigManager::set 只写 QSettings 缓冲，新进程会赶在前面读 INI，先落盘
    ConfigManager::instance().sync();
    // 新进程整份继承本进程的环境，上一轮注入的 QT_SCALE_FACTOR 也在里面：
    // 不清的话，把缩放改回"跟随系统"再重启，新进程读到的还是旧倍率。
    // 这里构造一份干净的子进程环境，比自己 qunsetenv 更稳：本进程要继续
    // 运行时环境不受影响（重启失败还要退回原界面）
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.remove(QStringLiteral("QT_SCALE_FACTOR"));
    // 注意用成员版 startDetached()：带参数的那个是静态函数，会用自己的默认
    // 环境块，setProcessEnvironment 不生效
    QProcess process;
    process.setProgram(QCoreApplication::applicationFilePath());
    process.setArguments(QCoreApplication::arguments().mid(1));
    process.setProcessEnvironment(env);
    if (!process.startDetached()) {
        QMessageBox::warning(this, QStringLiteral("重启失败"), QStringLiteral("未能启动新的进程，程序继续运行。"));
        return;
    }
    close();
}

void MainWindowBase::UpdateFunqNotice() {
    if (funq_notice_ == nullptr) {
        return;
    }
    const int port = funq_embed::RunningPort();
    if (port <= 0) {
        funq_notice_->hide();
        UpdateStackTopInset();
        return;
    }
    // 有客户端连着就换成更强的一句：用户得知道现在动的不是他自己；
    // 客户端全断开后要退回"服务端开着"的那句，别一直挂着警告
    const bool controlled = automation_client_count_ > 0;
    funq_notice_->setProperty("controlled", controlled);
    if (controlled) {
        funq_notice_->setText(QStringLiteral("您的应用正在被外部自动化工具控制"));
    } else {
        // 被环境变量强行打开时说明一句，免得用户以为设置里的开关坏了
        const bool from_env = !qEnvironmentVariable("QWIDGET_FUNQ").trimmed().isEmpty();
        funq_notice_->setText(
            from_env ? QStringLiteral("调试服务已开启：127.0.0.1:%1（由环境变量 QWIDGET_FUNQ 开启）").arg(port)
                     : QStringLiteral("调试服务已开启：127.0.0.1:%1，外部工具可以连接并操作本应用").arg(port));
    }
    // 属性变了要重新抛光，QSS 的 [controlled="true"] 才会生效
    funq_notice_->style()->unpolish(funq_notice_);
    funq_notice_->style()->polish(funq_notice_);
    funq_notice_->show();
    UpdateStackTopInset();
}

void MainWindowBase::UpdateCloseButtons(QTabBar* bar) {
    if (bar == nullptr) {
        return;
    }
    // 旧按钮先清掉：重建与新增页面都会走到这里。
    // 用成员表管理而不是 findChildren——TabCloseButton 没有 Q_OBJECT，
    // 按类型找会把其它 QAbstractButton 子控件一起捞出来
    for (QWidget* old_button : close_buttons_) {
        if (old_button->parentWidget() == bar) {
            old_button->hide();
            old_button->deleteLater();
        }
    }
    close_buttons_.clear();

    QVariantList indices;
    for (int i = 0; i < bar->count(); ++i) {
        // 第 0 页是首页，不挂关闭按钮
        QWidget* page = i < pages_.size() ? pages_.at(i).widget : nullptr;
        if (i == 0 || page == nullptr) {
            continue;
        }
        auto* button = new TabCloseButton(bar);
        const QString page_name = page->objectName();
        button->setObjectName(page_name.isEmpty() ? QStringLiteral("tab-close-button")
                                                  : QStringLiteral("tab-close-") + page_name);
        button->setProperty("tabIndex", i);
        button->setToolTip(QStringLiteral("关闭"));
        connect(button, &QAbstractButton::clicked, this, [this, page]() { RemovePage(page); });
        button->show();
        close_buttons_.append(button);
        indices.append(i);
    }
    // 绘制标签文字时要避开这块区域，告诉样式哪些标签带叉
    bar->setProperty("closeTabIndices", indices);
    RepositionCloseButtons(bar);
}

void MainWindowBase::RepositionCloseButtons(QTabBar* bar) {
    if (bar == nullptr) {
        return;
    }
    constexpr int kSize = 16;
    constexpr int kMargin = 8;
    for (QWidget* widget : close_buttons_) {
        if (widget->parentWidget() != bar) {
            continue;
        }
        auto* button = static_cast<TabCloseButton*>(widget);
        const int index = button->property("tabIndex").toInt();
        if (index < 0 || index >= bar->count()) {
            button->hide();
            continue;
        }
        const QRect rect = bar->tabRect(index);
        // 贴右边、垂直居中：竖排时 Qt 自带的侧边按钮会居中摆，和文字打架
        button->move(rect.right() - kMargin - kSize + 1, rect.center().y() - kSize / 2);
        button->show();
    }
}

void MainWindowBase::RemovePage(QWidget* page) {
    if (page == nullptr || pages_.isEmpty() || pages_.first().widget == page) {
        return;
    }
    int index = -1;
    for (int i = 0; i < pages_.size(); ++i) {
        if (pages_.at(i).widget == page) {
            index = i;
            break;
        }
    }
    if (index < 0) {
        return;
    }
    const QWidget* scroll = pages_.at(index).scroll;
    const bool was_current = stack_ != nullptr && stack_->currentWidget() == scroll;

    pages_.removeAt(index);
    if (stack_ != nullptr && scroll != nullptr) {
        stack_->removeWidget(const_cast<QWidget*>(scroll));
    }
    if (tabs_ != nullptr) {
        tabs_->removeTab(index);
    }
    // 页面连同它的滚动容器一起销毁；先断关系再延后删，避免当前信号栈里用悬空指针
    if (scroll != nullptr) {
        const_cast<QWidget*>(scroll)->deleteLater();
    }
    emit PageRemoved(page);
    if (was_current) {
        SetCurrentPage(0);
    }
    if (tabs_ != nullptr) {
        UpdateTabIcons();
    }
    if (tab_scroll_ != nullptr) {
        tab_scroll_->Refresh();
    }
}

void MainWindowBase::UpdateTabIcons(QTabBar* bar) {
    if (bar == nullptr) {
        bar = tabs_;
    }
    if (bar == nullptr) {
        return;
    }
    const AccentPalette accent = CurrentAccentPalette();
    const int current = bar->currentIndex();
    for (int i = 0; i < bar->count() && i < pages_.size(); ++i) {
        const QIcon& icon = pages_.at(i).icon;
        if (icon.isNull()) {
            continue;
        }
        const QColor color = (i == current) ? accent.accent : accent.text;
        bar->setTabIcon(i, QIcon(TintPixmap(icon.pixmap(16, 16), color)));
    }
}

bool MainWindowBase::eventFilter(QObject* watched, QEvent* event) {
    if (auto* bar = qobject_cast<QTabBar*>(watched)) {
        if (event->type() == QEvent::Resize || event->type() == QEvent::Show) {
            RepositionCloseButtons(bar);
            return QMainWindow::eventFilter(watched, event);
        }
    }
    if (watched == central_ && event->type() == QEvent::Resize) {
        LayoutSidePanel();
        return QMainWindow::eventFilter(watched, event);
    }
    if (watched == side_panel_) {
        // 收起状态下鼠标移入：抽屉展开；移出且没固定时缩回。
        // 悬停抽屉不占内容宽度，内边距一律钉在窄栏宽度：否则收起动画被悬停打断时，
        // 内边距会卡在中间值，面板与内容之间留下一条底色缝
        const auto pin_inset_to_rail = [this]() { UpdateContentInset(kSideRailWidth); };
        if (event->type() == QEvent::Enter && !side_pinned_ &&
            side_panel_->width() < design_tokens::kSideExpandedWidth) {
            pin_inset_to_rail();
            side_reserving_ = false;
            AnimateSidePanel(design_tokens::kSideExpandedWidth);
        } else if (event->type() == QEvent::Leave && !side_pinned_) {
            pin_inset_to_rail();
            side_reserving_ = false;
            AnimateSidePanel(kSideRailWidth);
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindowBase::AddTitleBarWidget(QWidget* widget) {
    if (!widget || !title_bar_) {
        return;
    }
    title_bar_->AddExtraWidget(widget);
    window_agent_->setHitTestVisible(widget, true);
}

void MainWindowBase::InstallWindowAgent() {
    window_agent_ = new QWK::WidgetWindowAgent(this);
    window_agent_->setup(this);

    title_bar_ = new TitleBar(this, this);
    window_agent_->setTitleBar(title_bar_);
    window_agent_->setHitTestVisible(title_bar_->icon_widget(), true);
    window_agent_->setHitTestVisible(title_bar_->pin_button(), true);
    window_agent_->setHitTestVisible(title_bar_->layout_button(), true);
    window_agent_->setHitTestVisible(title_bar_->side_toggle_button(), true);
    connect(title_bar_, &TitleBar::LayoutToggleRequested, this, &MainWindowBase::ToggleTabPosition);
    connect(title_bar_, &TitleBar::SideToggleRequested, this, &MainWindowBase::ToggleSidePanel);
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
