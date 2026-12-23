#include "mainwindow_base.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "shell/tab_scroll_frame.h"
#include "shell/tabbar_style.h"
#include "shell/titlebar.h"
#include "theme/design_tokens.h"
#include "theme/system_theme.h"
#include "theme/theme_style.h"
#include "widgets/click_feedback.h"
#include "widgets/tooltip_bubble.h"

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
#include <QImage>
#include <QKeySequence>
#include <QLabel>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QPoint>
#include <QPointer>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRect>
#include <QScreen>
#include <QScrollArea>
#include <QShortcut>
#include <QSpacerItem>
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

struct PageEntry {
    QString title;
    QIcon icon;
    QWidget* widget = nullptr;
    // 页面外面套的滚动容器：页面最小高度不再撑住整个窗口
    QWidget* scroll = nullptr;
};

class MainWindowBasePrivate {
public:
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
        const QPoint center_global = widget->mapToGlobal(widget->rect().center());
        QScreen* screen = QGuiApplication::screenAt(center_global);
        if (screen == nullptr) {
            screen = QGuiApplication::primaryScreen();
        }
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

// 把白色描边图标染成指定颜色（选中/未选中用不同色）。
// 在设备像素层面染色，染完还原缩放比，避免高 DPI 下图标被二次缩放挤到角落
QPixmap TintPixmap(const QPixmap& source, const QColor& color) {
    const qreal dpr = source.devicePixelRatio();
    QImage image = source.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(1.0);
    QPainter painter(&image);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(image.rect(), color);
    painter.end();
    QPixmap result = QPixmap::fromImage(image);
    result.setDevicePixelRatio(dpr);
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

// 标签条：固定标签、不带关闭按钮；位置（顶部 / 左侧 / 右侧）由配置决定
TabBarStyle* ConfigureTabBar(QTabBar* bar, const QString& tab_position, bool backdrop) {
    bar->setObjectName(QStringLiteral("main-tabs"));
    if (tab_position == QLatin1String(kAppearanceTabPositionLeft)) {
        bar->setShape(QTabBar::RoundedWest);
    } else if (tab_position == QLatin1String(kAppearanceTabPositionRight)) {
        bar->setShape(QTabBar::RoundedEast);
    } else {
        bar->setShape(QTabBar::RoundedNorth);
    }
    bar->setMovable(true);
    bar->setTabsClosable(false);
    bar->setExpanding(false);
    bar->setUsesScrollButtons(false);
    bar->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    auto* style = new TabBarStyle(CreateTabAppearanceFromConfig(), bar);
    bar->setStyle(style);
    ApplyTabBarPalette(bar, backdrop);
    return style;
}

QString NormalizeWindowMaterial(const QString& value) {
    const QString normalized = value.trimmed().toLower();
    if (normalized == QLatin1String(kAppearanceWindowMaterialMica)) {
        return QString::fromLatin1(kAppearanceWindowMaterialMica);
    }
    if (normalized == QLatin1String(kAppearanceWindowMaterialAcrylic)) {
        return QString::fromLatin1(kAppearanceWindowMaterialAcrylic);
    }
    return QString::fromLatin1(kAppearanceWindowMaterialOff);
}

}  // namespace

MainWindowBase::MainWindowBase(QWidget* parent) : QMainWindow(parent), d_ptr(new MainWindowBasePrivate) {
    setAttribute(Qt::WA_DontCreateNativeAncestors);
    d_func()->window_material_ = NormalizeWindowMaterial(ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigWindowMaterial), QString::fromLatin1(kConfigWindowMaterialDefault)));

    // 页面栈跨布局重建存活：业务登记的页面不会因为切换标签位置而重建
    d_func()->stack_ = new QStackedWidget();
    d_func()->stack_->setObjectName(QStringLiteral("content-stack"));

    // 横幅容器也跨重建存活：横幅内容与显隐状态不随切换标签位置丢失
    d_func()->banner_host_ = new BannerHost();
    d_func()->banner_host_->setObjectName(QStringLiteral("banner-host"));

    InstallWindowAgent();
    BuildUi();

    auto* full_screen_shortcut = new QShortcut(QKeySequence(Qt::Key_F11), this);
    full_screen_shortcut->setContext(Qt::WindowShortcut);
    connect(full_screen_shortcut, &QShortcut::activated, this, &MainWindowBase::ToggleFullScreen);

    // 外部驱动的点击可视化：装在窗口上，funq 点控件时出圈
    ClickFeedback::Install();
    // 自绘提示气泡：拦下 QEvent::ToolTip，配置关掉就回退到 Qt 默认
    TooltipBubble::Install();

    // 主题、主题色与界面字体即时生效：重套样式表，再让按配色生成的标签图标重新染色。
    // 延后一拍：别在设置页自己的信号栈里重抛光它正在用的控件
    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        if (key == QLatin1String(kConfigAppearanceTheme) || key == QLatin1String(kConfigAppearanceAccent) ||
            key == QLatin1String(kConfigUiFont)) {
            QTimer::singleShot(0, this, &MainWindowBase::ApplyAppearance);
        }
    });
    // 跟随系统：系统深浅色/强调色/标题栏着色变化时重套一次样式表；
    // 手动指定 light/dark 时不干预。共享的 system_theme::Watcher 统一持有 QWK::StyleAgent
    connect(&system_theme::Watcher::Instance(), &system_theme::Watcher::SystemInfoChanged, this, [this]() {
        if (theme_style::ResolveThemeSetting() != QLatin1String(kAppearanceThemeSystem)) {
            return;
        }
        QTimer::singleShot(0, this, &MainWindowBase::ApplyAppearance);
    });

    // 标签位置即时生效：配置一变就重建布局。延后一拍执行，
    // 避免在设置页自己的信号栈里把它删掉
    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        if (key == QLatin1String(kConfigTabPosition)) {
            QTimer::singleShot(0, this, &MainWindowBase::RebuildUi);
        }
    });
    // 窗口材质即时生效：重新套用 QWK 背景材质并刷新窗口配色
    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        if (key == QLatin1String(kConfigWindowMaterial)) {
            QTimer::singleShot(0, this, &MainWindowBase::ApplyWindowMaterial);
        }
    });
    // 标签外观替换样式持有的外观；点击涟漪开关直接读配置，只需重绘
    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        if (key == QLatin1String(kConfigTabAppearance)) {
            if (d_func()->tab_style_ != nullptr) {
                d_func()->tab_style_->SetAppearance(CreateTabAppearanceFromConfig());
            }
        } else if (key == QLatin1String(kConfigTabRipple)) {
            if (d_func()->tabs_ != nullptr) {
                d_func()->tabs_->update();
            }
        }
    });
    // 横幅位置与方向即时生效：只重排横幅组，不重建界面
    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        if (key == QLatin1String(kConfigBannerAnchor) || key == QLatin1String(kConfigBannerGrowth)) {
            ApplyBannerPlacement();
        }
    });
}

