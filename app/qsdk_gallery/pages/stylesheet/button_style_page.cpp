#include "pages/stylesheet/button_style_page.h"

#include "pages/stylesheet/stylesheet_section.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVariant>

ButtonStylePage::ButtonStylePage(QWidget* parent) : QWidget(parent) {
    InitUi();
}

void ButtonStylePage::InitUi() {
    setObjectName(QStringLiteral("button-style-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(16);

    // QPushButton：默认主按钮与 role 控制的外观
    QWidget* push_body = nullptr;
    auto* push_card = MakeStyleSheetSection(
        QStringLiteral("QPushButton"),
        QStringLiteral("默认按主按钮绘制；role 属性切换次按钮、危险按钮，另有禁用态、链接式与只读页小动作按钮。"), this,
        &push_body);
    auto* push_grid = new QGridLayout(push_body);
    push_grid->setContentsMargins(0, 0, 0, 0);
    push_grid->setHorizontalSpacing(10);
    push_grid->setVerticalSpacing(10);

    auto* primary_button = new QPushButton(QStringLiteral("主按钮"), push_body);
    primary_button->setObjectName(QStringLiteral("stylesheet-push-button"));
    auto* secondary_button = new QPushButton(QStringLiteral("次按钮"), push_body);
    secondary_button->setProperty("role", QStringLiteral("secondary"));
    auto* danger_button = new QPushButton(QStringLiteral("危险操作"), push_body);
    danger_button->setProperty("role", QStringLiteral("danger"));
    auto* disabled_primary = new QPushButton(QStringLiteral("禁用主按钮"), push_body);
    disabled_primary->setEnabled(false);
    auto* disabled_secondary = new QPushButton(QStringLiteral("禁用次按钮"), push_body);
    disabled_secondary->setProperty("role", QStringLiteral("secondary"));
    disabled_secondary->setEnabled(false);
    auto* link_button = new QPushButton(QStringLiteral("文本链接按钮"), push_body);
    link_button->setProperty("homeLink", true);
    auto* action_button = new QPushButton(QStringLiteral("小动作按钮"), push_body);
    action_button->setProperty("homeAction", true);

    push_grid->addWidget(primary_button, 0, 0);
    push_grid->addWidget(secondary_button, 0, 1);
    push_grid->addWidget(danger_button, 0, 2);
    push_grid->addWidget(disabled_primary, 1, 0);
    push_grid->addWidget(disabled_secondary, 1, 1);
    push_grid->addWidget(link_button, 2, 0);
    push_grid->addWidget(action_button, 2, 1);
    push_grid->setColumnStretch(3, 1);
    push_grid->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    // QToolButton：默认中性外观与 role 主题按钮
    QWidget* tool_body = nullptr;
    auto* tool_card = MakeStyleSheetSection(
        QStringLiteral("QToolButton"),
        QStringLiteral("默认透明中性外观，支持悬停、按下、选中与禁用状态；role 属性可切换主题按钮与危险工具。"), this,
        &tool_body);
    auto* tool_grid = new QGridLayout(tool_body);
    tool_grid->setContentsMargins(0, 0, 0, 0);
    tool_grid->setHorizontalSpacing(10);
    tool_grid->setVerticalSpacing(10);

    auto* tool_default = new QToolButton(tool_body);
    tool_default->setObjectName(QStringLiteral("stylesheet-tool-button"));
    tool_default->setText(QStringLiteral("工具按钮"));
    auto* tool_checked = new QToolButton(tool_body);
    tool_checked->setObjectName(QStringLiteral("stylesheet-tool-button-checked"));
    tool_checked->setText(QStringLiteral("选中态"));
    tool_checked->setCheckable(true);
    tool_checked->setChecked(true);
    auto* tool_danger = new QToolButton(tool_body);
    tool_danger->setText(QStringLiteral("危险工具"));
    tool_danger->setProperty("role", QStringLiteral("danger"));
    auto* tool_disabled = new QToolButton(tool_body);
    tool_disabled->setText(QStringLiteral("禁用工具"));
    tool_disabled->setEnabled(false);
    auto* tool_primary = new QToolButton(tool_body);
    tool_primary->setText(QStringLiteral("主工具按钮"));
    tool_primary->setProperty("role", QStringLiteral("primary"));

    tool_grid->addWidget(tool_default, 0, 0);
    tool_grid->addWidget(tool_checked, 0, 1);
    tool_grid->addWidget(tool_danger, 0, 2);
    tool_grid->addWidget(tool_disabled, 1, 0);
    tool_grid->addWidget(tool_primary, 1, 1);
    tool_grid->setColumnStretch(3, 1);
    tool_grid->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    // QCheckBox / QRadioButton：指示器状态
    QWidget* check_body = nullptr;
    auto* check_card = MakeStyleSheetSection(
        QStringLiteral("QCheckBox / QRadioButton"),
        QStringLiteral("勾选框与单选框的未选中、选中和禁用样式，指示器边框与填充随主题令牌变化。"), this, &check_body);
    auto* check_columns = new QHBoxLayout(check_body);
    check_columns->setContentsMargins(0, 0, 0, 0);
    check_columns->setSpacing(32);

    auto* check_column = new QVBoxLayout();
    check_column->setContentsMargins(0, 0, 0, 0);
    check_column->setSpacing(8);
    auto* check_title = new QLabel(QStringLiteral("QCheckBox"), check_body);
    check_title->setObjectName(QStringLiteral("stylesheet-note"));
    check_column->addWidget(check_title);
    auto* check_unchecked = new QCheckBox(QStringLiteral("未选中"), check_body);
    auto* check_checked = new QCheckBox(QStringLiteral("已选中"), check_body);
    check_checked->setChecked(true);
    auto* check_disabled = new QCheckBox(QStringLiteral("禁用"), check_body);
    check_disabled->setEnabled(false);
    auto* check_checked_disabled = new QCheckBox(QStringLiteral("选中且禁用"), check_body);
    check_checked_disabled->setChecked(true);
    check_checked_disabled->setEnabled(false);
    check_column->addWidget(check_unchecked);
    check_column->addWidget(check_checked);
    check_column->addWidget(check_disabled);
    check_column->addWidget(check_checked_disabled);
    check_column->addStretch(1);
    check_columns->addLayout(check_column);

    auto* radio_column = new QVBoxLayout();
    radio_column->setContentsMargins(0, 0, 0, 0);
    radio_column->setSpacing(8);
    auto* radio_title = new QLabel(QStringLiteral("QRadioButton"), check_body);
    radio_title->setObjectName(QStringLiteral("stylesheet-note"));
    radio_column->addWidget(radio_title);
    auto* radio_group = new QButtonGroup(check_body);
    auto* radio_first = new QRadioButton(QStringLiteral("选项一"), check_body);
    radio_first->setChecked(true);
    auto* radio_second = new QRadioButton(QStringLiteral("选项二"), check_body);
    auto* radio_disabled = new QRadioButton(QStringLiteral("禁用选项"), check_body);
    radio_disabled->setEnabled(false);
    radio_group->addButton(radio_first);
    radio_group->addButton(radio_second);
    radio_group->addButton(radio_disabled);
    radio_column->addWidget(radio_first);
    radio_column->addWidget(radio_second);
    radio_column->addWidget(radio_disabled);
    radio_column->addStretch(1);
    check_columns->addLayout(radio_column);
    check_columns->addStretch(1);

    // QDialogButtonBox：按钮最小宽度统一
    QWidget* box_body = nullptr;
    auto* box_card = MakeStyleSheetSection(
        QStringLiteral("QDialogButtonBox"),
        QStringLiteral("对话框按钮盒里的 QPushButton 统一设置最小宽度，长短不一的按钮文案也能对齐。"), this, &box_body);
    auto* box_layout = new QVBoxLayout(box_body);
    box_layout->setContentsMargins(0, 0, 0, 0);
    box_layout->setSpacing(10);
    auto* button_box = new QDialogButtonBox(box_body);
    button_box->addButton(QStringLiteral("确定"), QDialogButtonBox::AcceptRole);
    button_box->addButton(QStringLiteral("取消"), QDialogButtonBox::RejectRole);
    button_box->addButton(QStringLiteral("应用"), QDialogButtonBox::ApplyRole);
    box_layout->addWidget(button_box);
    box_layout->addStretch(1);

    auto* first_row = new QHBoxLayout();
    first_row->setContentsMargins(0, 0, 0, 0);
    first_row->setSpacing(16);
    first_row->addWidget(push_card, 1);
    first_row->addWidget(tool_card, 1);
    root->addLayout(first_row);

    auto* second_row = new QHBoxLayout();
    second_row->setContentsMargins(0, 0, 0, 0);
    second_row->setSpacing(16);
    second_row->addWidget(check_card, 1);
    second_row->addWidget(box_card, 1);
    root->addLayout(second_row);
    root->addStretch(1);
}
