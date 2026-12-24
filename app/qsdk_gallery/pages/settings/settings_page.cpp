#include "settings_page.h"

#include "config/app_config_defs.h"
#include "config/app_env.h"
#include "config/config_manager.h"
#include "funq_embed/funq_embed.h"
#include "logging/logger.h"
#include "mainwindow.h"
#include "pages/settings/accent_color_grid.h"
#include "pages/settings/funq_demo_panel.h"
#include "pages/settings/tab_appearance_picker.h"
#include "theme/cursor_theme_defs.h"
#include "theme/theme_style.h"
#include "widgets/md3_color_dialog.h"
#include "widgets/no_shadow_combobox.h"
#include "widgets/quick_switch.h"
#include "widgets/segmented_switch.h"

#include <QCheckBox>
#include <QDesktopServices>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QUrl>
#include <QScrollArea>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QSpinBox>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

struct LogFormatDef {
    const char* object_name;
    const char* key;
    bool default_value;
};

const LogFormatDef kLogFormatDefs[] = {
    {"settingsLogFmtTime", kConfigLogFmtTime, kConfigLogFmtDefaultTime},
    {"settingsLogFmtLevel", kConfigLogFmtLevel, kConfigLogFmtDefaultLevel},
    {"settingsLogFmtThread", kConfigLogFmtThread, kConfigLogFmtDefaultThread},
    {"settingsLogFmtModule", kConfigLogFmtModule, kConfigLogFmtDefaultModule},
    {"settingsLogFmtSource", kConfigLogFmtSource, kConfigLogFmtDefaultSource},
    {"settingsLogFmtFunc", kConfigLogFmtFunc, kConfigLogFmtDefaultFunc},
    {"settingsLogFmtMessage", kConfigLogFmtMessage, kConfigLogFmtDefaultMessage},
};

struct LogSampleDef {
    const char* label;
    const char* object_name;
    LogLevel level;
    const char* message;
};

const LogSampleDef kLogSampleDefs[] = {
    {"Debug", "settings-log-test-debug", LogLevel::kDebug, "这是一条 Debug 示例日志：仅排查时使用"},
    {"Info", "settings-log-test-info", LogLevel::kInfo, "这是一条 Info 示例日志：常规信息记录"},
    {"Warn", "settings-log-test-warn", LogLevel::kWarn, "这是一条 Warn 示例日志：需要注意但未失败"},
    {"Error", "settings-log-test-error", LogLevel::kError, "这是一条 Error 示例日志：操作失败"},
    {"Fatal", "settings-log-test-fatal", LogLevel::kFatal, "这是一条 Fatal 示例日志：严重错误（仅演示，不会退出）"},
};

QLabel* MakeNote(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("settings-note"));
    label->setWordWrap(true);
    return label;
}

QLabel* MakeRowLabel(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("settings-label"));
    return label;
}

QLabel* MakeCardTitle(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("settings-title"));
    return label;
}

// 与 eph205 同一套徽章：重启生效的项在标题旁挂橙色徽章
QLabel* MakeRestartBadge(QWidget* parent) {
    auto* badge = new QLabel(QStringLiteral("重启生效"), parent);
    badge->setObjectName(QStringLiteral("settingsRowBadge"));
    badge->setProperty("badgeKind", QStringLiteral("restart"));
    badge->setAlignment(Qt::AlignCenter);
    return badge;
}

constexpr int kThemeSystem = 0;
constexpr int kThemeLight = 1;
constexpr int kThemeDark = 2;
constexpr int kMaterialOff = 0;
constexpr int kMaterialMica = 1;
constexpr int kMaterialAcrylic = 2;

int ThemeIndexFromSetting(const QString& setting) {
    const QString value = setting.trimmed().toLower();
    if (value == QLatin1String(kAppearanceThemeLight)) {
        return kThemeLight;
    }
    if (value == QLatin1String(kAppearanceThemeDark)) {
        return kThemeDark;
    }
    return kThemeSystem;
}

QString ThemeSettingFromIndex(int index) {
    switch (index) {
    case kThemeLight:
        return QString::fromLatin1(kAppearanceThemeLight);
    case kThemeDark:
        return QString::fromLatin1(kAppearanceThemeDark);
    default:
        return QString::fromLatin1(kAppearanceThemeSystem);
    }
}

int MaterialIndexFromSetting(const QString& setting) {
    const QString value = setting.trimmed().toLower();
    if (value == QLatin1String(kAppearanceWindowMaterialMica)) {
        return kMaterialMica;
    }
    if (value == QLatin1String(kAppearanceWindowMaterialAcrylic)) {
        return kMaterialAcrylic;
    }
    return kMaterialOff;
}

QString MaterialSettingFromIndex(int index) {
    switch (index) {
    case kMaterialMica:
        return QString::fromLatin1(kAppearanceWindowMaterialMica);
    case kMaterialAcrylic:
        return QString::fromLatin1(kAppearanceWindowMaterialAcrylic);
    default:
        return QString::fromLatin1(kAppearanceWindowMaterialOff);
    }
}

int BannerAnchorIndexFromSetting(const QString& setting) {
    return setting.trimmed().toLower() == QLatin1String(kAppearanceBannerAnchorBottom) ? 1 : 0;
}

QString BannerAnchorSettingFromIndex(int index) {
    return index == 1 ? QString::fromLatin1(kAppearanceBannerAnchorBottom)
                      : QString::fromLatin1(kAppearanceBannerAnchorTop);
}

int BannerGrowthIndexFromSetting(const QString& setting) {
    return setting.trimmed().toLower() == QLatin1String(kAppearanceBannerGrowthUp) ? 1 : 0;
}

QString BannerGrowthSettingFromIndex(int index) {
    return index == 1 ? QString::fromLatin1(kAppearanceBannerGrowthUp)
                      : QString::fromLatin1(kAppearanceBannerGrowthDown);
}

int TabPositionIndexFromSetting(const QString& setting) {
    const QString value = setting.trimmed().toLower();
    if (value == QLatin1String(kAppearanceTabPositionLeft)) {
        return 1;
    }
    if (value == QLatin1String(kAppearanceTabPositionRight)) {
        return 2;
    }
    return 0;
}

QString TabPositionSettingFromIndex(int index) {
    switch (index) {
    case 1:
        return QString::fromLatin1(kAppearanceTabPositionLeft);
    case 2:
        return QString::fromLatin1(kAppearanceTabPositionRight);
    default:
        return QString::fromLatin1(kAppearanceTabPositionTop);
    }
}

QString WindowSizeText(const QSize& size) {
    return QStringLiteral("%1x%2").arg(size.width()).arg(size.height());
}