MainWindowBasePrivate* MainWindowBase::d_func() const {
    return d_ptr.data();
}

MainWindowBase::~MainWindowBase() = default;

bool MainWindowBase::DarkTheme() const {
    return theme_style::IsDarkTheme();
}

QString MainWindowBase::ChromeColor() const {
    return theme_style::CurrentThemePalette().chrome.name();
}

bool MainWindowBase::AlwaysOnTop() const {
    return windowFlags().testFlag(Qt::WindowStaysOnTopHint);
}

bool MainWindowBase::CustomCursorActive() const {
    return cursor().shape() == Qt::BitmapCursor;
}

int MainWindowBase::CustomCursorSize() const {
    if (!CustomCursorActive()) {
        return 0;
    }
    return cursor().pixmap().width();
}

bool MainWindowBase::TabRipple() const {
    return TabRippleEnabled();
}

void MainWindowBase::AddPage(const QString& title, QWidget* page, const QIcon& icon, bool wrap_scroll) {
    if (page == nullptr) {
        return;
    }
    // 第一个加进来的页面是首页：标签可拖动，不能再用下标 0 认它
    if (d_func()->home_page_ == nullptr) {
        d_func()->home_page_ = page;
    }
    QWidget* scroll = page;
    if (wrap_scroll) {
        // 每个页面各自套一层滚动区：页面的最小高度只影响滚动内容，不再顶住
        // 整个窗口的最小高度，窗口才能被拖小
        auto* scroll_area = new QScrollArea();
        scroll_area->setObjectName(page->objectName().isEmpty() ? QStringLiteral("page-scroll")
                                                                : page->objectName() + QStringLiteral("-scroll"));
        scroll_area->setFrameShape(QFrame::NoFrame);
        scroll_area->setWidgetResizable(true);
        scroll_area->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        scroll_area->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        // 用动态属性把"页面滚动容器"和业务自己用的 QScrollArea 区分开：
        // 底座给 QScrollArea 配了边框和圆角，套在页面外面会在选中标签下方
        // 多出一条横线。QSS 侧按这个属性覆盖成无边框无底色
        scroll_area->setProperty("pageScroll", true);
        // 容器自己不上底色：页面的背景（或内容区的背景）该透出来
        scroll_area->setBackgroundRole(QPalette::NoRole);
        scroll_area->viewport()->setAutoFillBackground(false);
        scroll_area->setWidget(page);
        scroll = scroll_area;
    }

    d_func()->pages_.append(PageEntry{title, icon, page, scroll});
    if (d_func()->stack_ != nullptr) {
        d_func()->stack_->addWidget(scroll);
    }
    if (d_func()->tabs_ != nullptr) {
        d_func()->tabs_->addTab(title);
        UpdateTabIcons();
        UpdateCloseButtons(d_func()->tabs_);
        if (d_func()->pages_.size() == 1) {
            d_func()->tabs_->setCurrentIndex(0);
            d_func()->stack_->setCurrentIndex(0);
        }
    }
    if (d_func()->tab_scroll_ != nullptr) {
        d_func()->tab_scroll_->Refresh();
    }
}

int MainWindowBase::PageCount() const {
    return d_func()->pages_.size();
}

QWidget* MainWindowBase::PageAt(int index) const {
    if (index < 0 || index >= d_func()->pages_.size()) {
        return nullptr;
    }
    return d_func()->pages_.at(index).widget;
}

int MainWindowBase::CurrentPage() const {
    if (d_func()->stack_ == nullptr) {
        return d_func()->current_page_;
    }
    return d_func()->stack_->currentIndex();
}

void MainWindowBase::SetCurrentPage(int index) {
    if (index < 0 || index >= d_func()->pages_.size()) {
        return;
    }
    if (d_func()->tabs_ != nullptr) {
        // currentChanged 会把页面栈一起切过去
        d_func()->tabs_->setCurrentIndex(index);
        return;
    }
    d_func()->stack_->setCurrentIndex(index);
}

void MainWindowBase::SetTitleVisible(bool visible) {
    if (d_func()->title_bar_ != nullptr) {
        d_func()->title_bar_->SetTitleVisible(visible);
    }
}

QTabBar* MainWindowBase::TabBar() const {
    return d_func()->tabs_;
}

QVariant MainWindowBase::TabRect(const QVariant& index) const {
    QVariantMap rect;
    if (d_func()->tabs_ == nullptr) {
        return rect;
    }
    const int i = index.toInt();
    if (i < 0 || i >= d_func()->tabs_->count()) {
        return rect;
    }
    const QRect r = d_func()->tabs_->tabRect(i);
    rect[QStringLiteral("x")] = r.x();
    rect[QStringLiteral("y")] = r.y();
    rect[QStringLiteral("width")] = r.width();
    rect[QStringLiteral("height")] = r.height();
    return rect;
}

QStackedWidget* MainWindowBase::PageStack() const {
    return d_func()->stack_;
}

QVariant MainWindowBase::HoverSidePanel(const QVariant& hovered) {
    if (d_func()->side_panel_ == nullptr) {
        return false;
    }
    const QEvent::Type type = hovered.toBool() ? QEvent::Enter : QEvent::Leave;
    QEvent event(type);
    QCoreApplication::sendEvent(d_func()->side_panel_, &event);
    return true;
}

QVariant MainWindowBase::RestoreWindow(const QVariant& unused) {
    Q_UNUSED(unused);
    if (!isMinimized()) {
        return false;
    }
    showNormal();
    return true;
}

