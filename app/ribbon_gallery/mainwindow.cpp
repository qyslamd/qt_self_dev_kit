#include "mainwindow.h"

#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonPanel.h"
#include "config/config_defs.h"
#include "config/config_manager.h"
#include "pages/settings/settings_page.h"
#include "theme/theme_manager.h"
#include "theme/theme_style.h"
#include "widgets/banner.h"
#include "widgets/md3_button.h"
#include "widgets/md3_checkbox.h"
#include "widgets/md3_combobox.h"
#include "widgets/md3_line_edit.h"
#include "widgets/toast.h"

#include <QAction>
#include <QCheckBox>
#include <QCloseEvent>
#include <QColor>
#include <QComboBox>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QResizeEvent>
#include <QScreen>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QTabWidget>
#include <QVBoxLayout>

namespace {

// 启动时读回上次的窗口尺寸；越界的值夹回可用范围，再夹到当前屏幕可用区域内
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

MainWindow::MainWindow(QWidget* parent) : RibbonMainWindowBase(parent) {
    setWindowTitle(QStringLiteral("Ribbon Gallery"));
    normal_size_ = LoadWindowSize();
    resize(normal_size_);
    BuildRibbon();
    BuildCentral();
    statusBar()->showMessage(QStringLiteral("SARibbon 窗口壳示例：通过外观页或下方按钮切换主题"));
}

QString MainWindow::RibbonStyleName() const {
    const SARibbonBar* bar = ribbonBar();
    if (bar == nullptr) {
        return QStringLiteral("none");
    }
    const SARibbonBar::RibbonStyles style = bar->currentRibbonStyle();
    if (SARibbonBar::isThreeRowStyle(style)) {
        return SARibbonBar::isCompactStyle(style) ? QStringLiteral("compact-three-row")
                                                  : QStringLiteral("loose-three-row");
    }
    return SARibbonBar::isCompactStyle(style) ? QStringLiteral("compact-two-row") : QStringLiteral("loose-two-row");
}

int MainWindow::CategoryCount() const {
    const SARibbonBar* bar = ribbonBar();
    return bar != nullptr ? bar->categoryPages().size() : 0;
}

bool MainWindow::DarkTheme() const {
    return theme_style::IsDarkTheme();
}

QString MainWindow::CurrentPageName() const {
    if (content_stack_ == nullptr) {
        return QStringLiteral("demo");
    }
    return content_stack_->currentIndex() == 1 ? QStringLiteral("settings") : QStringLiteral("demo");
}

void MainWindow::SetWindowSize(const QSize& size) {
    if (size.isEmpty()) {
        return;
    }
    auto& cfg = ConfigManager::instance();
    cfg.set<int>(QString::fromLatin1(kConfigWindowWidth), size.width());
    cfg.set<int>(QString::fromLatin1(kConfigWindowHeight), size.height());
    cfg.sync();
    if (isMaximized() || isFullScreen()) {
        showNormal();
    }
    normal_size_ = size;
    resize(size);
    Q_EMIT WindowSizeChanged(size);
}

QVariant MainWindow::SwitchTheme(const QVariant& theme) {
    const QString value = theme.toString().trimmed().toLower();
    if (value != QLatin1String(kAppearanceThemeLight) && value != QLatin1String(kAppearanceThemeDark) &&
        value != QLatin1String(kAppearanceThemeSystem)) {
        return QVariant(false);
    }
    ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceTheme), value);
    ShowToast(this, QStringLiteral("主题已切换：%1").arg(value), ToastKind::kInfo);
    return QVariant(true);
}

QVariant MainWindow::SwitchAccent(const QVariant& accent) {
    const QColor color(accent.toString());
    if (!color.isValid()) {
        return QVariant(false);
    }
    ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceAccent), color.name());
    return QVariant(true);
}