// 常见分辨率固定列到 1920x1080（含）为止；再往上的窗口尺寸按分辨率当
// 宽高没有实际意义，且与高 DPI 的逻辑像素叠加后容易超出屏幕
QVector<QSize> CommonWindowSizes() {
    return {QSize(800, 600),  QSize(1024, 768), QSize(1280, 720),  QSize(1366, 768),
            QSize(1440, 900), QSize(1600, 900), QSize(1680, 1050), QSize(1920, 1080)};
}

}  // namespace

SettingsPage::SettingsPage(QWidget* parent) : QWidget(parent) {
    InitUi();
    InitSignals();
}

void SettingsPage::InitUi() {
    setObjectName(QStringLiteral("settings-page"));
    // QWidget 子类默认不画 QSS 背景，分类导航与内容卡片要靠 QSS 上色
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(BuildNavPane());
    root->addWidget(BuildCategoryStack(), 1);
}

QWidget* SettingsPage::BuildNavPane() {
    // 左侧常驻分类导航：分类不多，一排互斥的 QToolButton 足够，
    // 选中态交给 autoExclusive + :checked，不用再自己记账
    auto* nav_pane = new QFrame(this);
    nav_pane->setObjectName(QStringLiteral("settings-nav-pane"));
    nav_pane->setFixedWidth(220);
    auto* nav_layout = new QVBoxLayout(nav_pane);
    // 与右侧内容卡同一套 24 内边距：「设置」标题顶边和内容卡顶边齐平
    nav_layout->setContentsMargins(24, 24, 24, 24);
    nav_layout->setSpacing(10);

    auto* heading = new QLabel(QStringLiteral("设置"), nav_pane);
    heading->setObjectName(QStringLiteral("settings-nav-heading"));
    nav_layout->addWidget(heading);

    auto* nav_buttons = new QWidget(nav_pane);
    nav_buttons->setObjectName(QStringLiteral("settings-nav-buttons"));
    nav_buttons->setAttribute(Qt::WA_StyledBackground, true);
    nav_layout_ = new QVBoxLayout(nav_buttons);
    nav_layout_->setContentsMargins(4, 4, 4, 4);
    nav_layout_->setSpacing(4);
    nav_layout->addWidget(nav_buttons);
    nav_layout->addStretch(1);
    return nav_pane;
}

QWidget* SettingsPage::BuildCategoryStack() {
    page_stack_ = new QStackedWidget(this);
    page_stack_->setObjectName(QStringLiteral("settings-stack"));

    AddCategoryPage(QStringLiteral("外观"), QStringLiteral("settings-nav-appearance"), BuildAppearanceCard());
    AddCategoryPage(QStringLiteral("调试"), QStringLiteral("settings-nav-debug"), BuildDebugCard());
    AddCategoryPage(QStringLiteral("日志"), QStringLiteral("settings-nav-log"), BuildLogCard());
    AddCategoryPage(QStringLiteral("配置"), QStringLiteral("settings-nav-config"), BuildConfigCard());

    if (!nav_buttons_.isEmpty()) {
        nav_buttons_.first()->setChecked(true);
        page_stack_->setCurrentIndex(0);
    }
    return page_stack_;
}

