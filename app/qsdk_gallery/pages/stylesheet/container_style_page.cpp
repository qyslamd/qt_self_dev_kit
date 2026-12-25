#include "pages/stylesheet/container_style_page.h"

#include "pages/stylesheet/stylesheet_section.h"
#include "widgets/banner.h"

#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QSplitter>
#include <QVBoxLayout>
#include <QVariant>

ContainerStylePage::ContainerStylePage(QWidget* parent) : QWidget(parent) {
    InitUi();
}

void ContainerStylePage::InitUi() {
    setObjectName(QStringLiteral("container-style-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(16);

    auto* first_row = new QHBoxLayout();
    first_row->setContentsMargins(0, 0, 0, 0);
    first_row->setSpacing(16);

    QWidget* group_body = nullptr;
    auto* group_card = MakeStyleSheetSection(
        QStringLiteral("QGroupBox / QFrame[homeCard=\"true\"]"),
        QStringLiteral("分组框的圆角描边、标题位置、悬停主色与禁用态；homeCard 信息卡片使用更浅的描边与 10px 圆角。"),
        this, &group_body);
    auto* group_layout = new QHBoxLayout(group_body);
    group_layout->setContentsMargins(0, 0, 0, 0);
    group_layout->setSpacing(12);

    auto* group_box = new QGroupBox(QStringLiteral("分组框"), group_body);
    auto* group_inner = new QVBoxLayout(group_box);
    group_inner->setContentsMargins(12, 12, 12, 12);
    group_inner->addWidget(new QLabel(QStringLiteral("QGroupBox 内容区域"), group_box));
    group_layout->addWidget(group_box, 1);

    auto* disabled_group = new QGroupBox(QStringLiteral("禁用分组框"), group_body);
    auto* disabled_inner = new QVBoxLayout(disabled_group);
    disabled_inner->setContentsMargins(12, 12, 12, 12);
    disabled_inner->addWidget(new QLabel(QStringLiteral("禁用状态"), disabled_group));
    disabled_group->setEnabled(false);
    group_layout->addWidget(disabled_group, 1);

    auto* home_card = new QFrame(group_body);
    home_card->setObjectName(QStringLiteral("stylesheet-home-card"));
    home_card->setProperty("homeCard", true);
    auto* home_layout = new QVBoxLayout(home_card);
    home_layout->setContentsMargins(12, 12, 12, 12);
    home_layout->addWidget(new QLabel(QStringLiteral("homeCard 信息卡片"), home_card));
    home_layout->addStretch(1);
    group_layout->addWidget(home_card, 1);

    QWidget* scroll_body = nullptr;
    auto* scroll_card = MakeStyleSheetSection(
        QStringLiteral("QScrollArea"),
        QStringLiteral("中性滚动容器：透明底、无边框，viewport 与直接子控件保持透明，滚动条按底座样式绘制。"), this,
        &scroll_body);
    auto* scroll_layout = new QVBoxLayout(scroll_body);
    scroll_layout->setContentsMargins(0, 0, 0, 0);
    auto* scroll_area = new QScrollArea(scroll_body);
    scroll_area->setObjectName(QStringLiteral("stylesheet-scroll-area"));
    scroll_area->setWidgetResizable(true);
    scroll_area->setFixedHeight(150);
    auto* scroll_content = new QWidget(scroll_area);
    auto* scroll_content_layout = new QVBoxLayout(scroll_content);
    scroll_content_layout->setContentsMargins(4, 4, 4, 4);
    scroll_content_layout->setSpacing(6);
    for (int i = 1; i <= 20; ++i) {
        scroll_content_layout->addWidget(new QLabel(
            QStringLiteral("第 %1 行：QScrollArea 的 viewport 透明，内容区按卡片底色透出").arg(i), scroll_content));
    }
    scroll_area->setWidget(scroll_content);
    scroll_layout->addWidget(scroll_area);

    first_row->addWidget(group_card, 3);
    first_row->addWidget(scroll_card, 2);
    root->addLayout(first_row);

    auto* second_row = new QHBoxLayout();
    second_row->setContentsMargins(0, 0, 0, 0);
    second_row->setSpacing(16);

    QWidget* splitter_body = nullptr;
    auto* splitter_card = MakeStyleSheetSection(
        QStringLiteral("QSplitter"),
        QStringLiteral("分割器本体透明，分隔条宽 6px；悬停或按下时变为主题色，可拖动改变两侧宽度。"), this,
        &splitter_body);
    auto* splitter_layout = new QVBoxLayout(splitter_body);
    splitter_layout->setContentsMargins(0, 0, 0, 0);
    auto* splitter = new QSplitter(Qt::Horizontal, splitter_body);
    splitter->setObjectName(QStringLiteral("stylesheet-splitter"));
    splitter->setMinimumHeight(96);
    auto* split_left = new QLabel(QStringLiteral("左侧面板"), splitter);
    split_left->setAlignment(Qt::AlignCenter);
    auto* split_right = new QLabel(QStringLiteral("右侧面板"), splitter);
    split_right->setAlignment(Qt::AlignCenter);
    splitter->addWidget(split_left);
    splitter->addWidget(split_right);
    splitter->setSizes({140, 140});
    splitter_layout->addWidget(splitter);

    QWidget* banner_body = nullptr;
    auto* banner_card = MakeStyleSheetSection(
        QStringLiteral("BannerBar"),
        QStringLiteral("三种横幅种类：info 使用主题色染底，warning 使用语义警告色，action 使用次要表面色。"), this,
        &banner_body);
    auto* banner_layout = new QVBoxLayout(banner_body);
    banner_layout->setContentsMargins(0, 0, 0, 0);
    banner_layout->setSpacing(10);
    banner_layout->addWidget(new BannerBar(BannerSpec{QStringLiteral("stylesheet-banner-info"),
                                                      QStringLiteral("信息横幅：普通状态提示"), BannerKind::kInfo},
                                           banner_body));
    banner_layout->addWidget(new BannerBar(BannerSpec{QStringLiteral("stylesheet-banner-warning"),
                                                      QStringLiteral("警告横幅：需要留意的状态"), BannerKind::kWarning},
                                           banner_body));
    banner_layout->addWidget(new BannerBar(BannerSpec{QStringLiteral("stylesheet-banner-action"),
                                                      QStringLiteral("操作横幅：需要用户动手"), BannerKind::kAction},
                                           banner_body));
    banner_layout->addStretch(1);

    second_row->addWidget(splitter_card, 1);
    second_row->addWidget(banner_card, 1);
    root->addLayout(second_row);
    root->addStretch(1);
}