QVariant MainWindow::ShowPage(const QVariant& page) {
    if (content_stack_ == nullptr) {
        return QVariant(false);
    }
    int index = -1;
    if (page.type() == QVariant::String) {
        const QString name = page.toString().trimmed().toLower();
        if (name == QLatin1String("settings")) {
            index = 1;
        } else if (name == QLatin1String("demo") || name == QLatin1String("home")) {
            index = 0;
        }
    } else {
        index = page.toInt();
    }
    if (index < 0 || index >= content_stack_->count()) {
        return QVariant(false);
    }
    content_stack_->setCurrentIndex(index);
    return QVariant(true);
}

void MainWindow::BuildRibbon() {
    SARibbonBar* bar = ribbonBar();
    if (bar == nullptr) {
        return;
    }
    bar->setRibbonStyle(SARibbonBar::RibbonStyleLooseThreeRow);

    // ---------- 外观 ----------
    SARibbonCategory* appearance = bar->addCategoryPage(QStringLiteral("外观"));

    SARibbonPanel* theme_panel = appearance->addPanel(QStringLiteral("主题"));
    auto* action_light = new QAction(style()->standardIcon(QStyle::SP_DesktopIcon), QStringLiteral("浅色"), this);
    action_light->setToolTip(QStringLiteral("切换到浅色主题"));
    connect(action_light, &QAction::triggered, this, [this]() { SwitchTheme(QStringLiteral("light")); });
    theme_panel->addLargeAction(action_light);

    auto* action_dark = new QAction(style()->standardIcon(QStyle::SP_DialogResetButton), QStringLiteral("深色"), this);
    action_dark->setToolTip(QStringLiteral("切换到深色主题"));
    connect(action_dark, &QAction::triggered, this, [this]() { SwitchTheme(QStringLiteral("dark")); });
    theme_panel->addLargeAction(action_dark);

    auto* action_system =
        new QAction(style()->standardIcon(QStyle::SP_BrowserReload), QStringLiteral("跟随系统"), this);
    action_system->setToolTip(QStringLiteral("跟随系统深浅色"));
    connect(action_system, &QAction::triggered, this, [this]() { SwitchTheme(QStringLiteral("system")); });
    theme_panel->addLargeAction(action_system);

    SARibbonPanel* accent_panel = appearance->addPanel(QStringLiteral("主题色"));
    const struct {
        const char* name;
        const char* hex;
    } accents[] = {
        {"默认蓝", "#0078D4"},
        {"翠绿", "#00CC6A"},
        {"珊瑚", "#EF6950"},
        {"紫罗兰", "#8764B8"},
    };
    for (const auto& item : accents) {
        auto* action = new QAction(QString::fromUtf8(item.name), this);
        const QString hex = QString::fromLatin1(item.hex);
        connect(action, &QAction::triggered, this, [this, hex]() { SwitchAccent(hex); });
        accent_panel->addSmallAction(action);
    }

    // ---------- 功能区 ----------
    SARibbonCategory* ribbon_category = bar->addCategoryPage(QStringLiteral("功能区"));

    SARibbonPanel* style_panel = ribbon_category->addPanel(QStringLiteral("样式"));
    auto* action_loose = new QAction(QStringLiteral("宽松三行"), this);
    connect(action_loose, &QAction::triggered, this, [this]() {
        if (SARibbonBar* ribbon = ribbonBar()) {
            ribbon->setRibbonStyle(SARibbonBar::RibbonStyleLooseThreeRow);
        }
    });
    style_panel->addSmallAction(action_loose);

    auto* action_compact = new QAction(QStringLiteral("紧凑三行"), this);
    connect(action_compact, &QAction::triggered, this, [this]() {
        if (SARibbonBar* ribbon = ribbonBar()) {
            ribbon->setRibbonStyle(SARibbonBar::RibbonStyleCompactThreeRow);
        }
    });
    style_panel->addSmallAction(action_compact);

    auto* action_reapply = new QAction(QStringLiteral("重套主题"), this);
    connect(action_reapply, &QAction::triggered, this, []() { ThemeManager::Instance().Refresh(); });
    style_panel->addSmallAction(action_reapply);

    SARibbonPanel* demo_panel = ribbon_category->addPanel(QStringLiteral("交互"));
    auto* action_count =
        new QAction(style()->standardIcon(QStyle::SP_DialogApplyButton), QStringLiteral("点击计数 +1"), this);
    connect(action_count, &QAction::triggered, this, &MainWindow::BumpClickCount);
    demo_panel->addLargeAction(action_count);

    // ---------- 视图 ----------
    SARibbonCategory* view_category = bar->addCategoryPage(QStringLiteral("视图"));
    SARibbonPanel* page_panel = view_category->addPanel(QStringLiteral("页面"));
    auto* action_demo =
        new QAction(style()->standardIcon(QStyle::SP_FileDialogDetailedView), QStringLiteral("示例页"), this);
    connect(action_demo, &QAction::triggered, this, [this]() { ShowPage(0); });
    page_panel->addLargeAction(action_demo);

    auto* action_settings =
        new QAction(style()->standardIcon(QStyle::SP_FileDialogContentsView), QStringLiteral("设置"), this);
    connect(action_settings, &QAction::triggered, this, [this]() { ShowPage(1); });
    page_panel->addLargeAction(action_settings);

    // ---------- 示例 ----------
    SARibbonCategory* sample_category = bar->addCategoryPage(QStringLiteral("示例"));
    SARibbonPanel* info_panel = sample_category->addPanel(QStringLiteral("说明"));
    auto* action_info = new QAction(QStringLiteral("这是应用层建立的功能区"), this);
    action_info->setEnabled(false);
    info_panel->addSmallAction(action_info);
}

