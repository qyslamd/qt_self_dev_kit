#include "settings_page.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "pages/settings/funq_demo_panel.h"
#include "shared/no_shadow_combobox.h"
#include "shared/theme_style.h"
#include "shared/theme_switch_button.h"

#include <QCheckBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPixmap>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSpinBox>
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

// 与 eph205 同一套徽章：重启生效的项在标题旁挂橙色徽章
QLabel* MakeRestartBadge(QWidget* parent) {
    auto* badge = new QLabel(QStringLiteral("重启生效"), parent);
    badge->setObjectName(QStringLiteral("settingsRowBadge"));
    badge->setProperty("badgeKind", QStringLiteral("restart"));
    badge->setAlignment(Qt::AlignCenter);
    return badge;
}

}  // namespace

SettingsPage::SettingsPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("settings-page"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(16);

    root->addWidget(BuildAppearanceCard());
    root->addWidget(BuildDebugCard());
    root->addWidget(BuildConfigCard());
    root->addStretch(1);
}

QWidget* SettingsPage::BuildAppearanceCard() {
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("settings-card"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 14, 18, 14);
    layout->setSpacing(10);

    auto* title = MakeCardTitle(QStringLiteral("外观"), card);
    layout->addWidget(title);

    auto* scheme_row = new QHBoxLayout();
    scheme_row->addWidget(MakeRowLabel(QStringLiteral("配色方案"), card));
    scheme_row->addStretch(1);
    auto* scheme_combo = new NoShadowQComboBox(card);
    scheme_combo->setObjectName(QStringLiteral("settings-color-scheme"));
    scheme_combo->addItem(QStringLiteral("自动 · 跟随主题与强调色"), QString::fromLatin1(kConfigColorSchemeAuto));
    for (const theme_style::ColorScheme& scheme : theme_style::ColorSchemes()) {
        scheme_combo->addItem(scheme.name, scheme.id);
    }
    const QString scheme_value = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigColorScheme),
                                                                        QString::fromLatin1(kConfigColorSchemeDefault));
    scheme_combo->setCurrentIndex(qMax(0, scheme_combo->findData(scheme_value)));
    scheme_combo_ = scheme_combo;
    scheme_row->addWidget(scheme_combo);
    layout->addLayout(scheme_row);

    auto* theme_row = new QHBoxLayout();
    theme_row->addWidget(MakeRowLabel(QStringLiteral("主题"), card));
    theme_row->addStretch(1);
    // 跟随系统与手动深浅色互斥：勾上之后开关置灰，保持"此刻生效的是哪一个"可见
    auto* theme_follow = new QCheckBox(QStringLiteral("跟随系统"), card);
    theme_follow->setObjectName(QStringLiteral("settings-theme-follow"));
    theme_follow->setToolTip(QStringLiteral("勾选后由系统深浅色决定，深浅开关不可用"));
    auto* theme_button = new ThemeSwitchButton(card);
    theme_button->setObjectName(QStringLiteral("settings-theme"));
    theme_button->setToolTip(QStringLiteral("浅色 / 深色主题"));
    theme_button->setAccessibleName(QStringLiteral("深色主题"));
    const QString theme_setting = ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigAppearanceTheme), QString::fromLatin1(kConfigAppearanceThemeDefault));
    const bool follow_system = theme_setting.trimmed().toLower() == QLatin1String(kAppearanceThemeSystem);
    theme_follow->setChecked(follow_system);
    theme_button->SetCheckedWithoutAnimation(theme_style::ResolveThemeId() == QLatin1String(kAppearanceThemeDark));
    theme_follow_ = theme_follow;
    theme_button_ = theme_button;
    theme_row->addWidget(theme_follow);
    theme_row->addWidget(theme_button);
    layout->addLayout(theme_row);

    auto* accent_row = new QHBoxLayout();
    accent_row->addWidget(MakeRowLabel(QStringLiteral("强调色"), card));
    accent_row->addStretch(1);
    auto* accent_combo = new NoShadowQComboBox(card);
    accent_combo->setObjectName(QStringLiteral("settings-accent"));
    for (const theme_style::AccentPreset& preset : theme_style::AccentPresets()) {
        QPixmap swatch(14, 14);
        swatch.fill(QColor(preset.hex));
        accent_combo->addItem(QIcon(swatch), preset.name, preset.hex);
    }
    const QString accent = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigAppearanceAccent),
                                                                  QString::fromLatin1(kConfigAppearanceAccentDefault));
    accent_combo->setCurrentIndex(qMax(0, accent_combo->findData(accent)));
    accent_row->addWidget(accent_combo);
    layout->addLayout(accent_row);

    // 内置方案自带底座与强调色：选中后主题/强调色没有意义，置灰避免两套配置打架
    const bool scheme_active = scheme_combo->currentData().toString() != QLatin1String(kConfigColorSchemeAuto);
    theme_follow->setEnabled(!scheme_active);
    theme_button->setEnabled(!scheme_active && !theme_follow->isChecked());
    accent_combo->setEnabled(!scheme_active);

    auto* position_row = new QHBoxLayout();
    position_row->addWidget(MakeRowLabel(QStringLiteral("标签位置"), card));
    position_row->addStretch(1);
    auto* position_combo = new NoShadowQComboBox(card);
    position_combo->setObjectName(QStringLiteral("settings-tab-position"));
    position_combo->addItem(QStringLiteral("顶部"), QString::fromLatin1(kAppearanceTabPositionTop));
    position_combo->addItem(QStringLiteral("左侧"), QString::fromLatin1(kAppearanceTabPositionLeft));
    const QString position = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigTabPosition),
                                                                    QString::fromLatin1(kConfigTabPositionDefault));
    position_combo->setCurrentIndex(qMax(0, position_combo->findData(position)));
    position_row->addWidget(position_combo);
    layout->addLayout(position_row);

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

    auto* appearance_row = new QHBoxLayout();
    appearance_row->addWidget(MakeRowLabel(QStringLiteral("标签外观"), card));
    appearance_row->addStretch(1);
    auto* appearance_combo = new NoShadowQComboBox(card);
    appearance_combo->setObjectName(QStringLiteral("settings-tab-appearance"));
    appearance_combo->addItem(QStringLiteral("胶囊"), QString::fromLatin1(kAppearanceTabChrome));
    appearance_combo->addItem(QStringLiteral("拼图"), QString::fromLatin1(kAppearanceTabPuzzle));
    const QString tab_appearance = ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigTabAppearance), QString::fromLatin1(kConfigTabAppearanceDefault));
    appearance_combo->setCurrentIndex(qMax(0, appearance_combo->findData(tab_appearance)));
    appearance_row->addWidget(appearance_combo);
    layout->addLayout(appearance_row);

    auto* banner_anchor_row = new QHBoxLayout();
    banner_anchor_row->addWidget(MakeRowLabel(QStringLiteral("横幅位置"), card));
    banner_anchor_row->addStretch(1);
    auto* banner_anchor_combo = new NoShadowQComboBox(card);
    banner_anchor_combo->setObjectName(QStringLiteral("settings-banner-anchor"));
    banner_anchor_combo->addItem(QStringLiteral("顶部"), QString::fromLatin1(kAppearanceBannerAnchorTop));
    banner_anchor_combo->addItem(QStringLiteral("底部"), QString::fromLatin1(kAppearanceBannerAnchorBottom));
    const QString banner_anchor = ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigBannerAnchor), QString::fromLatin1(kConfigBannerAnchorDefault));
    banner_anchor_combo->setCurrentIndex(qMax(0, banner_anchor_combo->findData(banner_anchor)));
    banner_anchor_row->addWidget(banner_anchor_combo);
    layout->addLayout(banner_anchor_row);

    auto* banner_growth_row = new QHBoxLayout();
    banner_growth_row->addWidget(MakeRowLabel(QStringLiteral("横幅增长"), card));
    banner_growth_row->addStretch(1);
    auto* banner_growth_combo = new NoShadowQComboBox(card);
    banner_growth_combo->setObjectName(QStringLiteral("settings-banner-growth"));
    banner_growth_combo->addItem(QStringLiteral("向下"), QString::fromLatin1(kAppearanceBannerGrowthDown));
    banner_growth_combo->addItem(QStringLiteral("向上"), QString::fromLatin1(kAppearanceBannerGrowthUp));
    const QString banner_growth = ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigBannerGrowth), QString::fromLatin1(kConfigBannerGrowthDefault));
    banner_growth_combo->setCurrentIndex(qMax(0, banner_growth_combo->findData(banner_growth)));
    banner_growth_row->addWidget(banner_growth_combo);
    layout->addLayout(banner_growth_row);

    auto* tooltip_row = new QHBoxLayout();
    auto* tooltip = new QCheckBox(QStringLiteral("自绘提示气泡"), card);
    tooltip->setObjectName(QStringLiteral("settings-custom-tooltip"));
    tooltip->setToolTip(QStringLiteral("关掉之后回退到系统默认的提示样式"));
    tooltip->setChecked(
        ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigCustomTooltip), kConfigCustomTooltipDefault));
    tooltip_row->addWidget(tooltip);
    tooltip_row->addStretch(1);
    layout->addLayout(tooltip_row);

    layout->addWidget(MakeNote(QStringLiteral("主题、强调色与配色方案即时生效。选中内置方案后，"
                                              "主题与强调色不再起作用；勾选「跟随系统」时深浅开关不可用。"),
                               card));

    connect(scheme_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [scheme_combo, theme_follow, theme_button, accent_combo](int index) {
                ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigColorScheme),
                                                       scheme_combo->itemData(index).toString());
                ConfigManager::instance().sync();
                const bool active = scheme_combo->itemData(index).toString() != QLatin1String(kConfigColorSchemeAuto);
                theme_follow->setEnabled(!active);
                theme_button->setEnabled(!active && !theme_follow->isChecked());
                accent_combo->setEnabled(!active);
            });
    // 勾上跟随系统就写 system；取消时落到"此刻生效"的那一档，
    // 否则界面会因为写入 light/dark 而跳一下
    connect(theme_follow, &QCheckBox::toggled, this, [theme_button](bool checked) {
        theme_button->setEnabled(!checked);
        const QString value = checked ? QString::fromLatin1(kAppearanceThemeSystem) : theme_style::ResolveThemeId();
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceTheme), value);
        ConfigManager::instance().sync();
    });
    connect(theme_button, &QAbstractButton::toggled, this, [](bool checked) {
        ConfigManager::instance().set<QString>(
            QString::fromLatin1(kConfigAppearanceTheme),
            checked ? QString::fromLatin1(kAppearanceThemeDark) : QString::fromLatin1(kAppearanceThemeLight));
        ConfigManager::instance().sync();
    });
    connect(accent_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [accent_combo](int index) {
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigAppearanceAccent),
                                               accent_combo->itemData(index).toString());
        ConfigManager::instance().sync();
    });
    connect(position_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [position_combo](int index) {
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigTabPosition),
                                               position_combo->itemData(index).toString());
        ConfigManager::instance().sync();
    });
    connect(tooltip, &QCheckBox::toggled, this, [](bool checked) {
        ConfigManager::instance().set<bool>(QString::fromLatin1(kConfigCustomTooltip), checked);
        ConfigManager::instance().sync();
    });
    connect(scale_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [scale_combo](int index) {
        ConfigManager::instance().set<int>(QString::fromLatin1(kConfigUiScaleIndex),
                                           scale_combo->itemData(index).toInt());
        ConfigManager::instance().sync();
    });
    connect(appearance_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [appearance_combo](int index) {
        ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigTabAppearance),
                                               appearance_combo->itemData(index).toString());
        ConfigManager::instance().sync();
    });
    connect(banner_anchor_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [banner_anchor_combo](int index) {
                ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigBannerAnchor),
                                                       banner_anchor_combo->itemData(index).toString());
                ConfigManager::instance().sync();
            });
    connect(banner_growth_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [banner_growth_combo](int index) {
                ConfigManager::instance().set<QString>(QString::fromLatin1(kConfigBannerGrowth),
                                                       banner_growth_combo->itemData(index).toString());
                ConfigManager::instance().sync();
            });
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
    auto* enable = new QCheckBox(QStringLiteral("启用内嵌 funq 测试服务端"), card);
    enable->setObjectName(QStringLiteral("settings-funq-enabled"));

    // 环境变量 QWIDGET_FUNQ 的优先级高于配置，而且会被"重启"原样继承。
    // 这时勾选框必须显示真实状态并置灰，否则会出现"关着却还开着服务端"的错觉
    const QString funq_env = qEnvironmentVariable("QWIDGET_FUNQ").trimmed();
    const bool funq_from_env = !funq_env.isEmpty();
    if (funq_from_env) {
        enable->setChecked(funq_env == QLatin1String("1"));
        enable->setEnabled(false);
        enable->setToolTip(QStringLiteral("当前由环境变量 QWIDGET_FUNQ 决定，改配置不会生效"));
    } else {
        enable->setChecked(
            ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigFunqEnabled), kConfigFunqDefaultEnabled));
    }
    enable_row->addWidget(enable);
    enable_row->addWidget(MakeRestartBadge(card));
    enable_row->addStretch(1);
    layout->addLayout(enable_row);

    auto* port_row = new QHBoxLayout();
    port_row->addWidget(MakeRowLabel(QStringLiteral("端口"), card));
    port_row->addWidget(MakeRestartBadge(card));
    port_row->addStretch(1);
    funq_port_ = new QSpinBox(card);
    funq_port_->setObjectName(QStringLiteral("settings-funq-port"));
    funq_port_->setRange(1024, 65535);

    // 端口同理：QWIDGET_FUNQ_PORT 优先于配置，设了就以它为准并锁住输入框。
    // 只设了 QWIDGET_FUNQ 时端口仍读配置，这里保持可编辑
    const int funq_env_port = qEnvironmentVariableIntValue("QWIDGET_FUNQ_PORT");
    const bool port_from_env = funq_env_port > 0;
    if (port_from_env) {
        funq_port_->setValue(funq_env_port);
        funq_port_->setToolTip(QStringLiteral("当前由环境变量 QWIDGET_FUNQ_PORT 决定，改配置不会生效"));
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
            note += QStringLiteral("QWIDGET_FUNQ 决定开关");
        }
        if (funq_from_env && port_from_env) {
            note += QStringLiteral("、");
        }
        if (port_from_env) {
            note += QStringLiteral("QWIDGET_FUNQ_PORT 决定端口");
        }
        note += QStringLiteral("，去掉对应变量后重启才会按配置走。");
    } else {
        note = QStringLiteral("只监听 127.0.0.1；开关与端口重启后生效。");
    }
    layout->addWidget(MakeNote(note, card));

    auto* ripple_row = new QHBoxLayout();
    auto* ripple = new QCheckBox(QStringLiteral("外部点击涟漪"), card);
    ripple->setObjectName(QStringLiteral("settings-click-ripple"));
    ripple->setChecked(
        ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigClickRipple), kConfigClickRippleDefault));
    ripple_row->addWidget(ripple);
    ripple_row->addStretch(1);
    layout->addLayout(ripple_row);

    connect(ripple, &QCheckBox::toggled, this, [](bool checked) {
        ConfigManager::instance().set<bool>(QString::fromLatin1(kConfigClickRipple), checked);
        ConfigManager::instance().sync();
    });

    // 一键演示：不用改上面的开关，点了会就地开服务端
    layout->addWidget(new FunqDemoPanel(card));

    connect(enable, &QCheckBox::toggled, this, [this, port_from_env](bool checked) {
        ConfigManager::instance().set<bool>(QString::fromLatin1(kConfigFunqEnabled), checked);
        ConfigManager::instance().sync();
        funq_port_->setEnabled(checked && !port_from_env);
    });
    connect(funq_port_, QOverload<int>::of(&QSpinBox::valueChanged), this, [](int value) {
        ConfigManager::instance().set<int>(QString::fromLatin1(kConfigFunqPort), value);
        ConfigManager::instance().sync();
    });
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

void SettingsPage::SyncThemeControls() {
    if (theme_follow_ == nullptr || theme_button_ == nullptr) {
        return;
    }
    const QString setting = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigAppearanceTheme),
                                                                   QString::fromLatin1(kConfigAppearanceThemeDefault));
    const bool follow = setting.trimmed().toLower() == QLatin1String(kAppearanceThemeSystem);
    const bool scheme_active =
        scheme_combo_ != nullptr && scheme_combo_->currentData().toString() != QLatin1String(kConfigColorSchemeAuto);
    // 系统深浅色变了，配置值不会跟着变：这两个控件得自己重新对齐。
    // 屏蔽信号，否则对齐动作会被当成用户操作再写一次配置
    const QSignalBlocker follow_blocker(theme_follow_);
    const QSignalBlocker button_blocker(theme_button_);
    theme_follow_->setChecked(follow);
    theme_button_->SetCheckedWithoutAnimation(theme_style::ResolveThemeId() == QLatin1String(kAppearanceThemeDark));
    theme_follow_->setEnabled(!scheme_active);
    theme_button_->setEnabled(!scheme_active && !follow);
}

void SettingsPage::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    SyncThemeControls();
}
