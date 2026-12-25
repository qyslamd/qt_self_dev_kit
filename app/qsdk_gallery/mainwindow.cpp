#include "mainwindow.h"

#include "config/app_config_defs.h"
#include "config/config_manager.h"
#include "funq_embed/funq_embed.h"
#include "logging/logger.h"
#include "logging/log_panel.h"
#include "pages/about/about_page.h"
#include "pages/controls/controls_page.h"
#include "pages/gauges/gauges_page.h"
#include "pages/grid/tile_grid_page.h"
#include "pages/guide/tour_topics.h"
#include "pages/help_doc/docs_viewer_page.h"
#include "pages/home/home_page.h"
#include "pages/ring/ring_page.h"
#include "pages/settings/settings_page.h"
#include "pages/stylesheet/stylesheet_gallery_page.h"
#include "pages/tetris/tetris_page.h"
#include "shell/mainwindow_base.h"
#include "tour/tour_bridge.h"
#include "tour/tour_controller.h"
#include "pages/guide/tour_homepage.h"
#include "tour/tour_overlay.h"
#include "widgets/toast.h"

#include <QFrame>
#include <QGuiApplication>
#include <QLabel>
#include <QList>
#include <QPalette>
#include <QPointer>
#include <QResizeEvent>
#include <QScreen>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {

// 启动时读回上次的窗口尺寸；越界的值夹回可用范围，
// 再夹到当前屏幕可用区域内，避免窗口落在屏幕外
QSize LoadWindowSize() {
    const int saved_width =
        ConfigManager::instance().get<int>(QString::fromLatin1(kConfigWindowWidth), kConfigWindowDefaultWidth);
    const int saved_height =
        ConfigManager::instance().get<int>(QString::fromLatin1(kConfigWindowHeight), kConfigWindowDefaultHeight);
    QSize size(qBound(640, saved_width, 4096), qBound(480, saved_height, 2160));
    if (const QScreen* screen = QGuiApplication::primaryScreen()) {
        size = size.boundedTo(screen->availableGeometry().size());
    }
    return size;
}

// 页面滚动容器：页面的最小高度只影响滚动内容，不再顶住整个窗口的最小高度，
// 窗口才能被拖小。容器名字与 pageScroll 属性供 QSS 与 funq 别名表定位。
QWidget* WrapPageScroll(QWidget* page) {
    auto* scroll_area = new QScrollArea();
    scroll_area->setObjectName(page->objectName().isEmpty() ? QStringLiteral("page-scroll")
                                                             : page->objectName() + QStringLiteral("-scroll"));
    scroll_area->setFrameShape(QFrame::NoFrame);
    scroll_area->setWidgetResizable(true);
    scroll_area->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll_area->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    // 用动态属性把页面滚动容器和业务自己用的 QScrollArea 区分开，
    // 底座给 QScrollArea 配了边框与圆角，靠这个属性覆盖成无边框无底色
    scroll_area->setProperty("pageScroll", true);
    scroll_area->setBackgroundRole(QPalette::NoRole);
    scroll_area->viewport()->setAutoFillBackground(false);
    scroll_area->setWidget(page);
    return scroll_area;
}

// 退出前把窗口尺寸写回配置，下次启动按它恢复
void SaveWindowSize(const QSize& size) {
    if (!size.isValid() || size.isEmpty()) {
        return;
    }
    auto& cfg = ConfigManager::instance();
    cfg.set<int>(QString::fromLatin1(kConfigWindowWidth), size.width());
    cfg.set<int>(QString::fromLatin1(kConfigWindowHeight), size.height());
    cfg.sync();
}

}  // namespace

MainWindow::MainWindow(QWidget* parent) : MainWindowBase(parent) {
    InitUi();
    InitSignals();
    UpdateFunqBanner();
}

MainWindow::~MainWindow() {}

bool MainWindow::PickModeActive() const {
    return funq_embed::PickMode::Instance().IsActive();
}

QWidget* MainWindow::EnsurePageForTour(const QString& id) {
    if (id == QLatin1String("home")) {
        QWidget* home = findChild<QWidget*>(QStringLiteral("home-page"));
        for (int i = 0; home != nullptr && i < PageCount(); ++i) {
            QWidget* root = PageAt(i);
            if (root == home || (root != nullptr && root->isAncestorOf(home))) {
                SetCurrentPage(i);
                return home;
            }
        }
        return home;
    }
    OpenPage(id);
    return open_pages_.value(id, nullptr);
}

void MainWindow::ShowLogsPage() {
    OpenPage(QStringLiteral("logs"));
}

