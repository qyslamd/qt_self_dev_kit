#include "toolbox_page.h"

#include "shared/hover_button.h"
#include "shared/no_shadow_combobox.h"
#include "shared/quick_switch.h"
#include "shared/toast.h"

#include <QAbstractButton>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

QLabel* MakeLabel(const QString& text, const QString& object_name, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(object_name);
    return label;
}

QFrame* MakeCard(QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("toolbox-card"));
    return card;
}

QLabel* MakeSectionTitle(const QString& text, QWidget* parent) {
    return MakeLabel(text, QStringLiteral("toolbox-section-title"), parent);
}

}  // namespace

ToolboxPage::ToolboxPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("toolbox-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(14);

    root->addWidget(MakeLabel(QStringLiteral("控件工具箱"), QStringLiteral("toolbox-title"), this));
    auto* desc = MakeLabel(QStringLiteral("通用自绘控件与临时提示示例：开关、悬停按钮、无阴影下拉、Toast 浮层。"
                                          "配色取 QPalette，可直接拷到其它项目使用。"),
                           QStringLiteral("toolbox-desc"), this);
    desc->setWordWrap(true);
    root->addWidget(desc);

    root->addWidget(MakeSwitchCard());
    root->addWidget(MakeButtonCard());
    root->addWidget(MakeComboCard());
    root->addWidget(MakeToastCard());
    root->addWidget(MakeNoteCard());
    root->addStretch(1);
}

QWidget* ToolboxPage::MakeSwitchCard() {
    auto* card = MakeCard(this);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(10);
    layout->addWidget(MakeSectionTitle(QStringLiteral("开关 QuickSwitch"), card));

    auto* row = new QHBoxLayout();
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(10);
    row->addWidget(MakeLabel(QStringLiteral("启用示例功能"), QStringLiteral("toolbox-row-label"), card));
    switch_ = new QuickSwitch(card);
    switch_->setObjectName(QStringLiteral("toolbox-switch"));
    row->addWidget(switch_);
    switch_state_ = MakeLabel(QStringLiteral("当前：关"), QStringLiteral("toolbox-value"), card);
    row->addWidget(switch_state_);
    row->addStretch(1);
    layout->addLayout(row);

    auto* disabled_row = new QHBoxLayout();
    disabled_row->setContentsMargins(0, 0, 0, 0);
    disabled_row->setSpacing(10);
    disabled_row->addWidget(MakeLabel(QStringLiteral("禁用态"), QStringLiteral("toolbox-row-label"), card));
    auto* disabled = new QuickSwitch(card);
    disabled->setObjectName(QStringLiteral("toolbox-switch-disabled"));
    disabled->setChecked(true);
    disabled->setEnabled(false);
    disabled_row->addWidget(disabled);
    disabled_row->addStretch(1);
    layout->addLayout(disabled_row);

    connect(switch_, &QAbstractButton::toggled, this, [this](bool checked) {
        switch_state_->setText(checked ? QStringLiteral("当前：开") : QStringLiteral("当前：关"));
    });
    return card;
}

QWidget* ToolboxPage::MakeButtonCard() {
    auto* card = MakeCard(this);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(10);
    layout->addWidget(MakeSectionTitle(QStringLiteral("悬停按钮 HoverButton"), card));

    auto* row = new QHBoxLayout();
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(12);

    auto* primary = new HoverButton(QStringLiteral("主要操作"), HoverButton::Primary, card);
    primary->setObjectName(QStringLiteral("toolbox-primary"));
    auto* secondary = new HoverButton(QStringLiteral("次要操作"), HoverButton::Secondary, card);
    secondary->setObjectName(QStringLiteral("toolbox-secondary"));
    secondary->SetLeadingIcon(QIcon(QStringLiteral(":/icons/home.svg")));
    row->addWidget(primary);
    row->addWidget(secondary);
    row->addStretch(1);
    layout->addLayout(row);

    click_count_ = MakeLabel(QStringLiteral("点击次数：0"), QStringLiteral("toolbox-value"), card);
    layout->addWidget(click_count_);

    const auto count_click = [this]() {
        ++clicks_;
        click_count_->setText(QStringLiteral("点击次数：%1").arg(clicks_));
    };
    connect(primary, &QAbstractButton::clicked, this, count_click);
    connect(secondary, &QAbstractButton::clicked, this, count_click);
    return card;
}