void MainWindowBase::BuildUi() {
    // 旧标签条可能挂在标题栏或旧抽屉里，先摘下来再删；抽屉本身也要回收
    if (d_func()->tabs_ != nullptr) {
        d_func()->tabs_->setParent(nullptr);
        d_func()->tabs_->deleteLater();
        d_func()->tabs_ = nullptr;
        d_func()->tab_style_ = nullptr;
    }
    d_func()->close_buttons_.clear();
    if (d_func()->side_panel_ != nullptr) {
        d_func()->side_panel_->hide();
        d_func()->side_panel_->deleteLater();
        d_func()->side_panel_ = nullptr;
        d_func()->side_pin_button_ = nullptr;
    }
    if (d_func()->tab_scroll_ != nullptr) {
        // 顶部模式下容器挂在标题栏里，不主动删会随着每次重建越积越多
        d_func()->tab_scroll_->setParent(nullptr);
        d_func()->tab_scroll_->deleteLater();
        d_func()->tab_scroll_ = nullptr;
    }
    d_func()->content_layout_ = nullptr;
    d_func()->content_side_inset_ = 0;
    d_func()->side_reserving_ = false;
    if (d_func()->side_animation_ != nullptr) {
        d_func()->side_animation_->stop();
        delete d_func()->side_animation_;
        d_func()->side_animation_ = nullptr;
    }
    // 页面栈先脱离旧中央区，否则 setCentralWidget 会连它一起删掉
    if (d_func()->central_ != nullptr && d_func()->stack_ != nullptr) {
        d_func()->stack_->setParent(nullptr);
    }
    // 横幅容器同理：它是在内容列里重建挂载的，不能跟着旧中央区销毁
    if (d_func()->banner_host_ != nullptr) {
        d_func()->banner_host_->setParent(nullptr);
    }

    // 标签位置由配置决定，只存在一个标签条：顶部 Chrome 风格或左/右侧竖排
    const QString tab_position = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigTabPosition),
                                                                        QString::fromLatin1(kConfigTabPositionDefault));
    const bool tabs_at_left = tab_position == QLatin1String(kAppearanceTabPositionLeft);
    const bool tabs_at_right = tab_position == QLatin1String(kAppearanceTabPositionRight);
    const bool vertical_tabs = tabs_at_left || tabs_at_right;
    d_func()->side_panel_at_right_ = tabs_at_right;
    d_func()->tab_position_ = tabs_at_right ? QString::fromLatin1(kAppearanceTabPositionRight)
                                            : (tabs_at_left ? QString::fromLatin1(kAppearanceTabPositionLeft)
                                                            : QString::fromLatin1(kAppearanceTabPositionTop));

    auto* central = new QWidget(this);
    // 固定名字：funq 别名表用稳定路径定位页面
    central->setObjectName(QStringLiteral("central-area"));
    auto* central_area_layout = new QVBoxLayout(central);
    central_area_layout->setContentsMargins(0, 0, 0, 0);
    central_area_layout->setSpacing(0);

    auto* tabs = new QTabBar();
    d_func()->tab_style_ = ConfigureTabBar(tabs, d_func()->tab_position_, d_func()->backdrop_active_);
    for (const PageEntry& entry : d_func()->pages_) {
        tabs->addTab(entry.title);
    }

    connect(tabs, &QTabBar::currentChanged, d_func()->stack_, &QStackedWidget::setCurrentIndex);

    // 标签可拖动：顺序变了要把页面按新索引搬过去，并保持当前页不变
    connect(tabs, &QTabBar::tabMoved, this, [this, tabs](int from, int to) {
        QWidget* page = d_func()->stack_->widget(from);
        if (page == nullptr) {
            return;
        }
        QWidget* current = d_func()->stack_->currentWidget();
        d_func()->stack_->removeWidget(page);
        d_func()->stack_->insertWidget(to, page);
        if (current != nullptr) {
            d_func()->stack_->setCurrentWidget(current);
        }
        d_func()->stack_->setCurrentIndex(tabs->currentIndex());
        if (from >= 0 && from < d_func()->pages_.size() && to >= 0 && to < d_func()->pages_.size()) {
            d_func()->pages_.move(from, to);
        }
        // 下标全变了，叉要按新位置重挂；首页也不再固定在下标 0
        UpdateCloseButtons(tabs);
    });

    const int page = qBound(0, d_func()->current_page_, qMax(0, tabs->count() - 1));
    if (tabs->count() > 0) {
        tabs->setCurrentIndex(page);
        d_func()->stack_->setCurrentIndex(page);
    }

    // 顶部/左侧都带图标：未选白描边，选中染成主色
    connect(tabs, &QTabBar::currentChanged, this, [this, tabs](int) { UpdateTabIcons(tabs); });
    UpdateTabIcons(tabs);
    UpdateCloseButtons(tabs);
    // 标签条变宽变窄（侧栏收起/展开）时按钮要跟着重新贴边
    tabs->installEventFilter(this);

    d_func()->title_bar_->SetLayoutPosition(d_func()->tab_position_);
    d_func()->title_bar_->setProperty("fullAccent", true);
    d_func()->title_bar_->SetBackdropActive(d_func()->backdrop_active_);

    if (vertical_tabs) {
        // 竖标签做成可收起的抽屉：布局里只占一条窄活动栏，面板从窗口顶边
        // 悬在标题栏和内容之上，展开时只动它自己的宽度。
        // 标签不在标题栏里，标题栏空着，正好把应用标题显示出来
        d_func()->title_bar_->SetTitleVisible(true);
        d_func()->title_bar_->style()->unpolish(d_func()->title_bar_);
        d_func()->title_bar_->style()->polish(d_func()->title_bar_);

        tabs->setMinimumWidth(0);

        // 面板挂在中央区里：从标题栏下方开始，不占用标题栏
        d_func()->side_panel_ = new QWidget(central);
        d_func()->side_panel_->setObjectName(QStringLiteral("tab-side-panel"));
        d_func()->side_panel_->setProperty("backdrop", d_func()->backdrop_active_);
        d_func()->side_panel_->setProperty("drawer", false);
        d_func()->side_panel_->setProperty("anchor", tabs_at_right ? QStringLiteral("right") : QStringLiteral("left"));
        const int initial_side_width = d_func()->side_pinned_ ? design_tokens::kSideExpandedWidth : kSideRailWidth;
        d_func()->side_panel_->setFixedWidth(initial_side_width);
        d_func()->side_panel_->installEventFilter(this);

        auto* side_layout = new QVBoxLayout(d_func()->side_panel_);
        side_layout->setContentsMargins(0, 0, 0, 40);
        side_layout->setSpacing(0);

        // 顶部固定按钮：固定时侧栏常驻，取消固定后缩成窄栏、悬停展开
        auto* pin_btn_layout = new QHBoxLayout;
        pin_btn_layout->setSpacing(0);
        d_func()->side_pin_button_ = new QToolButton(d_func()->side_panel_);
        d_func()->side_pin_button_->setObjectName(QStringLiteral("side-pin-button"));
        d_func()->side_pin_button_->setCheckable(true);
        d_func()->side_pin_button_->setChecked(d_func()->side_pinned_);
        d_func()->side_pin_button_->setFixedSize(26, 26);
        d_func()->side_pin_button_->setIconSize(QSize(16, 16));
        d_func()->side_pin_button_->setCursor(Qt::PointingHandCursor);
        d_func()->side_pin_button_->setFocusPolicy(Qt::NoFocus);
        if (tabs_at_right) {
            pin_btn_layout->setContentsMargins(10, 8, 14, 6);
            pin_btn_layout->addStretch(1);
            pin_btn_layout->addWidget(d_func()->side_pin_button_);
        } else {
            pin_btn_layout->setContentsMargins(14, 8, 10, 6);
            pin_btn_layout->addWidget(d_func()->side_pin_button_);
            pin_btn_layout->addStretch(1);
        }
        side_layout->addLayout(pin_btn_layout);
        connect(d_func()->side_pin_button_, &QToolButton::clicked, this, &MainWindowBase::ToggleSidePanel);
        UpdateSidePinIcon();

        d_func()->tab_scroll_ = new TabScrollFrame(Qt::Vertical, d_func()->side_panel_);
        d_func()->tab_scroll_->SetTabBar(tabs);
        side_layout->addSpacerItem(new QSpacerItem(1, 5, QSizePolicy::Minimum, QSizePolicy::Fixed));
        side_layout->addWidget(d_func()->tab_scroll_, 1);

        d_func()->side_animation_ = new QVariantAnimation(this);
        d_func()->side_animation_->setDuration(kSideAnimationMs);
        d_func()->side_animation_->setEasingCurve(QEasingCurve::OutCubic);
        connect(d_func()->side_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
            if (d_func()->side_panel_ == nullptr) {
                return;
            }
            d_func()->side_panel_->setFixedWidth(value.toInt());
            // 右侧停靠时左边界随宽度变化，需要每帧跟着重新贴边
            LayoutSidePanel();
            UpdateSidePanelDrawerProperty(d_func()->side_panel_->width());
            // 固定展开/收起时内容跟着平移；悬停抽屉只动面板
            if (d_func()->side_reserving_) {
                UpdateContentInset(value.toInt());
            }
        });
        connect(d_func()->side_animation_, &QVariantAnimation::finished, this, [this] {
            LayoutSidePanel();
            if (d_func()->side_panel_ != nullptr) {
                UpdateSidePanelDrawerProperty(d_func()->side_panel_->width());
            }
            if (d_func()->side_reserving_ && d_func()->side_panel_ != nullptr) {
                UpdateContentInset(d_func()->side_panel_->width());
            }
        });

        auto* content = new QWidget(central);
        content->setObjectName(QStringLiteral("content-area"));
        // 横幅和页面栈同处一列：侧栏一侧的内边距就是浮层占用的宽度，
        // 两者一起被推开，横幅不会再被面板盖住
        d_func()->content_layout_ = new QVBoxLayout(content);
        d_func()->content_layout_->setSpacing(design_tokens::kSpaceXs);
        d_func()->content_layout_->addWidget(d_func()->stack_, 1);
        central_area_layout->addWidget(content, 1);
        d_func()->content_side_inset_ = initial_side_width;
    } else {
        // 水平标签直接进标题栏：隐藏标题文字，标签占标题栏左侧
        d_func()->title_bar_->SetTitleVisible(false);
        d_func()->title_bar_->style()->unpolish(d_func()->title_bar_);
        d_func()->title_bar_->style()->polish(d_func()->title_bar_);
        // 标签条套一层滚动容器：溢出时两端出现箭头，标签条本身不再画滚动按钮
        d_func()->tab_scroll_ = new TabScrollFrame(Qt::Horizontal, this);
        d_func()->tab_scroll_->SetTabBar(tabs);
        d_func()->tab_scroll_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        d_func()->tab_scroll_->setFixedHeight(kTabStripHeight);
        // 只放行可见标签区和两端箭头；容器本身不注册，否则整条标题栏都不能拖
        if (d_func()->title_bar_ != nullptr) {
            d_func()->title_bar_->AddExtraWidget(d_func()->tab_scroll_);
            d_func()->window_agent_->setHitTestVisible(d_func()->tab_scroll_->HitTestArea(), true);
            d_func()->window_agent_->setHitTestVisible(d_func()->tab_scroll_->PrevButton(), true);
            d_func()->window_agent_->setHitTestVisible(d_func()->tab_scroll_->NextButton(), true);
        }
        // 顶部模式也包一层同名容器，页面栈路径与左侧模式保持一致
        auto* content = new QWidget(central);
        content->setObjectName(QStringLiteral("content-area"));
        d_func()->content_layout_ = new QVBoxLayout(content);
        d_func()->content_layout_->setSpacing(design_tokens::kSpaceXs);
        d_func()->content_layout_->addWidget(d_func()->stack_, 1);
        central_area_layout->addWidget(content, 1);
    }
    UpdateContentMargins();

    // setCentralWidget 会删掉旧的中央区（页面栈已先摘走，不受影响）
    setCentralWidget(central);
    d_func()->central_ = central;
    d_func()->tabs_ = tabs;
    if (d_func()->side_panel_ != nullptr) {
        LayoutSidePanel();
        // 动态重建时新控件默认是隐藏的，setCentralWidget 只显示中央区
        d_func()->side_panel_->show();
        d_func()->side_panel_->raise();
    }
    // 水平模式下标签挂在标题栏扩展区里，同样需要显式显示
    tabs->show();
    // 中央区尺寸变化时要重排侧栏浮层；横幅自己进布局，不用再算几何
    central->installEventFilter(this);
    // 横幅组换个新中央区挂载，位置按配置决定
    ApplyBannerPlacement();
    UpdateFullScreenChrome();
}