void MainWindow::InitUi() {
    setWindowTitle(QStringLiteral("qsdk_gallery"));
    // 上次退出时的窗口尺寸（设置页的预设与手动拖拽都会写回去）
    const QSize saved_size = LoadWindowSize();
    window_size_tracker_.Set(saved_size);
    resize(saved_size);

    // 引导控制器与外部高亮桥常驻：脚本可以高亮任意控件，和引导页开没开无关
    tour_controller_ = new TourController(this);
    tour_controller_->setViewport(this);
    RegisterAppTourTopics(this, tour_controller_);
    tour_bridge_ = std::make_unique<TourBridge>(this, tour_controller_->overlay());
    InitHomePage();
}

void MainWindow::InitHomePage() {
    // 页面清单只管"怎么造"；建出来的实例由 open_pages_ 记账，关掉时删掉
    specs_ = {
        {QStringLiteral("guide"), QStringLiteral("引导演示"),
         QStringLiteral("功能引导主页：选一个主题，直接在真实界面上高亮并操作。"),
         QIcon(QStringLiteral(":/icons/guide.svg")),
         [this]() {
             auto* page = new TourHomePage(tour_controller_, this, true);
             page->setObjectName(QStringLiteral("guide-page"));
             page->setHeading(QStringLiteral("功能引导"), QStringLiteral("选择一个主题，直接操作当前界面"));
             return page;
         }},

        {QStringLiteral("tetris"), QStringLiteral("俄罗斯方块"),
         QStringLiteral("纯模型加自绘棋盘；固定种子时可以用 funq 自动对局。"),
         QIcon(QStringLiteral(":/icons/tetris.svg")), [this]() { return new TetrisPage(this); }},
        {QStringLiteral("donut"), QStringLiteral("环形菜单"),
         QStringLiteral(
             "环形导航合集：DonutMenu、RadialNavigator、RadialNavigatorV1、MultiRingMenu 与 BaguaWheel 并排展示。"),
         QIcon(QStringLiteral(":/icons/donut.svg")), [this]() { return new RingPage(this); }},
        {QStringLiteral("tilegrid"), QStringLiteral("磁贴网格"),
         QStringLiteral("多尺寸磁贴网格：自动排列、自由布局、拖拽重排与调试覆盖层。"),
         QIcon(QStringLiteral(":/icons/layout-top.svg")), [this]() { return new TileGridPage(this); }},
        {QStringLiteral("controls"), QStringLiteral("控件库"),
         QStringLiteral("按钮、输入、进度、日期时间、图表与反馈控件；左侧选控件，右侧实时调属性。"),
         QIcon(QStringLiteral(":/icons/toolbox.svg")),
         [this]() {
             auto* page = new ControlsPage(this);
             connect(page, &ControlsPage::PageRequested, this, [this](const QString& id) { OpenPage(id); });
             return page;
         }},
        {QStringLiteral("gauges"), QStringLiteral("仪表盘"),
         QStringLiteral("仪表盘族与自绘进度条：圆弧、圆环、半圆、指针、姿态仪与进度变体；左侧选控件，右侧实时调属性。"),
         QIcon(QStringLiteral(":/icons/gauge.svg")), [this]() { return new GaugesPage(this); }},
        {QStringLiteral("stylesheet"), QStringLiteral("样式表外观"),
         QStringLiteral("base 样式表覆盖到的控件按分类展示：列表、树、表格、按钮、勾选、输入、容器、文本、"
                        "菜单与栏、进度、滚动条、选项卡与窗口。"),
         QIcon(QStringLiteral(":/icons/toolbox.svg")),
         [this]() { return new StyleSheetGalleryPage(this); }},
        {QStringLiteral("docs"), QStringLiteral("文档中心"),
         QStringLiteral("应用内 Markdown 文档阅读器：文档树、大纲、查找、缩放与阅读外观。"),
         QIcon(QStringLiteral(":/icons/markdown.svg")), [this]() { return new DocsViewerPage(this); }, false},
        {QStringLiteral("about"), QStringLiteral("关于"), QStringLiteral("版本、Qt 版本与半色调字标。"),
         QIcon(QStringLiteral(":/icons/info.svg")), [this]() { return new AboutPage(this); }},
        {QStringLiteral("logs"), QStringLiteral("日志"),
         QStringLiteral("运行日志：级别/模块/文本过滤、搜索高亮与跟随末尾。"),
         QIcon(QStringLiteral(":/icons/log.svg")),
         [this]() {
             auto* page = new QWidget(this);
             page->setObjectName(QStringLiteral("logs-page"));
             auto* layout = new QVBoxLayout(page);
             layout->setContentsMargins(0, 0, 0, 0);
             layout->addWidget(new LogPanel(page));
             return page;
         },
         false},
        {QStringLiteral("settings"), QStringLiteral("设置"), QStringLiteral("主题、主题色、界面缩放与调试服务。"),
         QIcon(QStringLiteral(":/icons/settings.svg")), [this]() { return new SettingsPage(this); }},
        {QStringLiteral("test_add_50_pages"), QStringLiteral("测试添加50个页面"),
         QStringLiteral("用于测试大量页面的情况。"), QIcon(QStringLiteral(":/icons/settings.svg")),
         [this]() { return new QWidget(this); }},
        {QStringLiteral("add_all"), QStringLiteral("添加所有页面"), QStringLiteral("除了主页和50测试页面外全部添加"),
         QIcon(QStringLiteral(":/icons/settings.svg")), [this]() { return new QWidget(this); }},
    };

    QList<HomePageEntry> entries;
    for (const PageSpec& spec : specs_) {
        entries.append(HomePageEntry{spec.id, spec.title, spec.description, spec.icon});
    }
    Logger::Log(LogLevel::kDebug, "UI", QStringLiteral("主页注册卡片: %1 个").arg(entries.size()));
    auto* home = new HomePage(entries, this);
    AddPage(QStringLiteral("首页"), WrapPageScroll(home), QIcon(QStringLiteral(":/icons/home.svg")));
    // 用 lambda 转一层：OpenPage 有 QString 和 QVariant 两个重载，直接取函数指针会歧义
    connect(home, &HomePage::PageRequested, this, [this](const QString& id) { OpenPage(id); });

    // 页面被叉掉时把账本里的记录清掉，下次点卡片重新构造；
    // 引导页被关掉时顺手停掉正在播放的引导浮层
    connect(this, &MainWindowBase::PageRemoved, this, [this](QWidget* page) {
        for (auto it = open_pages_.begin(); it != open_pages_.end(); ++it) {
            if (it.value() == page) {
                open_pages_.erase(it);
                break;
            }
        }
        if (page != nullptr && page->objectName() == QLatin1String("guide-page") && tour_controller_ != nullptr) {
            tour_controller_->stop();
        }
        Logger::Log(LogLevel::kInfo, "UI",
                    QStringLiteral("关闭页面: %1")
                        .arg(page != nullptr ? page->objectName() : QStringLiteral("(null)")));
    });
}

