#include "pages/stylesheet/label_style_page.h"

#include "pages/stylesheet/stylesheet_section.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QVariant>

LabelStylePage::LabelStylePage(QWidget* parent) : QWidget(parent) {
    InitUi();
}

void LabelStylePage::InitUi() {
    setObjectName(QStringLiteral("label-style-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(16);

    QWidget* base_body = nullptr;
    auto* base_card = MakeStyleSheetSection(
        QStringLiteral("QLabel 基础态"),
        QStringLiteral("默认文本使用主文本色，禁用态切换为弱化的禁用色；字号与颜色随主题令牌变化。"), this, &base_body);
    auto* base_layout = new QVBoxLayout(base_body);
    base_layout->setContentsMargins(0, 0, 0, 0);
    base_layout->setSpacing(10);
    auto* default_label = new QLabel(QStringLiteral("默认文本：@md-on-surface"), base_body);
    default_label->setObjectName(QStringLiteral("stylesheet-label-default"));
    base_layout->addWidget(default_label);
    auto* secondary_label = new QLabel(QStringLiteral("次要说明文本"), base_body);
    base_layout->addWidget(secondary_label);
    auto* disabled_label = new QLabel(QStringLiteral("禁用文本：@md-disabled-content"), base_body);
    disabled_label->setEnabled(false);
    base_layout->addWidget(disabled_label);
    base_layout->addStretch(1);

    QWidget* role_body = nullptr;
    auto* role_card = MakeStyleSheetSection(
        QStringLiteral("QLabel 动态角色"),
        QStringLiteral("role=error / role=hint 用于提示文本，homeCheckItem 搭配 ok 属性区分自检通过或失败。"), this,
        &role_body);
    auto* role_layout = new QVBoxLayout(role_body);
    role_layout->setContentsMargins(0, 0, 0, 0);
    role_layout->setSpacing(10);

    auto* error_label = new QLabel(QStringLiteral("错误提示：输入内容不符合要求"), role_body);
    error_label->setObjectName(QStringLiteral("stylesheet-label-error"));
    error_label->setProperty("role", QStringLiteral("error"));
    auto* hint_label = new QLabel(QStringLiteral("提示文本：请按说明填写"), role_body);
    hint_label->setObjectName(QStringLiteral("stylesheet-label-hint"));
    hint_label->setProperty("role", QStringLiteral("hint"));
    auto* check_ok = new QLabel(QStringLiteral("自检项：通过"), role_body);
    check_ok->setObjectName(QStringLiteral("stylesheet-label-check-ok"));
    check_ok->setProperty("homeCheckItem", true);
    check_ok->setProperty("ok", true);
    auto* check_failed = new QLabel(QStringLiteral("自检项：失败"), role_body);
    check_failed->setObjectName(QStringLiteral("stylesheet-label-check-failed"));
    check_failed->setProperty("homeCheckItem", true);
    check_failed->setProperty("ok", false);
    role_layout->addWidget(error_label);
    role_layout->addWidget(hint_label);
    role_layout->addWidget(check_ok);
    role_layout->addWidget(check_failed);
    role_layout->addStretch(1);

    root->addWidget(base_card, 1);
    root->addWidget(role_card, 1);
}