void MainWindowBase::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    LayoutSidePanel();
}

void MainWindowBase::showEvent(QShowEvent* event) {
    QMainWindow::showEvent(event);
    ApplyWindowMaterial();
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
    if (d_func()->tabs_ != nullptr) {
        d_func()->current_page_ = d_func()->tabs_->currentIndex();
    }
    BuildUi();
}

void MainWindowBase::LayoutSidePanel() {
    if (d_func()->side_panel_ == nullptr || d_func()->central_ == nullptr) {
        return;
    }
    const int x = d_func()->side_panel_at_right_ ? d_func()->central_->width() - d_func()->side_panel_->width() : 0;
    d_func()->side_panel_->setGeometry(x, 0, d_func()->side_panel_->width(), d_func()->central_->height());
}

void MainWindowBase::UpdateContentInset(int width) {
    d_func()->content_side_inset_ = width;
    UpdateContentMargins();
}

void MainWindowBase::UpdateContentMargins() {
    if (d_func()->content_layout_ == nullptr) {
        return;
    }
    // 一层布局同时管两件事：侧栏浮层占位和画布边框留白。
    // 普通窗口留 1px 给圆角卡片露出画布底色，贴标题栏/侧栏的一边留 0；
    // 最大化与全屏时边框全部去掉，只保留侧栏占位。
    const bool show_border = !isMaximized() && !isFullScreen();
    QMargins margins;
    if (show_border) {
        if (d_func()->side_panel_ == nullptr) {
            margins = QMargins(1, 0, 1, 1);
        } else {
            margins = d_func()->side_panel_at_right_ ? QMargins(1, 1, 0, 1) : QMargins(0, 1, 1, 1);
        }
    }
    if (d_func()->side_panel_ != nullptr) {
        if (d_func()->side_panel_at_right_) {
            margins.setRight(d_func()->content_side_inset_);
        } else {
            margins.setLeft(d_func()->content_side_inset_);
        }
    }
    if (margins == d_func()->content_layout_->contentsMargins()) {
        return;
    }
    d_func()->content_layout_->setContentsMargins(margins);
}