void MainWindow::InitSignals() {
    InitFunqSignals();
    // 改了需要重启的项就浮出提示条；配置键清单属于应用层
    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        for (const char* item : kConfigRestartRequiredKeys) {
            if (key == QLatin1String(item)) {
                Logger::Log(LogLevel::kWarn, "CONFIG",
                            QStringLiteral("修改了需要重启的配置项: %1").arg(key));
                ShowRestartBar();
                return;
            }
        }
    });
    // 退出前保存窗口尺寸；析构晚于 aboutToQuit，此刻窗口还活着
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, [this]() {
        const QSize normal_size = window_size_tracker_.NormalSize();
        SaveWindowSize(normal_size.isEmpty() ? size() : normal_size);
    });
}

void MainWindow::SetWindowSize(const QSize& size) {
    if (size.isEmpty()) {
        return;
    }
    ConfigManager::instance().set<int>(QString::fromLatin1(kConfigWindowWidth), size.width());
    ConfigManager::instance().set<int>(QString::fromLatin1(kConfigWindowHeight), size.height());
    ConfigManager::instance().sync();
    if (isMaximized() || isFullScreen()) {
        showNormal();
    }
    window_size_tracker_.Set(size);
    resize(size);
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    MainWindowBase::resizeEvent(event);
    window_size_tracker_.OnResize(event->size(), !isMaximized() && !isFullScreen() && !isMinimized());
    Q_EMIT WindowSizeChanged(size());
}

QVariant MainWindow::ApplyWindowSize(const QVariant& params) {
    const QVariantMap args = params.toMap();
    const int width = args.value(QStringLiteral("width")).toInt();
    const int height = args.value(QStringLiteral("height")).toInt();
    if (width <= 0 || height <= 0) {
        return false;
    }
    SetWindowSize(QSize(width, height));
    return true;
}

QVariant MainWindow::AddTestPages(const QVariant& count) {
    const int total = qBound(0, count.toInt(), 200);
    const int serial = ++test_page_serial_;
    QStringList names;
    for (int i = 0; i < total; ++i) {
        auto* page = new QWidget(this);
        const QString name = QStringLiteral("test-page-%1-%2").arg(serial).arg(i);
        page->setObjectName(name);
        QWidget* root = WrapPageScroll(page);
        AddPage(QStringLiteral("测试 %1").arg(i + 1), root);
        names.append(root->objectName());
    }
    return QVariant(names);
}

