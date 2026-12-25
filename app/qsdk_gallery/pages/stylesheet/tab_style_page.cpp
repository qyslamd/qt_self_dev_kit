#include "pages/stylesheet/tab_style_page.h"

#include "pages/stylesheet/stylesheet_section.h"

#include <QLabel>
#include <QTabWidget>
#include <QVBoxLayout>

namespace {

QWidget* MakeTabContent(const QString& text, QWidget* parent) {
    auto* page = new QWidget(parent);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(4, 12, 4, 12);
    auto* label = new QLabel(text, page);
    label->setWordWrap(true);
    layout->addWidget(label);
    layout->addStretch(1);
    return page;
}

}  // namespace

TabStylePage::TabStylePage(QWidget* parent) : QWidget(parent) {
    InitUi();
}

void TabStylePage::InitUi() {
    setObjectName(QStringLiteral("tab-style-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    QWidget* body = nullptr;
    auto* card = MakeStyleSheetSection(
        QStringLiteral("QTabWidget / QTabBar"),
        QStringLiteral("页签条左对齐、透明底，页签为独立软底胶囊：悬停浅底、选中主题色加粗；内容面板透明无边框，"
                       "由外层卡片决定底色与圆角。"),
        this, &body);
    auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* tabs = new QTabWidget(body);
    tabs->setObjectName(QStringLiteral("stylesheet-tab-widget"));
    tabs->setMovable(true);
    tabs->setMinimumHeight(220);
    tabs->addTab(
        MakeTabContent(QStringLiteral("第一个页签的内容：面板透明无边框，页签条与内容区域保持同一套主题令牌。"), tabs),
        QStringLiteral("概览"));
    tabs->addTab(MakeTabContent(
                     QStringLiteral("第二个页签的内容：悬停与选中态使用不同的底色和字重，选中项文字变主题色。"), tabs),
                 QStringLiteral("属性"));
    tabs->addTab(MakeTabContent(QStringLiteral("第三个页签的内容：页签宽度、内边距与圆角均来自底座 tab.qss。"), tabs),
                 QStringLiteral("日志"));
    layout->addWidget(tabs, 1);
    root->addWidget(card, 1);
}
