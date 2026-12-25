#include "pages/stylesheet/menu_style_page.h"

#include "pages/stylesheet/stylesheet_section.h"

#include <QAction>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QStatusBar>
#include <QToolBar>
#include <QVBoxLayout>

MenuStylePage::MenuStylePage(QWidget* parent) : QWidget(parent) {
    InitUi();
}

void MenuStylePage::InitUi() {
    setObjectName(QStringLiteral("menu-style-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(16);

    auto* first_row = new QHBoxLayout();
    first_row->setContentsMargins(0, 0, 0, 0);
    first_row->setSpacing(16);

    QWidget* bar_body = nullptr;
    auto* bar_card = MakeStyleSheetSection(
        QStringLiteral("QMenuBar / QMenu"),
        QStringLiteral("菜单栏选中项为圆角浅底；菜单项悬停高亮、禁用项弱化，分隔线使用浅描边。"), this, &bar_body);
    auto* bar_layout = new QVBoxLayout(bar_body);
    bar_layout->setContentsMargins(0, 0, 0, 0);
    bar_layout->setSpacing(10);

    auto* menu_bar = new QMenuBar(bar_body);
    menu_bar->setObjectName(QStringLiteral("stylesheet-menu-bar"));
    auto* file_menu = menu_bar->addMenu(QStringLiteral("文件"));
    file_menu->addAction(QStringLiteral("新建"));
    file_menu->addAction(QStringLiteral("打开"));
    file_menu->addSeparator();
    auto* disabled_action = file_menu->addAction(QStringLiteral("导出（禁用）"));
    disabled_action->setEnabled(false);
    file_menu->addSeparator();
    file_menu->addAction(QStringLiteral("退出"));
    auto* edit_menu = menu_bar->addMenu(QStringLiteral("编辑"));
    edit_menu->addAction(QStringLiteral("撤销"));
    edit_menu->addAction(QStringLiteral("重做"));
    auto* view_menu = menu_bar->addMenu(QStringLiteral("视图"));
    view_menu->addAction(QStringLiteral("显示侧栏"));
    bar_layout->addWidget(menu_bar);

    auto* popup_row = new QHBoxLayout();
    popup_row->setContentsMargins(0, 0, 0, 0);
    popup_row->setSpacing(8);
    auto* popup_button = new QPushButton(QStringLiteral("弹出 QMenu 预览"), bar_body);
    popup_button->setObjectName(QStringLiteral("stylesheet-menu-popup-button"));
    auto* popup_menu = new QMenu(popup_button);
    popup_menu->addAction(QStringLiteral("菜单项一"));
    auto* checked_action = popup_menu->addAction(QStringLiteral("菜单项二（选中）"));
    checked_action->setCheckable(true);
    checked_action->setChecked(true);
    auto* popup_disabled = popup_menu->addAction(QStringLiteral("禁用菜单项"));
    popup_disabled->setEnabled(false);
    popup_menu->addSeparator();
    popup_menu->addAction(QStringLiteral("菜单项三"));
    popup_button->setMenu(popup_menu);
    popup_row->addWidget(popup_button);
    popup_row->addStretch(1);
    bar_layout->addLayout(popup_row);
    bar_layout->addStretch(1);

    QWidget* tool_body = nullptr;
    auto* tool_card = MakeStyleSheetSection(
        QStringLiteral("QToolBar / QStatusBar"),
        QStringLiteral("工具栏按钮透明中性，分隔条为 1px 竖线；状态栏顶部有一条浅描边。"), this, &tool_body);
    auto* tool_layout = new QVBoxLayout(tool_body);
    tool_layout->setContentsMargins(0, 0, 0, 0);
    tool_layout->setSpacing(10);

    auto* tool_bar = new QToolBar(tool_body);
    tool_bar->setObjectName(QStringLiteral("stylesheet-tool-bar"));
    tool_bar->addAction(QStringLiteral("新建"));
    tool_bar->addAction(QStringLiteral("打开"));
    tool_bar->addSeparator();
    tool_bar->addAction(QStringLiteral("保存"));
    tool_layout->addWidget(tool_bar);

    auto* status_bar = new QStatusBar(tool_body);
    status_bar->setObjectName(QStringLiteral("stylesheet-status-bar"));
    status_bar->showMessage(QStringLiteral("状态栏示例：QStatusBar 顶部分隔线"));
    tool_layout->addWidget(status_bar);
    tool_layout->addStretch(1);

    first_row->addWidget(bar_card, 1);
    first_row->addWidget(tool_card, 1);
    root->addLayout(first_row);

    QWidget* tip_body = nullptr;
    auto* tip_card = MakeStyleSheetSection(
        QStringLiteral("QToolTip"),
        QStringLiteral(
            "悬停下方控件查看提示外观；开启自绘提示气泡时由 TooltipBubble 接管，关闭后才回退到 QToolTip 样式。"),
        this, &tip_body);
    auto* tip_layout = new QHBoxLayout(tip_body);
    tip_layout->setContentsMargins(0, 0, 0, 0);
    tip_layout->setSpacing(12);
    auto* tip_label = new QLabel(QStringLiteral("悬停查看 QToolTip 样式"), tip_body);
    tip_label->setToolTip(QStringLiteral("QToolTip 提示文本：主题底色、描边、圆角与内边距"));
    auto* tip_button = new QPushButton(QStringLiteral("按钮上的 ToolTip"), tip_body);
    tip_button->setToolTip(QStringLiteral("QToolTip 也可以挂在按钮上"));
    tip_layout->addWidget(tip_label);
    tip_layout->addWidget(tip_button);
    tip_layout->addStretch(1);
    root->addWidget(tip_card);
    root->addStretch(1);
}