void SettingsPage::AddCategoryPage(const QString& title, const QString& object_name, QWidget* card) {
    auto* button = new QToolButton(this);
    button->setObjectName(object_name);
    button->setText(title);
    button->setCheckable(true);
    button->setAutoExclusive(true);
    button->setToolButtonStyle(Qt::ToolButtonTextOnly);
    button->setFixedHeight(36);
    button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    button->setCursor(Qt::PointingHandCursor);
    nav_layout_->addWidget(button);
    nav_buttons_.append(button);

    auto* content = new QWidget(page_stack_);
    content->setObjectName(object_name + QStringLiteral("-content"));
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);
    layout->addWidget(card);
    layout->addStretch(1);
    // 内容区最大 810 并居中：宽屏下说明在左、控件在右，中间不再拉出一大片空白。
    content->setMaximumWidth(810);

    auto* scroll = new QScrollArea(page_stack_);
    scroll->setProperty("pageScroll", true);
    scroll->setObjectName(content->objectName() + QStringLiteral("-scroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
    scroll->setWidget(content);
    page_stack_->addWidget(scroll);
}

QWidget* SettingsPage::BuildAppearanceCard() {
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("settings-card"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 14, 18, 14);
    layout->setSpacing(10);

    auto* title = MakeCardTitle(QStringLiteral("外观"), card);
    layout->addWidget(title);

    auto* theme_row = new QHBoxLayout();
    theme_row->addWidget(MakeRowLabel(QStringLiteral("主题"), card));
    theme_row->addStretch(1);
    auto* theme_button = new SegmentedSwitch(
        QStringList{QStringLiteral("系统"), QStringLiteral("亮色"), QStringLiteral("暗色")},
        QStringList{QStringLiteral(":/icons/theme-system.svg"), QStringLiteral(":/icons/theme-light.svg"),
                    QStringLiteral(":/icons/theme-dark.svg")},
        card);
    theme_button->setObjectName(QStringLiteral("settings-theme"));
    theme_button->setToolTip(QStringLiteral("系统 / 亮色 / 暗色主题"));
    theme_button->setAccessibleName(QStringLiteral("主题模式"));
    const QString theme_setting = ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigAppearanceTheme), QString::fromLatin1(kConfigAppearanceThemeDefault));
    theme_button->SetCurrentIndex(ThemeIndexFromSetting(theme_setting), false);
    theme_button_ = theme_button;
    theme_row->addWidget(theme_button);
    layout->addLayout(theme_row);

    accent_grid_ = new AccentColorGrid(card);
    const QString accent = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigAppearanceAccent),
                                                                  QString::fromLatin1(kConfigAppearanceAccentDefault));
    accent_grid_->SetCurrentHex(accent);
    if (accent_grid_->CurrentHex().isEmpty()) {
        accent_grid_->SetCurrentHex(QString::fromLatin1(kConfigAppearanceAccentDefault));
    }
    layout->addWidget(accent_grid_);

    auto* material_row = new QHBoxLayout();
    material_row->addWidget(MakeRowLabel(QStringLiteral("窗口材质"), card));
    material_row->addStretch(1);
    auto* material =
        new SegmentedSwitch(QStringList{QStringLiteral("关闭"), QStringLiteral("云母"), QStringLiteral("亚克力")},
                            QStringList{QStringLiteral(":/icons/window-material-off.svg"),
                                        QStringLiteral(":/icons/window-material-mica.svg"),
                                        QStringLiteral(":/icons/window-material-acrylic.svg")},
                            card);
    material->setObjectName(QStringLiteral("settings-window-material"));
    material->setToolTip(
        QStringLiteral("云母（Mica）取桌面壁纸色调，亚克力（Acrylic）更通透；Win10 或不支持时回退到模糊背景"));
    material->setAccessibleName(QStringLiteral("窗口材质"));
    const QString material_value = ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigWindowMaterial), QString::fromLatin1(kConfigWindowMaterialDefault));
    material->SetCurrentIndex(MaterialIndexFromSetting(material_value), false);
    material_row->addWidget(material);
    layout->addLayout(material_row);

    auto* font_row = new QHBoxLayout();
    font_row->addWidget(MakeRowLabel(QStringLiteral("界面字体"), card));
    font_row->addStretch(1);
    auto* font_combo = new NoShadowQComboBox(card);
    font_combo->setObjectName(QStringLiteral("settings-ui-font"));
    font_combo->setToolTip(QStringLiteral("只列随程序分发的字体；选系统默认时不加载随包字体，回退系统字体"));
    font_combo->addItem(QStringLiteral("系统默认"), QString::fromLatin1(kUiFontDefault));
    font_combo->addItem(QStringLiteral("MiSans"), QString::fromLatin1(kUiFontMiSans));
    font_combo->addItem(QStringLiteral("Inter + 思源黑体"), QString::fromLatin1(kUiFontInterSourceHan));
    QString font_value = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigUiFont),
                                                                QString::fromLatin1(kConfigUiFontDefault));
    // 旧配置里的单独 Inter / 思源黑体并入组合字体
    if (font_value == QLatin1String("inter") || font_value == QLatin1String("source-han-sans")) {
        font_value = QString::fromLatin1(kUiFontInterSourceHan);
    }
    font_combo->setCurrentIndex(qMax(0, font_combo->findData(font_value)));
    font_row->addWidget(font_combo);
    layout->addLayout(font_row);
    UpdateThemeControls();

    // 界面缩放：QT_SCALE_FACTOR 在 QApplication 之前注入，只能重启生效
    auto* scale_row = new QHBoxLayout();
    scale_row->addWidget(MakeRowLabel(QStringLiteral("界面缩放"), card));
    scale_row->addWidget(MakeRestartBadge(card));
    scale_row->addStretch(1);
    auto* scale_combo = new NoShadowQComboBox(card);
    scale_combo->setObjectName(QStringLiteral("settings-ui-scale"));
    const QStringList scale_texts = {QStringLiteral("跟随系统"), QStringLiteral("125%"), QStringLiteral("150%"),
                                     QStringLiteral("175%"), QStringLiteral("200%")};
    for (int i = 0; i < scale_texts.size(); ++i) {
        scale_combo->addItem(scale_texts.at(i), i);
    }
    const int scale_index =
        ConfigManager::instance().get<int>(QString::fromLatin1(kConfigUiScaleIndex), kConfigUiScaleIndexDefault);
    scale_combo->setCurrentIndex(qBound(0, scale_index, kConfigUiScaleIndexMax));
    scale_row->addWidget(scale_combo);
    layout->addLayout(scale_row);

    auto* position_row = new QHBoxLayout();
    position_row->addWidget(MakeRowLabel(QStringLiteral("标签位置"), card));
    position_row->addStretch(1);
    auto* position_switch = new SegmentedSwitch(
        QStringList{QStringLiteral("顶部"), QStringLiteral("左侧"), QStringLiteral("右侧")},
        QStringList{QStringLiteral(":/icons/layout-top.svg"), QStringLiteral(":/icons/layout-left.svg"),
                    QStringLiteral(":/icons/layout-right.svg")},
        card);
    position_switch->setObjectName(QStringLiteral("settings-tab-position"));
    position_switch->setToolTip(QStringLiteral("顶部横向 / 左侧竖排 / 右侧竖排"));
    position_switch->setAccessibleName(QStringLiteral("标签位置"));
    const QString position = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigTabPosition),
                                                                    QString::fromLatin1(kConfigTabPositionDefault));
    position_switch->SetCurrentIndex(TabPositionIndexFromSetting(position), false);
    position_switch_ = position_switch;
    position_row->addWidget(position_switch);
    layout->addLayout(position_row);

    auto* appearance_picker = new TabAppearancePicker(card);
    const QString tab_appearance = ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigTabAppearance), QString::fromLatin1(kConfigTabAppearanceDefault));
    appearance_picker->SetCurrentIndex(qMax(0, appearance_picker->IndexOfSetting(tab_appearance)));
    layout->addWidget(appearance_picker);

    auto* ripple_row = new QHBoxLayout();
    ripple_row->addWidget(MakeRowLabel(QStringLiteral("标签点击涟漪"), card));
    ripple_row->addStretch(1);
    auto* ripple = new QuickSwitch(card);
    ripple->setObjectName(QStringLiteral("settings-tab-ripple"));
    ripple->setToolTip(QStringLiteral("点击标签时从落点扩散一圈主题色波纹"));
    ripple->setChecked(
        ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigTabRipple), kConfigTabRippleDefault));
    ripple_row->addWidget(ripple);
    layout->addLayout(ripple_row);

    auto* banner_anchor_row = new QHBoxLayout();
    banner_anchor_row->addWidget(MakeRowLabel(QStringLiteral("横幅位置"), card));
    banner_anchor_row->addStretch(1);
    auto* banner_anchor = new SegmentedSwitch(
        QStringList{QStringLiteral("顶部"), QStringLiteral("底部")},
        QStringList{QStringLiteral(":/icons/banner-top.svg"), QStringLiteral(":/icons/banner-bottom.svg")}, card);
    banner_anchor->setObjectName(QStringLiteral("settings-banner-anchor"));
    banner_anchor->setAccessibleName(QStringLiteral("横幅位置"));
    const QString banner_anchor_value = ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigBannerAnchor), QString::fromLatin1(kConfigBannerAnchorDefault));
    banner_anchor->SetCurrentIndex(BannerAnchorIndexFromSetting(banner_anchor_value), false);
    banner_anchor_row->addWidget(banner_anchor);
    layout->addLayout(banner_anchor_row);

    auto* banner_growth_row = new QHBoxLayout();
    banner_growth_row->addWidget(MakeRowLabel(QStringLiteral("横幅增长"), card));
    banner_growth_row->addStretch(1);
    auto* banner_growth = new SegmentedSwitch(
        QStringList{QStringLiteral("向下"), QStringLiteral("向上")},
        QStringList{QStringLiteral(":/icons/banner-grow-down.svg"), QStringLiteral(":/icons/banner-grow-up.svg")},
        card);
    banner_growth->setObjectName(QStringLiteral("settings-banner-growth"));
    banner_growth->setAccessibleName(QStringLiteral("横幅增长"));
    const QString banner_growth_value = ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigBannerGrowth), QString::fromLatin1(kConfigBannerGrowthDefault));
    banner_growth->SetCurrentIndex(BannerGrowthIndexFromSetting(banner_growth_value), false);
    banner_growth_row->addWidget(banner_growth);
    layout->addLayout(banner_growth_row);

    auto* tooltip_row = new QHBoxLayout();
    tooltip_row->addWidget(MakeRowLabel(QStringLiteral("自绘提示气泡"), card));
    tooltip_row->addStretch(1);
    auto* tooltip = new QuickSwitch(card);
    tooltip->setObjectName(QStringLiteral("settings-custom-tooltip"));
    tooltip->setToolTip(QStringLiteral("关掉之后回退到系统默认的提示样式"));
    tooltip->setChecked(
        ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigCustomTooltip), kConfigCustomTooltipDefault));
    tooltip_row->addWidget(tooltip);
    layout->addLayout(tooltip_row);

    // 自定义光标：开关与位图尺寸都即时生效（CursorThemeManager 监听配置变更），不需要重启
    auto* cursor_row = new QHBoxLayout();
    cursor_row->addWidget(MakeRowLabel(QStringLiteral("自定义鼠标指针"), card));
    cursor_row->addStretch(1);
    auto* cursor = new QuickSwitch(card);
    cursor->setObjectName(QStringLiteral("settings-cursor-enabled"));
    cursor->setToolTip(QStringLiteral("启用 Naiwa 点阵指针；关闭后恢复系统指针"));
    cursor->setChecked(
        ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigCursorEnabled), kConfigCursorDefaultEnabled));
    cursor_row->addWidget(cursor);
    layout->addLayout(cursor_row);

    auto* cursor_size_row = new QHBoxLayout();
    cursor_size_row->addWidget(MakeRowLabel(QStringLiteral("指针大小"), card));
    cursor_size_row->addStretch(1);
    auto* cursor_size = new QSpinBox(card);
    cursor_size->setObjectName(QStringLiteral("settings-cursor-size"));
    cursor_size->setToolTip(QStringLiteral("位图像素边长，启用后立即生效"));
    cursor_size->setRange(kConfigCursorMinSize, kConfigCursorMaxSize);
    cursor_size->setSingleStep(8);
    cursor_size->setSuffix(QStringLiteral(" px"));
    cursor_size->setValue(
        ConfigManager::instance().get<int>(QString::fromLatin1(kConfigCursorSize), kConfigCursorDefaultSize));
    // 关着自定义指针时尺寸无意义，置灰避免"改了却没生效"的错觉
    cursor_size->setEnabled(cursor->isChecked());
    cursor_size_row->addWidget(cursor_size);
    layout->addLayout(cursor_size_row);

    // 窗口大小：把常见分辨率当作窗口宽高，选完立即调整并写配置。
    // 第 0 项是「自定义」，只在窗口尺寸不等于任何预设时显示具体数值
    auto* size_row = new QHBoxLayout();
    size_row->addWidget(MakeRowLabel(QStringLiteral("窗口大小"), card));
    size_row->addStretch(1);
    window_size_combo_ = new NoShadowQComboBox(card);
    window_size_combo_->setObjectName(QStringLiteral("settings-window-size"));
    window_size_combo_->setToolTip(QStringLiteral("以常见分辨率作为窗口宽高（最大 1920x1080），选择后立即生效"));
    window_size_combo_->addItem(QStringLiteral("自定义"));
    for (const QSize& preset : CommonWindowSizes()) {
        window_size_combo_->addItem(WindowSizeText(preset));
    }
    size_row->addWidget(window_size_combo_);
    layout->addLayout(size_row);

    return card;
}