void MainWindowBase::ApplyBannerPlacement() {
    if (d_func()->banner_host_ == nullptr) {
        return;
    }
    const QString anchor = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigBannerAnchor),
                                                                  QString::fromLatin1(kConfigBannerAnchorDefault));
    d_func()->banner_anchor_ =
        anchor == QLatin1String(kAppearanceBannerAnchorBottom) ? BannerAnchor::kBottom : BannerAnchor::kTop;
    const QString growth = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigBannerGrowth),
                                                                  QString::fromLatin1(kConfigBannerGrowthDefault));
    d_func()->banner_growth_ =
        growth == QLatin1String(kAppearanceBannerGrowthUp) ? BannerGrowth::kUp : BannerGrowth::kDown;
    d_func()->banner_host_->SetGrowth(d_func()->banner_growth_);

    if (d_func()->content_layout_ != nullptr) {
        d_func()->content_layout_->removeWidget(d_func()->banner_host_);
        if (d_func()->banner_anchor_ == BannerAnchor::kTop) {
            d_func()->content_layout_->insertWidget(0, d_func()->banner_host_);
        } else {
            d_func()->content_layout_->addWidget(d_func()->banner_host_);
        }
    }
}

void MainWindowBase::UpdateSidePinIcon() {
    if (d_func()->side_pin_button_ == nullptr) {
        return;
    }
    // 侧栏底色是主色时图标按主色反色；毛玻璃下侧栏透明，改取墨色
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const QColor color = d_func()->backdrop_active_ ? theme.ink : theme.chrome_text;
    const QString path =
        d_func()->side_pinned_ ? QStringLiteral(":/window-bar/pin.svg") : QStringLiteral(":/window-bar/un_pin.svg");
    d_func()->side_pin_button_->setIcon(QIcon(TintPixmap(QIcon(path).pixmap(16, 16), color)));
    d_func()->side_pin_button_->setToolTip(d_func()->side_pinned_ ? QStringLiteral("取消固定侧栏")
                                                                  : QStringLiteral("固定侧栏"));
}

void MainWindowBase::UpdateSidePanelDrawerProperty(int width) {
    if (d_func()->side_panel_ == nullptr) {
        return;
    }
    // 固定时母区域已经让出宽度；未固定且宽于窄轨时是悬浮抽屉，必须有不透明底
    const bool drawer = !d_func()->side_pinned_ && width > kSideRailWidth;
    if (d_func()->side_panel_->property("drawer").toBool() == drawer) {
        return;
    }
    d_func()->side_panel_->setProperty("drawer", drawer);
    d_func()->side_panel_->style()->unpolish(d_func()->side_panel_);
    d_func()->side_panel_->style()->polish(d_func()->side_panel_);
    d_func()->side_panel_->update();
}

bool MainWindowBase::HasBanner() const {
    return d_func()->banner_host_ != nullptr && d_func()->banner_host_->HasBanners();
}

void MainWindowBase::AddBanner(const BannerSpec& spec) {
    if (d_func()->banner_host_ != nullptr) {
        d_func()->banner_host_->AddOrUpdate(spec);
    }
}

QVariant MainWindowBase::AddBanner(const QVariant& params) {
    const QVariantMap map = params.toMap();
    BannerSpec spec;
    spec.id = map.value(QStringLiteral("id")).toString();
    spec.text = map.value(QStringLiteral("text")).toString();
    const QString kind = map.value(QStringLiteral("kind")).toString();
    if (kind == QLatin1String("warning")) {
        spec.kind = BannerKind::kWarning;
    } else if (kind == QLatin1String("action")) {
        spec.kind = BannerKind::kAction;
    }
    AddBanner(spec);
    return QVariant();
}

void MainWindowBase::RemoveBanner(const QString& id) {
    if (d_func()->banner_host_ != nullptr) {
        d_func()->banner_host_->Remove(id);
    }
}

QVariant MainWindowBase::RemoveBanner(const QVariant& id) {
    RemoveBanner(id.toString());
    return QVariant();
}

void MainWindowBase::AnimateSidePanel(int target_width) {
    if (d_func()->side_panel_ == nullptr || d_func()->side_animation_ == nullptr) {
        return;
    }
    d_func()->side_animation_->stop();
    d_func()->side_animation_->setStartValue(d_func()->side_panel_->width());
    d_func()->side_animation_->setEndValue(target_width);
    d_func()->side_animation_->start();
}

