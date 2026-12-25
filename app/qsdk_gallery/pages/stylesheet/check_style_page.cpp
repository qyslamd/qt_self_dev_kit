#include "pages/stylesheet/check_style_page.h"

#include "pages/stylesheet/stylesheet_section.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QRadioButton>
#include <QVBoxLayout>

CheckStylePage::CheckStylePage(QWidget* parent) : QWidget(parent) {
    InitUi();
}

void CheckStylePage::InitUi() {
    setObjectName(QStringLiteral("check-style-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(16);

    QWidget* check_body = nullptr;
    auto* check_card = MakeStyleSheetSection(
        QStringLiteral("QCheckBox"),
        QStringLiteral("勾选框的未选中、选中、半选与禁用态；指示器圆角、描边和对勾来自 button.qss，"
                       "悬停在演示中可直接交互查看。"),
        this, &check_body);
    auto* check_layout = new QVBoxLayout(check_body);
    check_layout->setContentsMargins(0, 0, 0, 0);
    check_layout->setSpacing(10);
    auto* check_unchecked = new QCheckBox(QStringLiteral("未选中"), check_body);
    check_unchecked->setObjectName(QStringLiteral("stylesheet-check-box"));
    auto* check_checked = new QCheckBox(QStringLiteral("已选中"), check_body);
    check_checked->setObjectName(QStringLiteral("stylesheet-check-box-checked"));
    check_checked->setChecked(true);
    auto* check_partial = new QCheckBox(QStringLiteral("半选（三态）"), check_body);
    check_partial->setObjectName(QStringLiteral("stylesheet-check-box-partial"));
    check_partial->setTristate(true);
    check_partial->setCheckState(Qt::PartiallyChecked);
    auto* check_disabled = new QCheckBox(QStringLiteral("禁用未选中"), check_body);
    check_disabled->setEnabled(false);
    auto* check_disabled_checked = new QCheckBox(QStringLiteral("禁用已选中"), check_body);
    check_disabled_checked->setChecked(true);
    check_disabled_checked->setEnabled(false);
    check_layout->addWidget(check_unchecked);
    check_layout->addWidget(check_checked);
    check_layout->addWidget(check_partial);
    check_layout->addWidget(check_disabled);
    check_layout->addWidget(check_disabled_checked);
    check_layout->addStretch(1);

    QWidget* radio_body = nullptr;
    auto* radio_card = MakeStyleSheetSection(
        QStringLiteral("QRadioButton"), QStringLiteral("单选框的选中圆点、未选中描边与禁用态；同一按钮组内互斥切换。"),
        this, &radio_body);
    auto* radio_layout = new QVBoxLayout(radio_body);
    radio_layout->setContentsMargins(0, 0, 0, 0);
    radio_layout->setSpacing(10);
    auto* radio_group = new QButtonGroup(this);
    auto* radio_first = new QRadioButton(QStringLiteral("选项一（已选中）"), radio_body);
    radio_first->setObjectName(QStringLiteral("stylesheet-radio-button-first"));
    radio_first->setChecked(true);
    auto* radio_second = new QRadioButton(QStringLiteral("选项二"), radio_body);
    auto* radio_third = new QRadioButton(QStringLiteral("选项三"), radio_body);
    auto* radio_disabled = new QRadioButton(QStringLiteral("禁用选项"), radio_body);
    radio_disabled->setEnabled(false);
    radio_group->addButton(radio_first);
    radio_group->addButton(radio_second);
    radio_group->addButton(radio_third);
    radio_group->addButton(radio_disabled);
    radio_layout->addWidget(radio_first);
    radio_layout->addWidget(radio_second);
    radio_layout->addWidget(radio_third);
    radio_layout->addWidget(radio_disabled);
    radio_layout->addStretch(1);

    root->addWidget(check_card, 1);
    root->addWidget(radio_card, 1);
}
