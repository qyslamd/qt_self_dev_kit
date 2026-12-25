#include "pages/stylesheet/scrollbar_style_page.h"

#include "pages/stylesheet/stylesheet_section.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QScrollBar>
#include <QVBoxLayout>

ScrollBarStylePage::ScrollBarStylePage(QWidget* parent) : QWidget(parent) {
    InitUi();
}

void ScrollBarStylePage::InitUi() {
    setObjectName(QStringLiteral("scrollbar-style-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(16);

    QWidget* vertical_body = nullptr;
    auto* vertical_card = MakeStyleSheetSection(
        QStringLiteral("QScrollBar（垂直）"),
        QStringLiteral("10px 轨道、5px 圆角滑块、隐藏两端箭头；滑块悬停与按下时描边色加深。拖动滑块可查看交互态。"),
        this, &vertical_body);
    auto* vertical_layout = new QVBoxLayout(vertical_body);
    vertical_layout->setContentsMargins(0, 0, 0, 0);
    vertical_layout->setSpacing(10);
    auto* vertical_bar = new QScrollBar(Qt::Vertical, vertical_body);
    vertical_bar->setObjectName(QStringLiteral("stylesheet-scrollbar-vertical"));
    vertical_bar->setRange(0, 100);
    vertical_bar->setPageStep(20);
    vertical_bar->setValue(35);
    vertical_bar->setFixedHeight(200);
    vertical_layout->addWidget(vertical_bar, 0, Qt::AlignHCenter);
    vertical_layout->addWidget(new QLabel(QStringLiteral("范围 0-100，当前值 35"), vertical_body), 0, Qt::AlignHCenter);
    vertical_layout->addStretch(1);

    QWidget* horizontal_body = nullptr;
    auto* horizontal_card = MakeStyleSheetSection(
        QStringLiteral("QScrollBar（水平）"),
        QStringLiteral("与垂直滚动条共用同一套配色与圆角规则，只交换宽高方向；最小滑块长度 30px。"), this,
        &horizontal_body);
    auto* horizontal_layout = new QVBoxLayout(horizontal_body);
    horizontal_layout->setContentsMargins(0, 0, 0, 0);
    horizontal_layout->setSpacing(10);
    auto* horizontal_bar = new QScrollBar(Qt::Horizontal, horizontal_body);
    horizontal_bar->setObjectName(QStringLiteral("stylesheet-scrollbar-horizontal"));
    horizontal_bar->setRange(0, 100);
    horizontal_bar->setPageStep(20);
    horizontal_bar->setValue(55);
    horizontal_bar->setFixedWidth(260);
    horizontal_layout->addWidget(horizontal_bar, 0, Qt::AlignLeft);
    horizontal_layout->addWidget(new QLabel(QStringLiteral("范围 0-100，当前值 55"), horizontal_body), 0,
                                 Qt::AlignLeft);
    horizontal_layout->addStretch(1);

    root->addWidget(vertical_card, 1);
    root->addWidget(horizontal_card, 1);
}