QWidget* SettingsPage::BuildDebugCard() {
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("settings-card"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 14, 18, 14);
    layout->setSpacing(10);

    layout->addWidget(MakeCardTitle(QStringLiteral("调试服务"), card));

    auto* enable_row = new QHBoxLayout();
    auto* enable = new QuickSwitch(card);
    enable->setObjectName(QStringLiteral("settings-funq-enabled"));

    // 环境变量 QSDK_FUNQ 的优先级高于配置，而且会被"重启"原样继承。
    // 这时开关必须显示真实状态并置灰，否则会出现"关着却还开着服务端"的错觉
    const QString funq_env = FunqEnableEnvValue();
    const bool funq_from_env = !funq_env.isEmpty();
    if (funq_from_env) {
        enable->setChecked(funq_env == QLatin1String("1"));
        enable->setEnabled(false);
        enable->setToolTip(QStringLiteral("当前由环境变量 QSDK_FUNQ 决定，改配置不会生效"));
    } else {
        enable->setChecked(
            ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigFunqEnabled), kConfigFunqDefaultEnabled));
    }
    enable_row->addWidget(MakeRowLabel(QStringLiteral("启用内嵌 funq 测试服务端"), card));
    enable_row->addWidget(MakeRestartBadge(card));
    enable_row->addStretch(1);
    enable_row->addWidget(enable);
    layout->addLayout(enable_row);

    auto* port_row = new QHBoxLayout();
    port_row->addWidget(MakeRowLabel(QStringLiteral("端口"), card));
    port_row->addWidget(MakeRestartBadge(card));
    port_row->addStretch(1);
    funq_port_ = new QSpinBox(card);
    funq_port_->setObjectName(QStringLiteral("settings-funq-port"));
    funq_port_->setRange(1024, 65535);

    // 端口同理：QSDK_FUNQ_PORT 优先于配置，设了就以它为准并锁住输入框。
    // 只设了 QSDK_FUNQ 时端口仍读配置，这里保持可编辑
    const int funq_env_port = FunqPortEnvValue();
    const bool port_from_env = funq_env_port > 0;
    if (port_from_env) {
        funq_port_->setValue(funq_env_port);
        funq_port_->setToolTip(QStringLiteral("当前由环境变量 QSDK_FUNQ_PORT 决定，改配置不会生效"));
    } else {
        funq_port_->setValue(
            ConfigManager::instance().get<int>(QString::fromLatin1(kConfigFunqPort), kConfigFunqDefaultPort));
    }
    funq_port_->setEnabled(enable->isChecked() && !port_from_env);
    port_row->addWidget(funq_port_);
    layout->addLayout(port_row);

    QString note;
    if (funq_from_env || port_from_env) {
        note = QStringLiteral("当前由环境变量接管：");
        if (funq_from_env) {
            note += QStringLiteral("QSDK_FUNQ 决定开关");
        }
        if (funq_from_env && port_from_env) {
            note += QStringLiteral("、");
        }
        if (port_from_env) {
            note += QStringLiteral("QSDK_FUNQ_PORT 决定端口");
        }
        note += QStringLiteral("，去掉对应变量后重启才会按配置走。");
    } else {
        note = QStringLiteral("只监听 127.0.0.1；开关与端口重启后生效。");
    }
    layout->addWidget(MakeNote(note, card));

    auto* feedback_row = new QHBoxLayout();
    feedback_row->addWidget(MakeRowLabel(QStringLiteral("外部点击反馈"), card));
    feedback_row->addStretch(1);
    auto* feedback = new QuickSwitch(card);
    feedback->setObjectName(QStringLiteral("settings-click-feedback"));
    feedback->setChecked(
        ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigClickFeedback), kConfigClickFeedbackDefault));
    feedback_row->addWidget(feedback);
    layout->addLayout(feedback_row);

    auto* pick_row = new QHBoxLayout();
    pick_row->addWidget(MakeRowLabel(QStringLiteral("控件拾取模式（PICK）"), card));
    pick_row->addStretch(1);
    auto* pick = new QuickSwitch(card);
    pick->setObjectName(QStringLiteral("settings-pick-enabled"));
    pick->setToolTip(QStringLiteral("开启后按住 Ctrl+Shift 并左键点击控件，控件路径与属性会打印到控制台"));
    pick->setChecked(
        ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigPickEnabled), kConfigPickDefaultEnabled));
    pick_row->addWidget(pick);
    layout->addLayout(pick_row);
    layout->addWidget(MakeNote(QStringLiteral("PICK 模式：按住 Ctrl+Shift 左键点击界面控件，"
                                              "在控制台/日志打印控件路径与属性，可随时开关；与服务端互不干扰。"),
                               card));

    // 一键演示：不用改上面的开关，点了会就地开服务端
    layout->addWidget(new FunqDemoPanel(card));

    return card;
}

