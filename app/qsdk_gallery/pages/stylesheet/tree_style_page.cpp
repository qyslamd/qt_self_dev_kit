#include "pages/stylesheet/tree_style_page.h"

#include "pages/stylesheet/item_view_editor_delegate.h"
#include "pages/stylesheet/stylesheet_section.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QStandardItemModel>
#include <QTreeView>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

namespace {

constexpr int kTreeMinHeight = 360;

}  // namespace

TreeStylePage::TreeStylePage(QWidget* parent) : QWidget(parent) {
    InitUi();
}

void TreeStylePage::InitUi() {
    setObjectName(QStringLiteral("tree-style-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(16);

    auto* widget_card = MakeStyleSheetCard(
        QStringLiteral("QTreeWidget"),
        QStringLiteral("带表头、层级与勾选框的树形列表，由 QAbstractItemView 规则统一绘制；双击节点可进入编辑态。"),
        this);
    tree_widget_ = new QTreeWidget(widget_card);
    tree_widget_->setObjectName(QStringLiteral("stylesheet-tree-widget"));
    tree_widget_->setColumnCount(2);
    tree_widget_->setHeaderLabels({QStringLiteral("节点"), QStringLiteral("说明")});
    tree_widget_->setAlternatingRowColors(true);
    tree_widget_->setSelectionMode(QAbstractItemView::SingleSelection);
    tree_widget_->setUniformRowHeights(true);
    tree_widget_->setMinimumHeight(kTreeMinHeight);
    tree_widget_->setItemDelegate(new ItemViewEditorDelegate(tree_widget_));
    PopulateTreeWidget();
    tree_widget_->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tree_widget_->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    widget_card->layout()->addWidget(tree_widget_);

    auto* view_card = MakeStyleSheetCard(
        QStringLiteral("QTreeView"),
        QStringLiteral("基于 QStandardItemModel 的树视图，复用同一套背景、选中态与表头样式；双击节点可进入编辑态。"),
        this);
    tree_view_ = new QTreeView(view_card);
    tree_view_->setObjectName(QStringLiteral("stylesheet-tree-view"));
    tree_view_->setAlternatingRowColors(true);
    tree_view_->setSelectionMode(QAbstractItemView::SingleSelection);
    tree_view_->setUniformRowHeights(true);
    tree_view_->setMinimumHeight(kTreeMinHeight);
    tree_view_->setItemDelegate(new ItemViewEditorDelegate(tree_view_));
    PopulateTreeView();
    tree_view_->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tree_view_->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    view_card->layout()->addWidget(tree_view_);

    root->addWidget(widget_card, 1);
    root->addWidget(view_card, 1);
}

void TreeStylePage::PopulateTreeWidget() {
    auto* controls = new QTreeWidgetItem(tree_widget_, {QStringLiteral("界面控件"), QStringLiteral("基础交互")});
    auto* button = new QTreeWidgetItem(controls, {QStringLiteral("按钮"), QStringLiteral("Md3Button")});
    button->setCheckState(0, Qt::Checked);
    auto* edit = new QTreeWidgetItem(controls, {QStringLiteral("输入框"), QStringLiteral("Md3LineEdit")});
    auto* tree = new QTreeWidgetItem(controls, {QStringLiteral("树控件"), QStringLiteral("QTreeWidget / QTreeView")});
    tree->setCheckState(0, Qt::Checked);

    auto* data = new QTreeWidgetItem(tree_widget_, {QStringLiteral("数据展示"), QStringLiteral("列表与表格")});
    auto* table = new QTreeWidgetItem(data, {QStringLiteral("表格"), QStringLiteral("QTableWidget")});
    table->setCheckState(0, Qt::Checked);
    auto* list = new QTreeWidgetItem(data, {QStringLiteral("列表"), QStringLiteral("QListWidget")});

    auto* feedback = new QTreeWidgetItem(tree_widget_, {QStringLiteral("反馈提示"), QStringLiteral("弹层与通知")});
    new QTreeWidgetItem(feedback, {QStringLiteral("Toast"), QStringLiteral("轻提示")});
    new QTreeWidgetItem(feedback, {QStringLiteral("Banner"), QStringLiteral("状态横幅")});

    controls->setExpanded(true);
    data->setExpanded(true);
    feedback->setExpanded(true);
    for (QTreeWidgetItemIterator it(tree_widget_); *it != nullptr; ++it) {
        (*it)->setFlags((*it)->flags() | Qt::ItemIsEditable);
    }
    tree_widget_->setCurrentItem(button);
}

void TreeStylePage::PopulateTreeView() {
    auto* model = new QStandardItemModel(this);
    model->setHorizontalHeaderLabels({QStringLiteral("名称"), QStringLiteral("说明")});

    auto* controls_name = new QStandardItem(QStringLiteral("界面控件"));
    controls_name->setCheckable(true);
    controls_name->setCheckState(Qt::Checked);
    auto* controls_desc = new QStandardItem(QStringLiteral("基础交互"));
    controls_name->appendRow(
        {new QStandardItem(QStringLiteral("按钮")), new QStandardItem(QStringLiteral("Md3Button"))});
    auto* edit_name = new QStandardItem(QStringLiteral("输入框"));
    edit_name->setCheckable(true);
    edit_name->setCheckState(Qt::Checked);
    controls_name->appendRow({edit_name, new QStandardItem(QStringLiteral("Md3LineEdit"))});
    auto* tree_name = new QStandardItem(QStringLiteral("树控件"));
    tree_name->setCheckable(true);
    tree_name->setCheckState(Qt::Checked);
    controls_name->appendRow({tree_name, new QStandardItem(QStringLiteral("QTreeWidget / QTreeView"))});
    model->appendRow({controls_name, controls_desc});

    auto* data_name = new QStandardItem(QStringLiteral("数据展示"));
    data_name->setCheckable(true);
    data_name->setCheckState(Qt::Checked);
    auto* data_desc = new QStandardItem(QStringLiteral("列表与表格"));
    data_name->appendRow(
        {new QStandardItem(QStringLiteral("表格")), new QStandardItem(QStringLiteral("QTableWidget"))});
    data_name->appendRow({new QStandardItem(QStringLiteral("列表")), new QStandardItem(QStringLiteral("QListWidget"))});
    model->appendRow({data_name, data_desc});

    auto* feedback_name = new QStandardItem(QStringLiteral("反馈提示"));
    feedback_name->setCheckable(true);
    feedback_name->setCheckState(Qt::Checked);
    auto* feedback_desc = new QStandardItem(QStringLiteral("弹层与通知"));
    feedback_name->appendRow({new QStandardItem(QStringLiteral("Toast")), new QStandardItem(QStringLiteral("轻提示"))});
    feedback_name->appendRow(
        {new QStandardItem(QStringLiteral("Banner")), new QStandardItem(QStringLiteral("状态横幅"))});
    model->appendRow({feedback_name, feedback_desc});

    tree_view_->setModel(model);
    tree_view_->expandAll();
    tree_view_->setCurrentIndex(model->index(0, 0));
}
