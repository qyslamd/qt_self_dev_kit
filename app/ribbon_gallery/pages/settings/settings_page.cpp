#include "pages/settings/settings_page.h"

#include "config/config_defs.h"
#include "config/config_manager.h"
#include "mainwindow.h"
#include "pages/settings/accent_color_grid.h"
#include "theme/cursor_theme_defs.h"
#include "widgets/md3_color_dialog.h"
#include "widgets/md3_combobox.h"
#include "widgets/md3_switch.h"
#include "widgets/md3_segmented_button.h"

#include <QAbstractButton>
#include <QColor>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QSpinBox>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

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
    auto* nav_pane = new QFrame(this);
    nav_pane->setObjectName(QStringLiteral("settings-nav-pane"));
    nav_pane->setFixedWidth(220);
    auto* nav_layout = new QVBoxLayout(nav_pane);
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
    auto* theme_button = new Md3SegmentedButton(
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
    UpdateThemeControls();

    auto* material_row = new QHBoxLayout();
    material_row->addWidget(MakeRowLabel(QStringLiteral("窗口材质"), card));
    material_row->addStretch(1);
    auto* material =
        new Md3SegmentedButton(QStringList{QStringLiteral("关闭"), QStringLiteral("云母"), QStringLiteral("亚克力")},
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

    auto* banner_anchor_row = new QHBoxLayout();
    banner_anchor_row->addWidget(MakeRowLabel(QStringLiteral("横幅位置"), card));
    banner_anchor_row->addStretch(1);
    auto* banner_anchor = new Md3SegmentedButton(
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
    auto* banner_growth = new Md3SegmentedButton(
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
    auto* tooltip = new Md3Switch(card);
    tooltip->setObjectName(QStringLiteral("settings-custom-tooltip"));
    tooltip->setToolTip(QStringLiteral("关掉之后回退到系统默认的提示样式"));
    tooltip->setChecked(
        ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigCustomTooltip), kConfigCustomTooltipDefault));
    tooltip_row->addWidget(tooltip);
    layout->addLayout(tooltip_row);

    auto* cursor_row = new QHBoxLayout();
    cursor_row->addWidget(MakeRowLabel(QStringLiteral("自定义鼠标指针"), card));
    cursor_row->addStretch(1);
    auto* cursor = new Md3Switch(card);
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
    cursor_size->setEnabled(cursor->isChecked());
    cursor_size_row->addWidget(cursor_size);
    layout->addLayout(cursor_size_row);

    auto* size_row = new QHBoxLayout();
    size_row->addWidget(MakeRowLabel(QStringLiteral("窗口大小"), card));
    size_row->addStretch(1);
    window_size_combo_ = new Md3ComboBox(card);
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
    for (int i = 0; i < nav_buttons_.size(); ++i) {
        connect(nav_buttons_.at(i), &QToolButton::clicked, this, [this, i]() { page_stack_->setCurrentIndex(i); });
    }

    WireAppearanceCard();

    if (auto* main_window = qobject_cast<MainWindow*>(window())) {
        connect(main_window, &MainWindow::WindowSizeChanged, this, &SettingsPage::SyncWindowSize);
    }
    SyncWindowSize(window() != nullptr ? window()->size() : QSize());
}

void SettingsPage::WireAppearanceCard() {
    auto* theme = findChild<Md3SegmentedButton*>(QStringLiteral("settings-theme"));
    auto* accent = findChild<AccentColorGrid*>(QStringLiteral("settings-accent"));
    auto* material = findChild<Md3SegmentedButton*>(QStringLiteral("settings-window-material"));
    auto* banner_anchor = findChild<Md3SegmentedButton*>(QStringLiteral("settings-banner-anchor"));
    auto* banner_growth = findChild<Md3SegmentedButton*>(QStringLiteral("settings-banner-growth"));
    auto* tooltip = findChild<QAbstractButton*>(QStringLiteral("settings-custom-tooltip"));
    auto* cursor = findChild<QAbstractButton*>(QStringLiteral("settings-cursor-enabled"));
    auto* cursor_size = findChild<QSpinBox*>(QStringLiteral("settings-cursor-size"));

    connect(theme, &Md3SegmentedButton::CurrentIndexChanged, this, [this](int index) {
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
    connect(material, &Md3SegmentedButton::CurrentIndexChanged, this, [](int index) {
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigWindowMaterial),
                                               MaterialSettingFromIndex(index));
        ConfigManager::instance().sync();
    });
    connect(banner_anchor, &Md3SegmentedButton::CurrentIndexChanged, this, [](int index) {
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigBannerAnchor),
                                               BannerAnchorSettingFromIndex(index));
        ConfigManager::instance().sync();
    });
    connect(banner_growth, &Md3SegmentedButton::CurrentIndexChanged, this, [](int index) {
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigBannerGrowth),
                                               BannerGrowthSettingFromIndex(index));
        ConfigManager::instance().sync();
    });
    connect(tooltip, &QAbstractButton::toggled, this, [](bool checked) {
        ConfigManager::instance().set<bool>(QString::fromLatin1(kConfigCustomTooltip), checked);
        ConfigManager::instance().sync();
    });
    connect(cursor, &QAbstractButton::toggled, this, [](bool checked) {
        ConfigManager::instance().set<bool>(QString::fromLatin1(kConfigCursorEnabled), checked);
        ConfigManager::instance().sync();
    });
    connect(cursor, &QAbstractButton::toggled, cursor_size, &QWidget::setEnabled);
    connect(cursor_size, QOverload<int>::of(&QSpinBox::valueChanged), this, [](int value) {
        ConfigManager::instance().set<int>(QString::fromLatin1(kConfigCursorSize), value);
        ConfigManager::instance().sync();
    });
    connect(window_size_combo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
        if (index <= 0) {
            return;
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

void SettingsPage::SyncThemeControls() {
    if (theme_button_ == nullptr) {
        return;
    }
    const QString setting = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigAppearanceTheme),
                                                                   QString::fromLatin1(kConfigAppearanceThemeDefault));
    const QSignalBlocker blocker(theme_button_);
    theme_button_->SetCurrentIndex(ThemeIndexFromSetting(setting), false);
    UpdateThemeControls();
}

void SettingsPage::UpdateThemeControls() {
    if (theme_button_ == nullptr || accent_grid_ == nullptr) {
        return;
    }
    const bool system_mode = theme_button_->CurrentIndex() == kThemeSystem;
    accent_grid_->setEnabled(!system_mode);
}

void SettingsPage::SyncWindowSize(const QSize& size) {
    if (window_size_combo_ == nullptr || size.isEmpty()) {
        return;
    }
    const QString text = WindowSizeText(size);
    const int index = window_size_combo_->findText(text);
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
    if (window() != nullptr) {
        SyncWindowSize(window()->size());
    }
}
