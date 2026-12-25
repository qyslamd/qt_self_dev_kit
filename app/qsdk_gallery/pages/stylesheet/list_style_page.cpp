#include "pages/stylesheet/list_style_page.h"

#include "pages/stylesheet/item_view_editor_delegate.h"
#include "pages/stylesheet/stylesheet_section.h"

#include <QHBoxLayout>
#include <QListView>
#include <QListWidget>
#include <QListWidgetItem>
#include <QStandardItemModel>
#include <QVBoxLayout>

ListStylePage::ListStylePage(QWidget* parent) : QWidget(parent) {
    InitUi();
}

void ListStylePage::InitUi() {
    setObjectName(QStringLiteral("list-style-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(16);

    QWidget* view_body = nullptr;
    auto* view_card = MakeStyleSheetSection(
        QStringLiteral("QListView"),
        QStringLiteral("基于 QStandardItemModel 的列表视图：透明感底色、紧凑内边距、斑马纹与选中态沿用 "
                       "QAbstractItemView 与 QListView 规则；双击条目可进入编辑态。"),
        this, &view_body);
    auto* view_layout = new QVBoxLayout(view_body);
    view_layout->setContentsMargins(0, 0, 0, 0);
    auto* view = new QListView(view_body);
    view->setObjectName(QStringLiteral("stylesheet-list-view"));
    view->setAlternatingRowColors(true);
    view->setSelectionMode(QAbstractItemView::SingleSelection);
    view->setUniformItemSizes(true);
    view->setMinimumHeight(300);
    auto* model = new QStandardItemModel(view);
    const QStringList names = {QStringLiteral("引导演示"), QStringLiteral("控件库"),   QStringLiteral("样式表外观"),
                               QStringLiteral("仪表盘"),   QStringLiteral("文档中心"), QStringLiteral("设置")};
    for (const QString& name : names) {
        model->appendRow(new QStandardItem(name));
    }
    view->setModel(model);
    view->setCurrentIndex(model->index(2, 0));
    view->setItemDelegate(new ItemViewEditorDelegate(view));
    view_layout->addWidget(view);

    QWidget* widget_body = nullptr;
    auto* widget_card = MakeStyleSheetSection(
        QStringLiteral("QListWidget"),
        QStringLiteral("直接添加条目的列表控件；同样的项悬停、选中与禁用配色来自 itemview.qss。"), this, &widget_body);
    auto* widget_layout = new QVBoxLayout(widget_body);
    widget_layout->setContentsMargins(0, 0, 0, 0);
    auto* list_widget = new QListWidget(widget_body);
    list_widget->setObjectName(QStringLiteral("stylesheet-list-widget"));
    list_widget->setAlternatingRowColors(true);
    list_widget->setSelectionMode(QAbstractItemView::SingleSelection);
    list_widget->setUniformItemSizes(true);
    list_widget->setMinimumHeight(300);
    list_widget->addItems({QStringLiteral("树控件"), QStringLiteral("表格"), QStringLiteral("列表"),
                           QStringLiteral("按钮"), QStringLiteral("输入"), QStringLiteral("滚动条")});
    for (int i = 0; i < list_widget->count(); ++i) {
        QListWidgetItem* item = list_widget->item(i);
        item->setFlags(item->flags() | Qt::ItemIsEditable);
    }
    list_widget->setCurrentRow(2);
    list_widget->setItemDelegate(new ItemViewEditorDelegate(list_widget));
    widget_layout->addWidget(list_widget);

    root->addWidget(view_card, 1);
    root->addWidget(widget_card, 1);
}