QWidget* MainWindow::BuildDemoPage() {
    auto* page = new QWidget(this);
    page->setObjectName(QStringLiteral("ribbon-demo-page"));
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("SARibbon 第二种窗口壳"), page);
    title->setObjectName(QStringLiteral("ribbon-hero-title"));
    layout->addWidget(title);

    auto* subtitle = new QLabel(
        QStringLiteral("功能区的分类、面板和动作由应用层创建；主题、主题色与 QSS 来自 qt_self_dev_kit。"), page);
    subtitle->setObjectName(QStringLiteral("ribbon-hero-subtitle"));
    subtitle->setWordWrap(true);
    layout->addWidget(subtitle);

    auto* card = new QFrame(page);
    card->setObjectName(QStringLiteral("ribbon-card"));
    auto* card_layout = new QHBoxLayout(card);
    card_layout->setContentsMargins(16, 16, 16, 16);
    card_layout->setSpacing(16);

    auto* list = new QListWidget(card);
    list->setObjectName(QStringLiteral("ribbon-demo-list"));
    list->addItems({QStringLiteral("普通 QListWidget"), QStringLiteral("应在功能区外保持底座样式"),
                    QStringLiteral("切换主题后可检查"), QStringLiteral("行背景 / 选中态 / 边框是否正常"),
                    QStringLiteral("与 SARibbon 控件互不污染")});
    list->setMinimumWidth(240);
    card_layout->addWidget(list, 1);

    auto* tabs = new QTabWidget(card);
    tabs->setObjectName(QStringLiteral("ribbon-demo-tabs"));
    auto* page_one = new QWidget(tabs);
    auto* form = new QVBoxLayout(page_one);
    form->setContentsMargins(12, 12, 12, 12);
    form->setSpacing(10);
    form->addWidget(new QLabel(QStringLiteral("普通输入控件与按钮"), page_one));
    auto* edit = new Md3LineEdit(page_one);
    edit->setPlaceholderText(QStringLiteral("QLineEdit"));
    form->addWidget(edit);
    auto* combo = new Md3ComboBox(page_one);
    combo->addItems({QStringLiteral("Md3ComboBox 选项一"), QStringLiteral("选项二"), QStringLiteral("选项三")});
    form->addWidget(combo);
    form->addWidget(new Md3CheckBox(QStringLiteral("QCheckBox"), page_one));
    auto* count_button = new Md3Button(QStringLiteral("点击计数 +1"), page_one);
    count_button->SetVariant(Md3Button::Variant::Filled);
    connect(count_button, &QAbstractButton::clicked, this, &MainWindow::BumpClickCount);
    form->addWidget(count_button);
    form->addStretch(1);
    tabs->addTab(page_one, QStringLiteral("普通控件"));

    auto* page_two = new QWidget(tabs);
    auto* second_layout = new QVBoxLayout(page_two);
    second_layout->setContentsMargins(12, 12, 12, 12);
    click_count_label_ = new QLabel(QStringLiteral("点击计数：0"), page_two);
    click_count_label_->setObjectName(QStringLiteral("ribbon-click-count"));
    second_layout->addWidget(click_count_label_);
    second_layout->addWidget(new QLabel(QStringLiteral("普通 QTabWidget 页签应与功能区页签区分"), page_two));
    second_layout->addStretch(1);
    tabs->addTab(page_two, QStringLiteral("状态"));

    card_layout->addWidget(tabs, 1);
    layout->addWidget(card, 1);
    return page;
}

