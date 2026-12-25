#include "pages/stylesheet/table_style_page.h"

#include "pages/stylesheet/item_view_editor_delegate.h"
#include "pages/stylesheet/stylesheet_section.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QStandardItemModel>
#include <QTableView>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace {

constexpr int kTableMinHeight = 320;

}  // namespace

TableStylePage::TableStylePage(QWidget* parent) : QWidget(parent) {
    InitUi();
}

void TableStylePage::InitUi() {
    setObjectName(QStringLiteral("table-style-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(16);

    auto* widget_card = MakeStyleSheetCard(
        QStringLiteral("QTableWidget"),
        QStringLiteral("直接填充单元格的表格控件：斑马纹、选中态、网格线与表头沿用底座 itemview.qss；"
                       "双击单元格可进入编辑态。"),
        this);
    table_widget_ = new QTableWidget(0, 4, widget_card);
    table_widget_->setObjectName(QStringLiteral("stylesheet-table-widget"));
    table_widget_->setHorizontalHeaderLabels(
        {QStringLiteral("控件"), QStringLiteral("类别"), QStringLiteral("状态"), QStringLiteral("说明")});
    table_widget_->setAlternatingRowColors(true);
    table_widget_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_widget_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_widget_->setMinimumHeight(kTableMinHeight);
    table_widget_->setItemDelegate(new ItemViewEditorDelegate(table_widget_));
    PopulateTableWidget();
    table_widget_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table_widget_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table_widget_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    table_widget_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    widget_card->layout()->addWidget(table_widget_);

    auto* view_card =
        MakeStyleSheetCard(QStringLiteral("QTableView"),
                           QStringLiteral("基于 QStandardItemModel 的表格视图，复用同一套背景、表头与选中态样式；"
                                          "双击单元格可进入编辑态。"),
                           this);
    table_view_ = new QTableView(view_card);
    table_view_->setObjectName(QStringLiteral("stylesheet-table-view"));
    table_view_->setAlternatingRowColors(true);
    table_view_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_view_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_view_->setMinimumHeight(kTableMinHeight);
    table_view_->setItemDelegate(new ItemViewEditorDelegate(table_view_));
    PopulateTableView();
    table_view_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table_view_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table_view_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    view_card->layout()->addWidget(table_view_);

    root->addWidget(widget_card, 1);
    root->addWidget(view_card, 1);
}

void TableStylePage::PopulateTableWidget() {
    struct Row {
        const char* control;
        const char* category;
        const char* state;
        const char* note;
    };
    const Row rows[] = {
        {"Md3Button", "按钮", "可用", "圆角按钮"},        {"Md3LineEdit", "输入框", "可用", "单行输入"},
        {"Md3Switch", "开关", "可选", "布尔切换"},        {"QTreeWidget", "数据展示", "可用", "层级列表"},
        {"QTableWidget", "数据展示", "可用", "表格控件"},
    };
    for (const Row& row : rows) {
        const int index = table_widget_->rowCount();
        table_widget_->insertRow(index);
        table_widget_->setItem(index, 0, new QTableWidgetItem(QString::fromUtf8(row.control)));
        table_widget_->setItem(index, 1, new QTableWidgetItem(QString::fromUtf8(row.category)));
        table_widget_->setItem(index, 2, new QTableWidgetItem(QString::fromUtf8(row.state)));
        table_widget_->setItem(index, 3, new QTableWidgetItem(QString::fromUtf8(row.note)));
    }
    table_widget_->setCurrentCell(0, 0);
}

void TableStylePage::PopulateTableView() {
    auto* model = new QStandardItemModel(this);
    model->setHorizontalHeaderLabels({QStringLiteral("控件"), QStringLiteral("类别"), QStringLiteral("说明")});
    struct Row {
        const char* control;
        const char* category;
        const char* note;
    };
    const Row rows[] = {
        {"QTreeWidget", "数据展示", "层级列表"},          {"QTreeView", "数据展示", "模型树视图"},
        {"QTableWidget", "数据展示", "表格控件"},         {"QTableView", "数据展示", "模型表格"},
        {"QStandardItemModel", "数据模型", "标准项模型"},
    };
    for (const Row& row : rows) {
        model->appendRow({new QStandardItem(QString::fromUtf8(row.control)),
                          new QStandardItem(QString::fromUtf8(row.category)),
                          new QStandardItem(QString::fromUtf8(row.note))});
    }
    table_view_->setModel(model);
    table_view_->setCurrentIndex(model->index(0, 0));
}