void MainWindowBase::SetTabPosition(const QString& position) {
    QString normalized = QString::fromLatin1(kAppearanceTabPositionTop);
    if (position == QLatin1String(kAppearanceTabPositionLeft)) {
        normalized = QString::fromLatin1(kAppearanceTabPositionLeft);
    } else if (position == QLatin1String(kAppearanceTabPositionRight)) {
        normalized = QString::fromLatin1(kAppearanceTabPositionRight);
    }
    const QString current = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigTabPosition),
                                                                   QString::fromLatin1(kConfigTabPositionDefault));
    if (current == normalized) {
        return;
    }
    ConfigManager::instance().set(QString::fromLatin1(kConfigTabPosition), normalized);
    ConfigManager::instance().sync();
}

void MainWindowBase::ToggleSidePanel() {
    if (d_func()->side_panel_ == nullptr) {
        return;
    }
    d_func()->side_pinned_ = !d_func()->side_pinned_;
    d_func()->side_reserving_ = true;
    UpdateSidePanelDrawerProperty(d_func()->side_panel_->width());
    if (d_func()->side_pin_button_ != nullptr) {
        d_func()->side_pin_button_->setChecked(d_func()->side_pinned_);
    }
    UpdateSidePinIcon();
    // 先按当前面板宽度定住内边距，避免从悬停抽屉切到固定时内容跳一下
    UpdateContentInset(d_func()->side_panel_->width());
    AnimateSidePanel(d_func()->side_pinned_ ? design_tokens::kSideExpandedWidth : kSideRailWidth);
}