QWidget* ToolboxPage::MakeComboCard() {
    auto* card = MakeCard(this);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(10);
    layout->addWidget(MakeSectionTitle(QStringLiteral("下拉 NoShadowQComboBox"), card));

    auto* row = new QHBoxLayout();
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(10);
    auto* combo = new NoShadowQComboBox(card);
    combo->setObjectName(QStringLiteral("toolbox-combo"));
    combo->addItem(QStringLiteral("浅色"));
    combo->addItem(QStringLiteral("深色"));
    combo->addItem(QStringLiteral("跟随系统"));
    combo->setFixedWidth(200);
    row->addWidget(combo);
    combo_state_ = MakeLabel(QStringLiteral("当前：浅色"), QStringLiteral("toolbox-value"), card);
    row->addWidget(combo_state_);
    row->addStretch(1);
    layout->addLayout(row);

    connect(combo, &QComboBox::currentTextChanged, this,
            [this](const QString& text) { combo_state_->setText(QStringLiteral("当前：%1").arg(text)); });
    return card;
}

QWidget* ToolboxPage::MakeToastCard() {
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("toolbox-toast-card"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(10);
    layout->addWidget(MakeSectionTitle(QStringLiteral("Toast 浮层"), card));

    auto* row = new QHBoxLayout();
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(10);

    QWidget* host = window();
    const auto make_button = [card](const QString& text, const QString& object_name) {
        auto* button = new QPushButton(text, card);
        button->setObjectName(object_name);
        button->setCursor(Qt::PointingHandCursor);
        button->setFixedWidth(120);
        return button;
    };
    auto* info = make_button(QStringLiteral("信息提示"), QStringLiteral("toolbox-toast-info"));
    auto* success = make_button(QStringLiteral("成功提示"), QStringLiteral("toolbox-toast-success"));
    auto* warning = make_button(QStringLiteral("警告提示"), QStringLiteral("toolbox-toast-warning"));
    auto* error = make_button(QStringLiteral("错误提示"), QStringLiteral("toolbox-toast-error"));

    connect(info, &QPushButton::clicked, this,
            [host]() { ShowToast(host, QStringLiteral("这是一条信息提示"), ToastKind::kInfo); });
    connect(success, &QPushButton::clicked, this,
            [host]() { ShowToast(host, QStringLiteral("操作已完成"), ToastKind::kSuccess); });
    connect(warning, &QPushButton::clicked, this,
            [host]() { ShowToast(host, QStringLiteral("请注意：参数可能不生效"), ToastKind::kWarning); });
    connect(error, &QPushButton::clicked, this,
            [host]() { ShowToast(host, QStringLiteral("保存失败，请重试"), ToastKind::kError); });

    row->addWidget(info);
    row->addWidget(success);
    row->addWidget(warning);
    row->addWidget(error);
    row->addStretch(1);
    layout->addLayout(row);

    auto* note = MakeLabel(QStringLiteral("宿主是主窗口：浮层底部居中、淡入淡出、自动消失，不受页面布局裁剪。"
                                          "实现：ToastOverlay 挂在宿主窗口上，QTimer 控制停留时间，"
                                          "QVariantAnimation 做淡入淡出；同一宿主只保留一个浮层，"
                                          "重复触发会更新文案并重新计时。"),
                           QStringLiteral("toolbox-note"), card);
    note->setWordWrap(true);
    layout->addWidget(note);
    return card;
}

QWidget* ToolboxPage::MakeNoteCard() {
    auto* card = MakeCard(this);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(8);
    layout->addWidget(MakeSectionTitle(QStringLiteral("为什么自绘"), card));
    auto* note = MakeLabel(QStringLiteral("动画（旋钮位移、文字滑动、覆盖层淡入）和手绘箭头 QSS 表达不了，"
                                          "所以开关与按钮继承 QAbstractButton 自己画；下拉只借用 QSS，"
                                          "用 NoShadowQComboBox 去掉系统弹窗阴影。"),
                           QStringLiteral("toolbox-note"), card);
    note->setWordWrap(true);
    layout->addWidget(note);
    return card;
}