QWidget* SettingsPage::BuildLogCard() {
    auto* container = new QWidget(this);
    container->setObjectName(QStringLiteral("settings-log-content"));
    auto* root_layout = new QVBoxLayout(container);
    root_layout->setContentsMargins(0, 0, 0, 0);
    root_layout->setSpacing(16);

    auto make_card = [this](const QString& title, QVBoxLayout** out_layout) -> QFrame* {
        auto* frame = new QFrame(this);
        frame->setObjectName(QStringLiteral("settings-card"));
        auto* layout = new QVBoxLayout(frame);
        layout->setContentsMargins(18, 14, 18, 14);
        layout->setSpacing(10);
        layout->addWidget(MakeCardTitle(title, frame));
        *out_layout = layout;
        return frame;
    };

    // ---------- 基本 ----------
    QVBoxLayout* basic_layout = nullptr;
    QFrame* basic_card = make_card(QStringLiteral("日志"), &basic_layout);
    basic_layout->addWidget(MakeNote(QStringLiteral("级别与格式即时生效，文件策略重启后生效。"), basic_card));

    auto* level_row = new QHBoxLayout();
    level_row->addWidget(MakeRowLabel(QStringLiteral("日志级别"), basic_card));
    level_row->addStretch(1);
    auto* level = new NoShadowQComboBox(basic_card);
    level->setObjectName(QStringLiteral("settings-log-level"));
    level->addItem(QStringLiteral("Debug"), QString::fromLatin1(kConfigLogLevelDebug));
    level->addItem(QStringLiteral("Info"), QString::fromLatin1(kConfigLogLevelInfo));
    level->addItem(QStringLiteral("Warn"), QString::fromLatin1(kConfigLogLevelWarn));
    level->addItem(QStringLiteral("Error"), QString::fromLatin1(kConfigLogLevelError));
    level->addItem(QStringLiteral("Fatal"), QString::fromLatin1(kConfigLogLevelFatal));
    const QString level_value = ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigLogLevel), QString::fromLatin1(kConfigLogLevelDefault));
    level->setCurrentIndex(qMax(0, level->findData(level_value)));
    level_row->addWidget(level);
    basic_layout->addLayout(level_row);

    auto* dir_row = new QHBoxLayout();
    dir_row->addWidget(MakeRowLabel(QStringLiteral("日志目录"), basic_card));
    dir_row->addStretch(1);
    auto* dir_label = new QLabel(Logger::LogDirectory(), basic_card);
    dir_label->setObjectName(QStringLiteral("settings-log-dir"));
    dir_label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    dir_row->addWidget(dir_label);
    auto* open_dir = new QToolButton(basic_card);
    open_dir->setObjectName(QStringLiteral("settings-log-open-dir"));
    open_dir->setText(QStringLiteral("打开日志目录"));
    open_dir->setCursor(Qt::PointingHandCursor);
    dir_row->addWidget(open_dir);
    basic_layout->addLayout(dir_row);
    basic_layout->addWidget(MakeNote(QStringLiteral("目录可通过配置项 log/dir 或 --set log/dir=... 修改，重启生效。"), basic_card));

    auto* panel_row = new QHBoxLayout();
    panel_row->addWidget(MakeRowLabel(QStringLiteral("界面日志面板"), basic_card));
    panel_row->addStretch(1);
    auto* open_panel = new QToolButton(basic_card);
    open_panel->setObjectName(QStringLiteral("settings-log-open-panel"));
    open_panel->setText(QStringLiteral("打开日志面板"));
    open_panel->setCursor(Qt::PointingHandCursor);
    panel_row->addWidget(open_panel);
    basic_layout->addLayout(panel_row);

    const bool redact_enabled = ConfigManager::instance().get<bool>(
        QString::fromLatin1(kConfigLogRedact), kConfigLogRedactDefault);
    auto* redact_note = MakeNote(redact_enabled
                                     ? QStringLiteral("敏感信息脱敏：已开启（默认强制开启，仅配置文件/--set 可临时关闭）")
                                     : QStringLiteral("敏感信息脱敏：已关闭（仅限排障，建议尽快恢复）"),
                                 basic_card);
    redact_note->setObjectName(QStringLiteral("settings-log-redact-status"));
    basic_layout->addWidget(redact_note);

    auto* sample_row = new QHBoxLayout();
    sample_row->addWidget(MakeRowLabel(QStringLiteral("等级示例日志"), basic_card));
    sample_row->addStretch(1);
    for (const LogSampleDef& def : kLogSampleDefs) {
        auto* button = new QToolButton(basic_card);
        button->setObjectName(QString::fromLatin1(def.object_name));
        button->setText(QString::fromLatin1(def.label));
        button->setToolTip(QStringLiteral("输出一条 %1 级别示例日志到日志面板；受当前日志级别过滤")
                               .arg(QString::fromLatin1(def.label)));
        button->setCursor(Qt::PointingHandCursor);
        sample_row->addWidget(button);
    }
    basic_layout->addLayout(sample_row);
    basic_layout->addWidget(MakeNote(QStringLiteral("示例日志用于观察日志面板的等级配色；Debug 需先将日志级别切到 Debug。"), basic_card));

    root_layout->addWidget(basic_card);

    // ---------- 日志格式 ----------
    QVBoxLayout* format_layout = nullptr;
    QFrame* format_card = make_card(QStringLiteral("日志格式"), &format_layout);
    format_layout->addWidget(MakeNote(QStringLiteral("每一项独立控制日志 pattern 中的一段，修改后立即生效。"), format_card));

    struct FormatRow {
        const char* text;
        const char* hint;
        const char* object_name;
    };
    const FormatRow rows[] = {
        {"时间", "[%Y-%m-%d %H:%M:%S.%e]", "settingsLogFmtTime"},
        {"级别", "[%l]", "settingsLogFmtLevel"},
        {"线程", "[%t]", "settingsLogFmtThread"},
        {"模块", "[%n]", "settingsLogFmtModule"},
        {"源文件", "[%s:%#]", "settingsLogFmtSource"},
        {"函数名", "[%!]", "settingsLogFmtFunc"},
        {"消息", "%v", "settingsLogFmtMessage"},
    };
    for (int i = 0; i < 7; ++i) {
        auto* row = new QHBoxLayout();
        auto* check = new QCheckBox(QString::fromUtf8(rows[i].text), format_card);
        check->setObjectName(QString::fromLatin1(kLogFormatDefs[i].object_name));
        check->setChecked(ConfigManager::instance().get<bool>(
            QString::fromLatin1(kLogFormatDefs[i].key), kLogFormatDefs[i].default_value));
        row->addWidget(check);
        auto* hint = new QLabel(QString::fromLatin1(rows[i].hint), format_card);
        hint->setObjectName(QStringLiteral("settings-log-format-hint"));
        row->addWidget(hint);
        row->addStretch(1);
        format_layout->addLayout(row);
    }
    auto* reset_row = new QHBoxLayout();
    reset_row->addStretch(1);
    auto* reset = new QToolButton(format_card);
    reset->setObjectName(QStringLiteral("settings-log-format-reset"));
    reset->setText(QStringLiteral("恢复默认"));
    reset->setCursor(Qt::PointingHandCursor);
    reset_row->addWidget(reset);
    format_layout->addLayout(reset_row);
    root_layout->addWidget(format_card);

    // ---------- 文件策略 ----------
    QVBoxLayout* file_layout = nullptr;
    QFrame* file_card = make_card(QStringLiteral("文件策略"), &file_layout);

    auto* keep_days_row = new QHBoxLayout();
    keep_days_row->addWidget(MakeRowLabel(QStringLiteral("保留天数"), file_card));
    keep_days_row->addWidget(MakeRestartBadge(file_card));
    keep_days_row->addStretch(1);
    auto* keep_days = new QSpinBox(file_card);
    keep_days->setObjectName(QStringLiteral("settingsLogKeepDays"));
    keep_days->setRange(1, 365);
    keep_days->setSuffix(QStringLiteral(" 天"));
    keep_days->setValue(ConfigManager::instance().get<int>(
        QString::fromLatin1(kConfigLogKeepDays), kConfigLogDefaultKeepDays));
    keep_days_row->addWidget(keep_days);
    file_layout->addLayout(keep_days_row);

    auto* max_size_row = new QHBoxLayout();
    max_size_row->addWidget(MakeRowLabel(QStringLiteral("单文件大小上限"), file_card));
    max_size_row->addWidget(MakeRestartBadge(file_card));
    max_size_row->addStretch(1);
    auto* max_size = new QSpinBox(file_card);
    max_size->setObjectName(QStringLiteral("settingsLogMaxSize"));
    max_size->setRange(1, 1024);
    max_size->setSuffix(QStringLiteral(" MB"));
    const int configured_bytes = ConfigManager::instance().get<int>(
        QString::fromLatin1(kConfigLogMaxFileSize), kConfigLogDefaultMaxFileSize);
    max_size->setValue(qMax(1, configured_bytes / (1024 * 1024)));
    max_size_row->addWidget(max_size);
    file_layout->addLayout(max_size_row);

    auto* max_count_row = new QHBoxLayout();
    max_count_row->addWidget(MakeRowLabel(QStringLiteral("日志文件数量上限"), file_card));
    max_count_row->addWidget(MakeRestartBadge(file_card));
    max_count_row->addStretch(1);
    auto* max_count = new QSpinBox(file_card);
    max_count->setObjectName(QStringLiteral("settingsLogMaxCount"));
    max_count->setRange(1, 999);
    max_count->setSuffix(QStringLiteral(" 个"));
    max_count->setValue(ConfigManager::instance().get<int>(
        QString::fromLatin1(kConfigLogMaxFileCount), kConfigLogDefaultMaxFileCount));
    max_count_row->addWidget(max_count);
    file_layout->addLayout(max_count_row);
    root_layout->addWidget(file_card);

    return container;
}