void MainWindow::BuildCentral() {
    auto* root = new QWidget(this);
    root->setObjectName(QStringLiteral("ribbon-hero-root"));

    root_layout_ = new QVBoxLayout(root);
    root_layout_->setContentsMargins(24, 16, 24, 20);
    root_layout_->setSpacing(12);

    banner_host_ = new BannerHost(root);
    banner_host_->setObjectName(QStringLiteral("banner-host"));
    root_layout_->addWidget(banner_host_);

    content_stack_ = new QStackedWidget(root);
    content_stack_->setObjectName(QStringLiteral("ribbon-content-stack"));
    content_stack_->addWidget(BuildDemoPage());
    content_stack_->addWidget(new SettingsPage(content_stack_));
    root_layout_->addWidget(content_stack_, 1);

    setCentralWidget(root);

    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        if (key == QLatin1String(kConfigBannerAnchor) || key == QLatin1String(kConfigBannerGrowth)) {
            ApplyBannerPlacement();
        }
    });
    ApplyBannerPlacement();

    BannerSpec spec;
    spec.id = QStringLiteral("ribbon-demo-banner");
    spec.text = QStringLiteral("BannerHost 已移到 widgets，功能区窗口壳也能复用");
    spec.kind = BannerKind::kInfo;
    BannerAction action;
    action.text = QStringLiteral("弹出 Toast");
    action.object_name = QStringLiteral("ribbon-banner-toast");
    action.on_clicked = [this]() { ShowToast(this, QStringLiteral("来自横幅的 Toast 提示"), ToastKind::kSuccess); };
    spec.actions.append(action);
    banner_host_->AddOrUpdate(spec);
}

void MainWindow::ApplyBannerPlacement() {
    if (banner_host_ == nullptr || root_layout_ == nullptr) {
        return;
    }
    const QString anchor = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigBannerAnchor),
                                                                  QString::fromLatin1(kConfigBannerAnchorDefault));
    const QString growth = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigBannerGrowth),
                                                                  QString::fromLatin1(kConfigBannerGrowthDefault));
    banner_host_->SetGrowth(growth == QLatin1String(kAppearanceBannerGrowthUp) ? BannerGrowth::kUp
                                                                               : BannerGrowth::kDown);
    root_layout_->removeWidget(banner_host_);
    if (anchor == QLatin1String(kAppearanceBannerAnchorBottom)) {
        root_layout_->addWidget(banner_host_);
    } else {
        root_layout_->insertWidget(0, banner_host_);
    }
}

void MainWindow::BumpClickCount() {
    ++click_count_;
    if (click_count_label_ != nullptr) {
        click_count_label_->setText(QStringLiteral("点击计数：%1").arg(click_count_));
    }
    ShowToast(this, QStringLiteral("点击计数：%1").arg(click_count_), ToastKind::kSuccess);
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    RibbonMainWindowBase::resizeEvent(event);
    if (!isMaximized() && !isFullScreen() && !isMinimized()) {
        normal_size_ = event->size();
        Q_EMIT WindowSizeChanged(normal_size_);
    }
}

void MainWindow::closeEvent(QCloseEvent* event) {
    SaveWindowSize(normal_size_.isEmpty() ? size() : normal_size_);
    RibbonMainWindowBase::closeEvent(event);
}