void MainWindow::InitFunqSignals() {
    // 调试服务的状态横幅：壳层只提供横幅接口，文案和时机留在应用层
    funq_embed::Server& server = funq_embed::Server::Instance();
    connect(&server, &funq_embed::Server::ServerStarted, this, [this](int) { UpdateFunqBanner(); });
    connect(&server, &funq_embed::Server::ClientCountChanged, this, [this](int count) {
        automation_client_count_ = count;
        UpdateFunqBanner();
    });
}

void MainWindow::UpdateFunqBanner() {
    const int port = funq_embed::Server::Instance().Port();
    if (port <= 0) {
        RemoveBanner(QStringLiteral("funq-notice"));
        return;
    }
    BannerSpec spec;
    spec.id = QStringLiteral("funq-notice");
    // 有客户端连着就换成更强的一句：用户得知道现在动的不是他自己；
    // 客户端全断开后退回"服务端开着"的那句
    const bool controlled = automation_client_count_ > 0;
    spec.kind = controlled ? BannerKind::kWarning : BannerKind::kInfo;
    if (controlled) {
        spec.text = QStringLiteral("您的应用正在被外部自动化工具控制");
    } else {
        const bool from_env = !funq_embed::EnableEnv().isEmpty();
        spec.text = from_env ? QStringLiteral("调试服务已开启：127.0.0.1:%1（由环境变量 QSDK_FUNQ 开启）").arg(port)
                             : QStringLiteral("调试服务已开启：127.0.0.1:%1，外部工具可以连接并操作本应用").arg(port);
    }
    AddBanner(spec);
}

QVariant MainWindow::OpenPage(const QVariant& id) {
    const QString key = id.toString();
    for (const PageSpec& spec : specs_) {
        if (spec.id == key || spec.title == key) {
            OpenPage(spec.id);
            return QVariant(true);
        }
    }
    Logger::Log(LogLevel::kWarn, "UI", QStringLiteral("请求的页面不存在: %1").arg(key));
    return QVariant(false);
}

void MainWindow::OpenPage(const QString& id) {
#define Test
#ifdef Test
    if (id == QStringLiteral("test_add_50_pages")) {
        static bool kPagesAdded = false;
        if (!kPagesAdded) {
            for (int i = 0; i < 50; i++) {
                auto name = QStringLiteral("测试Tab-%1").arg(i);
                auto* page = new QLabel(name);
                page->setAlignment(Qt::AlignCenter);
                if (page == nullptr) {
                    continue;
                }
                AddPage(name, page);
            }
            kPagesAdded = true;
        } else {
            ShowToast(this, QStringLiteral("50个测试页面已经添加，无需重复"), ToastKind::kWarning);
        }
        return;
    } else if (id == QStringLiteral("add_all")) {
        static bool kPagesAdded = false;
        if (!kPagesAdded) {
            for (auto const& pageId : QStringList{
                     "guide",
                     "tetris",
                     "donut",
                     "tilegrid",
                     "controls",
                     "gauges",
                     "stylesheet",
                     "docs",
                     "about",
                     "logs",
                     "settings",
                 }) {
                OpenPage(pageId);
            }
            kPagesAdded = true;
        } else {
            ShowToast(this, QStringLiteral("所有测试页面已经添加，无需重复"), ToastKind::kWarning);
        }
        return;
    }
#endif

    // 已经开着就切过去，不重复造
    if (QWidget* opened = open_pages_.value(id, nullptr)) {
        for (int i = 0; i < PageCount(); ++i) {
            if (PageAt(i) == opened) {
                SetCurrentPage(i);
                Logger::Log(LogLevel::kDebug, "UI",
                            QStringLiteral("切换到已打开页面: %1").arg(id));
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
            Logger::Log(LogLevel::kError, "UI",
                        QStringLiteral("页面创建失败: %1").arg(spec.title));
            return;
        }
        QWidget* root = spec.wrap_scroll ? WrapPageScroll(page) : page;
        AddPage(spec.title, root, spec.icon);
        open_pages_.insert(id, root);
        SetCurrentPage(PageCount() - 1);
        Logger::Log(LogLevel::kInfo, "UI", QStringLiteral("打开页面: %1").arg(spec.title));
        return;
    }
    Logger::Log(LogLevel::kWarn, "UI", QStringLiteral("请求的页面不存在: %1").arg(id));
}