QWidget* SettingsPage::BuildConfigCard() {
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("settings-card"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 14, 18, 14);
    layout->setSpacing(8);

    layout->addWidget(MakeCardTitle(QStringLiteral("配置来源"), card));

    auto* path = new QLabel(QStringLiteral("配置文件：%1").arg(ConfigManager::instance().filePath()), card);
    path->setObjectName(QStringLiteral("config-path-label"));
    path->setTextInteractionFlags(Qt::TextSelectableByMouse);
    path->setWordWrap(true);
    layout->addWidget(path);

    QStringList items;
    const QHash<QString, QVariant>& overrides = ConfigManager::instance().overrides();
    for (auto it = overrides.constBegin(); it != overrides.constEnd(); ++it) {
        items << QStringLiteral("%1 = %2").arg(it.key(), it.value().toString());
    }
    auto* override_label =
        new QLabel(QStringLiteral("命令行覆盖（--set）：%1")
                       .arg(items.isEmpty() ? QStringLiteral("无") : items.join(QStringLiteral("，"))),
                   card);
    override_label->setObjectName(QStringLiteral("override-label"));
    override_label->setWordWrap(true);
    layout->addWidget(override_label);

    layout->addWidget(
        MakeNote(QStringLiteral("运行时可用 --set key=value 或 --set=key=value 临时覆盖，不写入配置文件。"), card));
    return card;
}

void SettingsPage::InitSignals() {
    // 分类导航：点击只负责翻页，选中态由 autoExclusive 维护
    for (int i = 0; i < nav_buttons_.size(); ++i) {
        connect(nav_buttons_.at(i), &QToolButton::clicked, this, [this, i]() { page_stack_->setCurrentIndex(i); });
    }

    WireAppearanceCard();
    WireDebugCard();
    WireLogCard();

    // 标题栏图标改标签位置时设置页也要对齐（页面可能正开着）
    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        if (key == QLatin1String(kConfigTabPosition)) {
            SyncTabPositionControl();
        }
    });
    // 手动拖拽窗口时 MainWindow 发信号回来，下拉跟着同步
    if (auto* main_window = qobject_cast<MainWindow*>(window())) {
        connect(main_window, &MainWindow::WindowSizeChanged, this, &SettingsPage::SyncWindowSize);
    }
    SyncWindowSize(window() != nullptr ? window()->size() : QSize());
}

