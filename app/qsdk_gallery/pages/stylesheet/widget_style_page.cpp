#include "pages/stylesheet/widget_style_page.h"

#include "pages/stylesheet/stylesheet_section.h"

#include <QDockWidget>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QPainter>
#include <QPalette>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QVariant>

WidgetStylePage::WidgetStylePage(QWidget* parent) : QWidget(parent) {
    InitUi();
}

void WidgetStylePage::InitUi() {
    setObjectName(QStringLiteral("widget-style-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(16);

    auto* first_row = new QHBoxLayout();
    first_row->setContentsMargins(0, 0, 0, 0);
    first_row->setSpacing(16);

    QWidget* graphics_body = nullptr;
    auto* graphics_card = MakeStyleSheetSection(
        QStringLiteral("QGraphicsView"),
        QStringLiteral("透明底、1px 浅描边圆角外框，底部不画边框；适合与页面卡片自然衔接。"), this, &graphics_body);
    auto* graphics_layout = new QVBoxLayout(graphics_body);
    graphics_layout->setContentsMargins(0, 0, 0, 0);
    auto* scene = new QGraphicsScene(this);
    auto* text_item = scene->addText(QStringLiteral("QGraphicsView 示例"));
    text_item->setDefaultTextColor(palette().color(QPalette::WindowText));
    scene->setSceneRect(0, 0, 320, 120);
    auto* view = new QGraphicsView(scene, graphics_body);
    view->setObjectName(QStringLiteral("stylesheet-graphics-view"));
    view->setRenderHint(QPainter::Antialiasing, true);
    view->setMinimumHeight(150);
    graphics_layout->addWidget(view);

    QWidget* stack_body = nullptr;
    auto* stack_card = MakeStyleSheetSection(
        QStringLiteral("QStackedWidget"),
        QStringLiteral("堆叠容器本身透明不画底，页面切换只换内容，外层卡片底色与圆角保持不变。"), this, &stack_body);
    auto* stack_layout = new QVBoxLayout(stack_body);
    stack_layout->setContentsMargins(0, 0, 0, 0);
    stack_layout->setSpacing(10);
    auto* stack = new QStackedWidget(stack_body);
    stack->setObjectName(QStringLiteral("stylesheet-stacked-widget"));
    stack->setMinimumHeight(80);
    auto* first_page = new QLabel(QStringLiteral("第一页：QStackedWidget 背景透明"), stack);
    first_page->setAlignment(Qt::AlignCenter);
    auto* second_page = new QLabel(QStringLiteral("第二页：切换不改变外层卡片底色"), stack);
    second_page->setAlignment(Qt::AlignCenter);
    stack->addWidget(first_page);
    stack->addWidget(second_page);
    stack_layout->addWidget(stack, 1);

    auto* button_row = new QHBoxLayout();
    button_row->setContentsMargins(0, 0, 0, 0);
    button_row->setSpacing(8);
    auto* prev_button = new QPushButton(QStringLiteral("上一页"), stack_body);
    auto* next_button = new QPushButton(QStringLiteral("下一页"), stack_body);
    prev_button->setProperty("role", QStringLiteral("secondary"));
    next_button->setProperty("role", QStringLiteral("secondary"));
    connect(prev_button, &QPushButton::clicked, this,
            [stack]() { stack->setCurrentIndex((stack->currentIndex() - 1 + stack->count()) % stack->count()); });
    connect(next_button, &QPushButton::clicked, this,
            [stack]() { stack->setCurrentIndex((stack->currentIndex() + 1) % stack->count()); });
    button_row->addWidget(prev_button);
    button_row->addWidget(next_button);
    button_row->addStretch(1);
    stack_layout->addLayout(button_row);

    first_row->addWidget(graphics_card, 1);
    first_row->addWidget(stack_card, 1);
    root->addLayout(first_row);

    QWidget* window_body = nullptr;
    auto* window_card = MakeStyleSheetSection(
        QStringLiteral("QMainWindow::separator"),
        QStringLiteral("可停靠窗口之间的分隔条默认透明、宽 6px；悬停或按下时变为主题色，可拖动调整停靠区宽度。"), this,
        &window_body);
    auto* window_layout = new QVBoxLayout(window_body);
    window_layout->setContentsMargins(0, 0, 0, 0);

    auto* mini_window = new QMainWindow(window_body);
    mini_window->setWindowFlags(Qt::Widget);
    mini_window->setMinimumHeight(150);
    auto* central = new QLabel(QStringLiteral("中央区域"), mini_window);
    central->setAlignment(Qt::AlignCenter);
    mini_window->setCentralWidget(central);
    auto* left_dock = new QDockWidget(QStringLiteral("左侧停靠区"), mini_window);
    auto* left_title = new QLabel(QStringLiteral("左侧停靠区"), left_dock);
    left_title->setObjectName(QStringLiteral("stylesheet-note"));
    left_dock->setTitleBarWidget(left_title);
    auto* left_content = new QLabel(QStringLiteral("拖拽右侧分隔条调整宽度"), left_dock);
    left_content->setAlignment(Qt::AlignCenter);
    left_dock->setWidget(left_content);
    mini_window->addDockWidget(Qt::LeftDockWidgetArea, left_dock);
    auto* right_dock = new QDockWidget(QStringLiteral("右侧停靠区"), mini_window);
    auto* right_title = new QLabel(QStringLiteral("右侧停靠区"), right_dock);
    right_title->setObjectName(QStringLiteral("stylesheet-note"));
    right_dock->setTitleBarWidget(right_title);
    auto* right_content = new QLabel(QStringLiteral("悬停分隔条查看高亮"), right_dock);
    right_content->setAlignment(Qt::AlignCenter);
    right_dock->setWidget(right_content);
    mini_window->addDockWidget(Qt::RightDockWidgetArea, right_dock);
    window_layout->addWidget(mini_window);
    root->addWidget(window_card);
    root->addStretch(1);
}
