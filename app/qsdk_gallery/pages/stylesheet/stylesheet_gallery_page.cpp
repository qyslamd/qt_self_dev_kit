#include "pages/stylesheet/stylesheet_gallery_page.h"

#include "pages/stylesheet/button_style_page.h"
#include "pages/stylesheet/check_style_page.h"
#include "pages/stylesheet/container_style_page.h"
#include "pages/stylesheet/input_style_page.h"
#include "pages/stylesheet/label_style_page.h"
#include "pages/stylesheet/list_style_page.h"
#include "pages/stylesheet/menu_style_page.h"
#include "pages/stylesheet/progress_style_page.h"
#include "pages/stylesheet/scrollbar_style_page.h"
#include "pages/stylesheet/tab_style_page.h"
#include "pages/stylesheet/table_style_page.h"
#include "pages/stylesheet/tree_style_page.h"
#include "pages/stylesheet/widget_style_page.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QItemSelectionModel>
#include <QLabel>
#include <QListView>
#include <QStackedWidget>
#include <QStringListModel>
#include <QVBoxLayout>

namespace {

constexpr int kNavWidth = 180;

}  // namespace

StyleSheetGalleryPage::StyleSheetGalleryPage(QWidget* parent) : QWidget(parent) {
    InitUi();
    InitSignals();
}

void StyleSheetGalleryPage::InitUi() {
    setObjectName(QStringLiteral("stylesheet-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("样式表外观"), this);
    title->setObjectName(QStringLiteral("stylesheet-title"));
    root->addWidget(title);

    auto* desc = new QLabel(QStringLiteral("左侧选择分类，右侧展示 base 目录下全部样式表对应的控件外观。"), this);
    desc->setObjectName(QStringLiteral("stylesheet-desc"));
    desc->setWordWrap(true);
    root->addWidget(desc);

    auto* workspace = new QHBoxLayout();
    workspace->setContentsMargins(0, 0, 0, 0);
    workspace->setSpacing(16);

    auto* nav_panel = new QFrame(this);
    nav_panel->setObjectName(QStringLiteral("stylesheet-nav-panel"));
    nav_panel->setFixedWidth(kNavWidth);
    auto* nav_layout = new QVBoxLayout(nav_panel);
    nav_layout->setContentsMargins(10, 10, 10, 10);
    nav_layout->setSpacing(8);

    auto* nav_title = new QLabel(QStringLiteral("控件分类"), nav_panel);
    nav_title->setObjectName(QStringLiteral("stylesheet-nav-title"));
    nav_layout->addWidget(nav_title);

    nav_list_ = new QListView(nav_panel);
    nav_list_->setObjectName(QStringLiteral("stylesheet-nav-list"));
    nav_list_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    nav_list_->setSelectionMode(QAbstractItemView::SingleSelection);
    nav_list_->setUniformItemSizes(true);
    nav_model_ = new QStringListModel(
        {QStringLiteral("树控件"), QStringLiteral("表格"), QStringLiteral("列表"), QStringLiteral("按钮"),
         QStringLiteral("勾选"), QStringLiteral("输入"), QStringLiteral("容器"), QStringLiteral("文本"),
         QStringLiteral("菜单与栏"), QStringLiteral("进度与滑块"), QStringLiteral("滚动条"), QStringLiteral("选项卡"),
         QStringLiteral("窗口")},
        nav_list_);
    nav_list_->setModel(nav_model_);
    nav_list_->setCurrentIndex(nav_model_->index(0, 0));
    nav_layout->addWidget(nav_list_, 1);
    workspace->addWidget(nav_panel);

    stack_ = new QStackedWidget(this);
    stack_->setObjectName(QStringLiteral("stylesheet-stack"));
    stack_->addWidget(new TreeStylePage(stack_));
    stack_->addWidget(new TableStylePage(stack_));
    stack_->addWidget(new ListStylePage(stack_));
    stack_->addWidget(new ButtonStylePage(stack_));
    stack_->addWidget(new CheckStylePage(stack_));
    stack_->addWidget(new InputStylePage(stack_));
    stack_->addWidget(new ContainerStylePage(stack_));
    stack_->addWidget(new LabelStylePage(stack_));
    stack_->addWidget(new MenuStylePage(stack_));
    stack_->addWidget(new ProgressStylePage(stack_));
    stack_->addWidget(new ScrollBarStylePage(stack_));
    stack_->addWidget(new TabStylePage(stack_));
    stack_->addWidget(new WidgetStylePage(stack_));
    workspace->addWidget(stack_, 1);
    root->addLayout(workspace, 1);
}

void StyleSheetGalleryPage::InitSignals() {
    connect(nav_list_->selectionModel(), &QItemSelectionModel::currentRowChanged, this,
            [this](const QModelIndex& current, const QModelIndex&) {
                if (current.isValid() && stack_ != nullptr) {
                    stack_->setCurrentIndex(current.row());
                }
            });
}