// 卡片里控件多，连接统一按 objectName 取回来：初始化只管搭界面，这里只管连信号。
// 名字与 tests/ui/funq_target.alias 里的一致，探针和 QSS 用的是同一套 id。
void SettingsPage::WireAppearanceCard() {
    auto* theme = findChild<SegmentedSwitch*>(QStringLiteral("settings-theme"));
    auto* accent = findChild<AccentColorGrid*>(QStringLiteral("settings-accent"));
    auto* ui_font = findChild<QComboBox*>(QStringLiteral("settings-ui-font"));
    auto* position = findChild<SegmentedSwitch*>(QStringLiteral("settings-tab-position"));
    auto* tooltip = findChild<QAbstractButton*>(QStringLiteral("settings-custom-tooltip"));
    auto* scale = findChild<QComboBox*>(QStringLiteral("settings-ui-scale"));
    auto* appearance = findChild<TabAppearancePicker*>(QStringLiteral("settings-tab-appearance"));
    auto* ripple = findChild<QAbstractButton*>(QStringLiteral("settings-tab-ripple"));
    auto* material = findChild<SegmentedSwitch*>(QStringLiteral("settings-window-material"));
    auto* banner_anchor = findChild<SegmentedSwitch*>(QStringLiteral("settings-banner-anchor"));
    auto* banner_growth = findChild<SegmentedSwitch*>(QStringLiteral("settings-banner-growth"));
    auto* cursor = findChild<QAbstractButton*>(QStringLiteral("settings-cursor-enabled"));
    auto* cursor_size = findChild<QSpinBox*>(QStringLiteral("settings-cursor-size"));

    connect(theme, &SegmentedSwitch::CurrentIndexChanged, this, [this](int index) {
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceTheme),
                                               ThemeSettingFromIndex(index));
        ConfigManager::instance().sync();
        UpdateThemeControls();
    });
    connect(accent, &AccentColorGrid::CurrentHexChanged, this, [](const QString& hex) {
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceAccent), hex);
        ConfigManager::instance().sync();
    });
    connect(accent, &AccentColorGrid::CustomColorRequested, this, [this, accent]() {
        QColor initial(accent->CurrentHex());
        if (!initial.isValid()) {
            initial = QColor(QString::fromLatin1(kConfigAppearanceAccentDefault));
        }
        QColor selected;
        if (!Md3ColorDialog::PickColor(initial, &selected, window())) {
            return;
        }
        accent->SetCurrentHex(selected.name());
    });
    connect(ui_font, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [ui_font](int index) {
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigUiFont), ui_font->itemData(index).toString());
        ConfigManager::instance().sync();
    });
    connect(position, &SegmentedSwitch::CurrentIndexChanged, this, [](int index) {
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigTabPosition),
                                               TabPositionSettingFromIndex(index));
        ConfigManager::instance().sync();
    });
    connect(tooltip, &QAbstractButton::toggled, this, [](bool checked) {
        ConfigManager::instance().set<bool>(QString::fromLatin1(kConfigCustomTooltip), checked);
        ConfigManager::instance().sync();
    });
    connect(scale, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [scale](int index) {
        ConfigManager::instance().set<int>(QString::fromLatin1(kConfigUiScaleIndex), scale->itemData(index).toInt());
        ConfigManager::instance().sync();
    });
    connect(appearance, &TabAppearancePicker::CurrentIndexChanged, this, [appearance](int index) {
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigTabAppearance), appearance->SettingAt(index));
        ConfigManager::instance().sync();
    });
    connect(ripple, &QAbstractButton::toggled, this, [](bool checked) {
        ConfigManager::instance().set<bool>(QString::fromLatin1(kConfigTabRipple), checked);
        ConfigManager::instance().sync();
    });
    connect(material, &SegmentedSwitch::CurrentIndexChanged, this, [](int index) {
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigWindowMaterial),
                                               MaterialSettingFromIndex(index));
        ConfigManager::instance().sync();
    });
    connect(banner_anchor, &SegmentedSwitch::CurrentIndexChanged, this, [](int index) {
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigBannerAnchor),
                                               BannerAnchorSettingFromIndex(index));
        ConfigManager::instance().sync();
    });
    connect(banner_growth, &SegmentedSwitch::CurrentIndexChanged, this, [](int index) {
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigBannerGrowth),
                                               BannerGrowthSettingFromIndex(index));
        ConfigManager::instance().sync();
    });
    connect(cursor, &QAbstractButton::toggled, this, [](bool checked) {
        ConfigManager::instance().set<bool>(QString::fromLatin1(kConfigCursorEnabled), checked);
        ConfigManager::instance().sync();
    });
    connect(cursor, &QAbstractButton::toggled, cursor_size, &QWidget::setEnabled);
    connect(cursor_size, QOverload<int>::of(&QSpinBox::valueChanged), this, [cursor_size](int value) {
        ConfigManager::instance().set<int>(QString::fromLatin1(kConfigCursorSize), value);
        ConfigManager::instance().sync();
    });
    connect(window_size_combo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
        if (index <= 0) {
            return;  // 「自定义」只是当前尺寸的展示，不改窗口
        }
        const QStringList parts = window_size_combo_->itemText(index).split(QLatin1Char('x'));
        if (parts.size() != 2) {
            return;
        }
        if (auto* main_window = qobject_cast<MainWindow*>(window())) {
            main_window->SetWindowSize(QSize(parts.at(0).toInt(), parts.at(1).toInt()));
        }
    });
}