void MainWindowBase::ShowRestartBar() {
    // 重启提示也是普通横幅：同 id 再调只会更新，不重复创建
    BannerSpec spec;
    spec.id = QStringLiteral("restartHintBar");
    spec.text = QStringLiteral("有设置需要重启才能生效");
    spec.kind = BannerKind::kAction;
    spec.actions = {
        {QStringLiteral("立即重启"), QStringLiteral("restartNowButton"), [this]() { PerformRestart(); }},
        {QStringLiteral("稍后"), QStringLiteral("restartLaterButton"),
         [this]() { RemoveBanner(QStringLiteral("restartHintBar")); }},
    };
    AddBanner(spec);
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

void MainWindowBase::UpdateCloseButtons(QTabBar* bar) {
    if (bar == nullptr) {
        return;
    }
    // 旧按钮先清掉：重建与新增页面都会走到这里。
    // 用成员表管理而不是 findChildren——TabCloseButton 没有 Q_OBJECT，
    // 按类型找会把其它 QAbstractButton 子控件一起捞出来
    for (QWidget* old_button : d_func()->close_buttons_) {
        if (old_button->parentWidget() == bar) {
            old_button->hide();
            old_button->deleteLater();
        }
    }
    d_func()->close_buttons_.clear();

    QVariantList indices;
    for (int i = 0; i < bar->count(); ++i) {
        if (i < d_func()->pages_.size()) {
            // 标签文字可能被省略，悬停提示给完整标题
            bar->setTabToolTip(i, d_func()->pages_.at(i).title);
        }
        // 第 0 页是首页，不挂关闭按钮
        QWidget* page = i < d_func()->pages_.size() ? d_func()->pages_.at(i).widget : nullptr;
        // 首页常驻：拖动标签后它可能不在下标 0，按对象认
        if (page == nullptr || page == d_func()->home_page_) {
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
        d_func()->close_buttons_.append(button);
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
    for (QWidget* widget : d_func()->close_buttons_) {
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
    if (page == nullptr || d_func()->pages_.isEmpty() || d_func()->home_page_ == page) {
        return;
    }
    int index = -1;
    for (int i = 0; i < d_func()->pages_.size(); ++i) {
        if (d_func()->pages_.at(i).widget == page) {
            index = i;
            break;
        }
    }
    if (index < 0) {
        return;
    }
    const QWidget* scroll = d_func()->pages_.at(index).scroll;
    const bool was_current = d_func()->stack_ != nullptr && d_func()->stack_->currentWidget() == scroll;

    d_func()->pages_.removeAt(index);
    if (d_func()->stack_ != nullptr && scroll != nullptr) {
        d_func()->stack_->removeWidget(const_cast<QWidget*>(scroll));
    }
    if (d_func()->tabs_ != nullptr) {
        d_func()->tabs_->removeTab(index);
        // 后面的标签下标都前移了，叉要按新下标重挂。
        // 不刷新的话旧按钮留在原位置，点它按的是刚删掉的那页，剩下的页就关不掉
        UpdateCloseButtons(d_func()->tabs_);
    }
    // 页面连同它的滚动容器一起销毁；先断关系再延后删，避免当前信号栈里用悬空指针
    if (scroll != nullptr) {
        const_cast<QWidget*>(scroll)->deleteLater();
    }
    emit PageRemoved(page);
    if (was_current) {
        // 回首页：它的下标可能被拖动改过
        SetCurrentPage(HomePageIndex());
    }
    if (d_func()->tabs_ != nullptr) {
        UpdateTabIcons();
    }
    if (d_func()->tab_scroll_ != nullptr) {
        d_func()->tab_scroll_->Refresh();
    }
}

int MainWindowBase::HomePageIndex() const {
    for (int i = 0; i < d_func()->pages_.size(); ++i) {
        if (d_func()->pages_.at(i).widget == d_func()->home_page_) {
            return i;
        }
    }
    return 0;
}

QVariant MainWindowBase::RemovePage(const QVariant& page) {
    QWidget* target = nullptr;
    if (page.type() != QVariant::String) {
        // funq 的 JSON 数字到这里可能已经变成 double / long long，统一转下标
        const int index = page.toInt();
        if (index > 0 && index < d_func()->pages_.size()) {
            target = PageAt(index);
        }
    } else {
        const QString key = page.toString();
        for (int i = 1; i < d_func()->pages_.size(); ++i) {
            QWidget* widget = d_func()->pages_.at(i).widget;
            if (widget == nullptr) {
                continue;
            }
            if (widget->objectName() == key || d_func()->pages_.at(i).title == key) {
                target = widget;
                break;
            }
        }
    }
    // 首页常驻：RemovePage(QWidget*) 里会拒绝，这里要如实返回失败
    if (target == nullptr || target == d_func()->home_page_) {
        return QVariant(false);
    }
    RemovePage(target);
    return QVariant(true);
}

void MainWindowBase::ApplyAppearance() {
    // 样式层的材质档位按实际生效的效果走：mica 用云母透明度，
    // acrylic-material 与 Win10 退回的 dwm-blur 都用更实的亚克力透明度
    QString material = QString::fromLatin1(kAppearanceWindowMaterialOff);
    if (d_func()->backdrop_active_) {
        material = d_func()->backdrop_effect_ == QStringLiteral("mica")
                       ? QString::fromLatin1(kAppearanceWindowMaterialMica)
                       : QString::fromLatin1(kAppearanceWindowMaterialAcrylic);
    }
    theme_style::ApplyStyleSheet(*qApp, theme_style::ResolveThemeSetting(), QString(), theme_style::ResolveAccentHex(),
                                 material);
#ifdef Q_OS_WIN
    // 窗口材质跟随应用内深浅主题，否则手动深色配系统浅色时云母会和内容撞色
    if (d_func()->window_agent_ != nullptr && !d_func()->backdrop_effect_.isEmpty()) {
        d_func()->window_agent_->setWindowAttribute(QStringLiteral("dark-mode"), theme_style::IsDarkTheme());
    }
#endif
    if (d_func()->title_bar_ != nullptr) {
        d_func()->title_bar_->RefreshTitleColor();
    }
    // 标签条装了自定义样式，QSS 管不到它，底色只能按新主题重算一遂；
    // 标签图标是按配色染好的位图，不重染也还留着旧主题的颜色
    ApplyTabBarPalette(d_func()->tabs_, d_func()->backdrop_active_);
    UpdateTabIcons();
    if (d_func()->tab_scroll_ != nullptr) {
        const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
        d_func()->tab_scroll_->SetIconTint(d_func()->backdrop_active_ ? theme.ink_muted : QColor());
        d_func()->tab_scroll_->Refresh();
    }
    if (d_func()->side_panel_ != nullptr && d_func()->side_pin_button_ != nullptr) {
        UpdateSidePinIcon();
    }
    update();
}

void MainWindowBase::ApplyWindowMaterial() {
    d_func()->window_material_ = NormalizeWindowMaterial(ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigWindowMaterial), QString::fromLatin1(kConfigWindowMaterialDefault)));
    bool changed = false;
#ifdef Q_OS_WIN
    const bool native_ready = d_func()->window_agent_ != nullptr && isVisible();
    if (!native_ready) {
        // 窗口还没显示时原生句柄未就绪，showEvent 会再调一次
        return;
    }
    // 材质深浅先跟随应用主题，云母/亚克力的色调才和内容一致
    d_func()->window_agent_->setWindowAttribute(QStringLiteral("dark-mode"), theme_style::IsDarkTheme());
    QString desired;
    if (d_func()->window_material_ == QLatin1String(kAppearanceWindowMaterialMica)) {
        desired = QStringLiteral("mica");
    } else if (d_func()->window_material_ == QLatin1String(kAppearanceWindowMaterialAcrylic)) {
        desired = QStringLiteral("acrylic-material");
    }
    if (desired != d_func()->backdrop_effect_) {
        // 先撤掉当前材质再套新的，避免多个 backdrop 属性叠加
        if (!d_func()->backdrop_effect_.isEmpty()) {
            d_func()->window_agent_->setWindowAttribute(d_func()->backdrop_effect_, false);
            d_func()->backdrop_effect_.clear();
        }
        if (!desired.isEmpty()) {
            if (d_func()->window_agent_->setWindowAttribute(desired, true)) {
                d_func()->backdrop_effect_ = desired;
            } else if (d_func()->window_agent_->setWindowAttribute(QStringLiteral("dwm-blur"), true)) {
                // Win10 或系统不支持请求材质时退回旧式模糊背景
                d_func()->backdrop_effect_ = QStringLiteral("dwm-blur");
            }
        }
    }
    const bool active = !d_func()->backdrop_effect_.isEmpty();
    const QString effective_material = active ? (d_func()->backdrop_effect_ == QStringLiteral("mica")
                                                     ? QString::fromLatin1(kAppearanceWindowMaterialMica)
                                                     : QString::fromLatin1(kAppearanceWindowMaterialAcrylic))
                                              : QString::fromLatin1(kAppearanceWindowMaterialOff);
    changed = active != d_func()->backdrop_active_ || effective_material != d_func()->applied_material_;
#else
    d_func()->backdrop_effect_.clear();
    changed =
        d_func()->backdrop_active_ || d_func()->applied_material_ != QString::fromLatin1(kAppearanceWindowMaterialOff);
#endif
    d_func()->applied_material_ = d_func()->backdrop_effect_.isEmpty()
                                      ? QString::fromLatin1(kAppearanceWindowMaterialOff)
                                      : (d_func()->backdrop_effect_ == QStringLiteral("mica")
                                             ? QString::fromLatin1(kAppearanceWindowMaterialMica)
                                             : QString::fromLatin1(kAppearanceWindowMaterialAcrylic));
    d_func()->backdrop_active_ = !d_func()->backdrop_effect_.isEmpty();
    if (changed) {
        setProperty("backdrop", d_func()->backdrop_active_);
        if (d_func()->title_bar_ != nullptr) {
            d_func()->title_bar_->SetBackdropActive(d_func()->backdrop_active_);
        }
        if (d_func()->side_panel_ != nullptr) {
            d_func()->side_panel_->setProperty("backdrop", d_func()->backdrop_active_);
        }
        ApplyAppearance();
    }
}

QString MainWindowBase::WindowMaterial() const {
    return d_func()->window_material_;
}

bool MainWindowBase::BackdropActive() const {
    return d_func()->backdrop_active_;
}

QString MainWindowBase::BackdropEffect() const {
    return d_func()->backdrop_effect_;
}

QString MainWindowBase::UiFont() const {
    return theme_style::UiFontFamilies().join(QStringLiteral(", "));
}

bool MainWindowBase::SidePanelDrawer() const {
    return d_func()->side_panel_ != nullptr && d_func()->side_panel_->property("drawer").toBool();
}

QString MainWindowBase::TabPosition() const {
    return d_func()->tab_position_;
}

void MainWindowBase::UpdateTabIcons(QTabBar* bar) {
    if (bar == nullptr) {
        bar = d_func()->tabs_;
    }
    if (bar == nullptr) {
        return;
    }
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const int current = bar->currentIndex();
    for (int i = 0; i < bar->count() && i < d_func()->pages_.size(); ++i) {
        const QIcon& icon = d_func()->pages_.at(i).icon;
        if (icon.isNull()) {
            continue;
        }
        const QColor selected_color = theme.md3.on_secondary_container;
        const QColor color = (i == current) ? selected_color : theme.md3.on_surface_variant;
        bar->setTabIcon(i, QIcon(TintPixmap(icon.pixmap(16, 16), color)));
    }
}

void MainWindowBase::changeEvent(QEvent* event) {
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange) {
        UpdateFullScreenChrome();
    }
}

void MainWindowBase::UpdateFullScreenChrome() {
    if (d_func()->title_bar_ == nullptr) {
        return;
    }
    UpdateContentMargins();
    const bool full_screen = isFullScreen();
    const bool vertical_tabs = d_func()->side_panel_ != nullptr;
    // 水平标签只隐藏系统菜单与窗口按钮，保留标题栏和标签；
    // 垂直标签的标签在侧栏里，整条标题栏都可以隐藏
    d_func()->title_bar_->SetSystemControlsVisible(!full_screen);
    d_func()->title_bar_->setVisible(!full_screen || !vertical_tabs);
}

bool MainWindowBase::eventFilter(QObject* watched, QEvent* event) {
    if (auto* bar = qobject_cast<QTabBar*>(watched)) {
        if (event->type() == QEvent::Resize || event->type() == QEvent::Show) {
            RepositionCloseButtons(bar);
            return QMainWindow::eventFilter(watched, event);
        }
        // 顶层标签：鼠标中键点标签触发关闭，首页常驻不关
        if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonRelease) {
            auto* mouse = static_cast<QMouseEvent*>(event);
            if (mouse->button() == Qt::MiddleButton) {
                if (event->type() == QEvent::MouseButtonRelease) {
                    const int index = bar->tabAt(mouse->pos());
                    if (index >= 0 && index < d_func()->pages_.size()) {
                        QWidget* page = d_func()->pages_.at(index).widget;
                        if (page != nullptr && page != d_func()->home_page_) {
                            RemovePage(page);
                        }
                    }
                }
                return true;
            }
        }
    }
    if (watched == d_func()->central_ && event->type() == QEvent::Resize) {
        LayoutSidePanel();
        return QMainWindow::eventFilter(watched, event);
    }
    if (watched == d_func()->side_panel_) {
        // 收起状态下鼠标移入：抽屉展开；移出且没固定时缩回。
        // 悬停抽屉不占内容宽度，内边距一律钉在窄栏宽度：否则收起动画被悬停打断时，
        // 内边距会卡在中间值，面板与内容之间留下一条底色缝
        const auto pin_inset_to_rail = [this]() { UpdateContentInset(kSideRailWidth); };
        if (event->type() == QEvent::Enter && !d_func()->side_pinned_ &&
            d_func()->side_panel_->width() < design_tokens::kSideExpandedWidth) {
            pin_inset_to_rail();
            d_func()->side_reserving_ = false;
            UpdateSidePanelDrawerProperty(design_tokens::kSideExpandedWidth);
            AnimateSidePanel(design_tokens::kSideExpandedWidth);
        } else if (event->type() == QEvent::Leave && !d_func()->side_pinned_) {
            pin_inset_to_rail();
            d_func()->side_reserving_ = false;
            AnimateSidePanel(kSideRailWidth);
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindowBase::AddTitleBarWidget(QWidget* widget) {
    if (!widget || !d_func()->title_bar_) {
        return;
    }
    d_func()->title_bar_->AddExtraWidget(widget);
    d_func()->window_agent_->setHitTestVisible(widget, true);
}

void MainWindowBase::InstallWindowAgent() {
    d_func()->window_agent_ = new QWK::WidgetWindowAgent(this);
    d_func()->window_agent_->setup(this);

    d_func()->title_bar_ = new TitleBar(this, this);
    d_func()->window_agent_->setTitleBar(d_func()->title_bar_);
    d_func()->window_agent_->setHitTestVisible(d_func()->title_bar_->icon_widget(), true);
    d_func()->window_agent_->setHitTestVisible(d_func()->title_bar_->pin_button(), true);
    d_func()->window_agent_->setHitTestVisible(d_func()->title_bar_->layout_switch(), true);
    connect(d_func()->title_bar_, &TitleBar::LayoutPositionRequested, this, &MainWindowBase::SetTabPosition);
    // 应用图标左键：交给 QWindowKit 弹 Windows 原生系统菜单
    connect(d_func()->title_bar_, &TitleBar::SystemMenuRequested, this,
            [this](const QPoint& global_pos) { d_func()->window_agent_->showSystemMenu(global_pos); });
    d_func()->window_agent_->setSystemButton(QWK::WindowAgentBase::Minimize, d_func()->title_bar_->min_button());
    d_func()->window_agent_->setSystemButton(QWK::WindowAgentBase::Maximize, d_func()->title_bar_->max_button());
    d_func()->window_agent_->setSystemButton(QWK::WindowAgentBase::Close, d_func()->title_bar_->close_button());

    setMenuWidget(d_func()->title_bar_);

    connect(d_func()->title_bar_, &TitleBar::PinRequested, this, [this](bool pin) {
        if (isHidden() || isMinimized() || isMaximized() || isFullScreen()) {
            return;
        }
        setWindowFlag(Qt::WindowStaysOnTopHint, pin);
        show();
        d_func()->title_bar_->pin_button()->setChecked(pin);
    });
    connect(d_func()->title_bar_, &TitleBar::MinimizeRequested, this, &QWidget::showMinimized);
    connect(d_func()->title_bar_, &TitleBar::MaximizeRequested, this, [this](bool max) {
        if (max) {
            showMaximized();
        } else {
            showNormal();
        }
        EmulateLeaveEvent(d_func()->title_bar_->max_button());
    });
    connect(d_func()->title_bar_, &TitleBar::CloseRequested, this, &QWidget::close);
}

void MainWindowBase::ToggleFullScreen() {
    if (isFullScreen()) {
        if (d_func()->fullscreen_was_maximized_) {
            showMaximized();
        } else {
            showNormal();
        }
        return;
    }

    d_func()->fullscreen_was_maximized_ = isMaximized();
    showFullScreen();
}