void SettingsPage::WireLogCard() {
    auto* level = findChild<QComboBox*>(QStringLiteral("settings-log-level"));
    if (level != nullptr) {
        connect(level, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [level](int index) {
            ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigLogLevel),
                                                   level->itemData(index).toString());
            ConfigManager::instance().sync();
        });
    }

    auto* open_dir = findChild<QAbstractButton*>(QStringLiteral("settings-log-open-dir"));
    if (open_dir != nullptr) {
        connect(open_dir, &QAbstractButton::clicked, this, []() {
            const QString dir = Logger::LogDirectory();
            if (!dir.isEmpty()) {
                QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
            }
        });
    }

    auto* open_panel = findChild<QAbstractButton*>(QStringLiteral("settings-log-open-panel"));
    if (open_panel != nullptr) {
        connect(open_panel, &QAbstractButton::clicked, this, [this]() {
            if (auto* main_window = qobject_cast<MainWindow*>(window())) {
                main_window->ShowLogsPage();
            }
        });
    }

    for (const LogSampleDef& def : kLogSampleDefs) {
        auto* button = findChild<QAbstractButton*>(QString::fromLatin1(def.object_name));
        if (button != nullptr) {
            const LogLevel level = def.level;
            const char* message = def.message;
            connect(button, &QAbstractButton::clicked, this, [level, message]() {
                Logger::Log(level, "DEMO", QString::fromUtf8(message));
            });
        }
    }

    for (const LogFormatDef& def : kLogFormatDefs) {
        auto* check = findChild<QAbstractButton*>(QString::fromLatin1(def.object_name));
        if (check != nullptr) {
            const char* key = def.key;
            connect(check, &QAbstractButton::toggled, this, [key](bool checked) {
                ConfigManager::instance().set<bool>(QString::fromLatin1(key), checked);
                ConfigManager::instance().sync();
            });
        }
    }

    auto* reset = findChild<QAbstractButton*>(QStringLiteral("settings-log-format-reset"));
    if (reset != nullptr) {
        connect(reset, &QAbstractButton::clicked, this, [this]() {
            for (const LogFormatDef& def : kLogFormatDefs) {
                auto* check = findChild<QAbstractButton*>(QString::fromLatin1(def.object_name));
                if (check != nullptr) {
                    const QSignalBlocker blocker(check);
                    check->setChecked(def.default_value);
                }
                ConfigManager::instance().set<bool>(QString::fromLatin1(def.key), def.default_value);
            }
            ConfigManager::instance().sync();
        });
    }

    auto* keep_days = findChild<QSpinBox*>(QStringLiteral("settingsLogKeepDays"));
    if (keep_days != nullptr) {
        connect(keep_days, QOverload<int>::of(&QSpinBox::valueChanged), this, [](int value) {
            ConfigManager::instance().set<int>(QString::fromLatin1(kConfigLogKeepDays), value);
            ConfigManager::instance().sync();
        });
    }
    auto* max_size = findChild<QSpinBox*>(QStringLiteral("settingsLogMaxSize"));
    if (max_size != nullptr) {
        connect(max_size, QOverload<int>::of(&QSpinBox::valueChanged), this, [](int value) {
            ConfigManager::instance().set<int>(QString::fromLatin1(kConfigLogMaxFileSize), value * 1024 * 1024);
            ConfigManager::instance().sync();
        });
    }
    auto* max_count = findChild<QSpinBox*>(QStringLiteral("settingsLogMaxCount"));
    if (max_count != nullptr) {
        connect(max_count, QOverload<int>::of(&QSpinBox::valueChanged), this, [](int value) {
            ConfigManager::instance().set<int>(QString::fromLatin1(kConfigLogMaxFileCount), value);
            ConfigManager::instance().sync();
        });
    }
}

void SettingsPage::WireDebugCard() {
    auto* feedback = findChild<QAbstractButton*>(QStringLiteral("settings-click-feedback"));
    auto* pick = findChild<QAbstractButton*>(QStringLiteral("settings-pick-enabled"));
    auto* enable = findChild<QAbstractButton*>(QStringLiteral("settings-funq-enabled"));
    // 环境变量优先：端口在环境变量决定开关时不能改
    const bool port_from_env = !FunqEnableEnvValue().isEmpty();

    connect(feedback, &QAbstractButton::toggled, this, [](bool checked) {
        ConfigManager::instance().set<bool>(QString::fromLatin1(kConfigClickFeedback), checked);
        ConfigManager::instance().sync();
    });
    connect(pick, &QAbstractButton::toggled, this, [](bool checked) {
        ConfigManager::instance().set<bool>(QString::fromLatin1(kConfigPickEnabled), checked);
        ConfigManager::instance().sync();
        if (checked) {
            funq_embed::PickMode::Instance().Start();
        } else {
            funq_embed::PickMode::Instance().Stop();
        }
    });
    connect(enable, &QAbstractButton::toggled, this, [this, port_from_env](bool checked) {
        ConfigManager::instance().set<bool>(QString::fromLatin1(kConfigFunqEnabled), checked);
        ConfigManager::instance().sync();
        funq_port_->setEnabled(checked && !port_from_env);
    });
    connect(funq_port_, QOverload<int>::of(&QSpinBox::valueChanged), this, [](int value) {
        ConfigManager::instance().set<int>(QString::fromLatin1(kConfigFunqPort), value);
        ConfigManager::instance().sync();
    });
}

void SettingsPage::SyncThemeControls() {
    if (theme_button_ == nullptr) {
        return;
    }
    const QString setting = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigAppearanceTheme),
                                                                   QString::fromLatin1(kConfigAppearanceThemeDefault));
    // 配置可能被外部改动（如命令行覆盖）：页面重新可见时对齐，屏蔽信号避免回写
    const QSignalBlocker blocker(theme_button_);
    theme_button_->SetCurrentIndex(ThemeIndexFromSetting(setting), false);
    UpdateThemeControls();
}

void SettingsPage::SyncTabPositionControl() {
    if (position_switch_ == nullptr) {
        return;
    }
    const QString setting = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigTabPosition),
                                                                   QString::fromLatin1(kConfigTabPositionDefault));
    // 标题栏图标或外部配置改了标签位置：对齐设置页分段控件，屏蔽信号避免回写
    const QSignalBlocker blocker(position_switch_);
    position_switch_->SetCurrentIndex(TabPositionIndexFromSetting(setting), false);
}

void SettingsPage::UpdateThemeControls() {
    if (theme_button_ == nullptr || accent_grid_ == nullptr) {
        return;
    }
    const bool system_mode = theme_button_->CurrentIndex() == kThemeSystem;
    // 系统主题直接用系统配色，主题色置灰；手动亮/暗下可用
    accent_grid_->setEnabled(!system_mode);
}

void SettingsPage::SyncWindowSize(const QSize& size) {
    if (window_size_combo_ == nullptr || size.isEmpty()) {
        return;
    }
    const QString text = WindowSizeText(size);
    const int index = window_size_combo_->findText(text);
    // 屏蔽信号：同步是程序行为，不能绕回 SetWindowSize 再 resize 一次
    const QSignalBlocker blocker(window_size_combo_);
    if (index > 0) {
        window_size_combo_->setItemText(0, QStringLiteral("自定义"));
        window_size_combo_->setCurrentIndex(index);
    } else {
        window_size_combo_->setItemText(0, QStringLiteral("自定义 %1").arg(text));
        window_size_combo_->setCurrentIndex(0);
    }
}

void SettingsPage::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    SyncThemeControls();
    SyncTabPositionControl();
}
