#include "pages/help_doc/docs_sidebar.h"

#include "markdown_outline_widget.h"
#include "widgets/md3_line_edit.h"

#include <QFont>
#include <QHash>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QSignalBlocker>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

namespace {

constexpr int kPathRole = Qt::UserRole;

}  // namespace

DocsSidebar::DocsSidebar(QWidget* parent) : QFrame(parent) {
    setObjectName(QStringLiteral("docsSidebar"));
    InitUi();
    InitSignals();
}

void DocsSidebar::InitUi() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);

    auto* documents_label = new QLabel(QStringLiteral("文档"), this);
    documents_label->setObjectName(QStringLiteral("docsDocumentsLabel"));
    layout->addWidget(documents_label);

    filter_edit_ = new Md3LineEdit(this);
    filter_edit_->setObjectName(QStringLiteral("docsFilterEdit"));
    filter_edit_->setPlaceholderText(QStringLiteral("筛选文档"));
    filter_edit_->setClearButtonEnabled(true);
    filter_edit_->hide();
    layout->addWidget(filter_edit_);

    document_tree_ = new QTreeWidget(this);
    document_tree_->setObjectName(QStringLiteral("docsList"));
    document_tree_->setHeaderHidden(true);
    document_tree_->setRootIsDecorated(true);
    document_tree_->setIndentation(14);
    document_tree_->setUniformRowHeights(true);
    document_tree_->setSelectionMode(QAbstractItemView::SingleSelection);
    document_tree_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    document_tree_->setFrameShape(QFrame::NoFrame);
    layout->addWidget(document_tree_, 2);

    auto* divider = new QFrame(this);
    divider->setObjectName(QStringLiteral("docsSidebarDivider"));
    divider->setFrameShape(QFrame::NoFrame);
    divider->setFixedHeight(1);
    layout->addWidget(divider);

    auto* outline_label = new QLabel(QStringLiteral("大纲"), this);
    outline_label->setObjectName(QStringLiteral("docsOutlineLabel"));
    layout->addWidget(outline_label);

    outline_ = new MarkdownOutlineWidget(this);
    outline_->setObjectName(QStringLiteral("docsOutline"));
    outline_->setMinimumHeight(120);
    layout->addWidget(outline_, 3);
}

void DocsSidebar::InitSignals() {
    connect(filter_edit_, &QLineEdit::textChanged, this, &DocsSidebar::ApplyFilter);

    const auto activate = [this](QTreeWidgetItem* item) {
        if (item == nullptr) {
            return;
        }
        const QString path = item->data(0, kPathRole).toString();
        if (!path.isEmpty()) {
            emit documentActivated(path);
        }
    };
    connect(document_tree_, &QTreeWidget::itemClicked, this,
            [activate](QTreeWidgetItem* item, int) { activate(item); });
    connect(document_tree_, &QTreeWidget::itemActivated, this,
            [activate](QTreeWidgetItem* item, int) { activate(item); });
    connect(outline_, &MarkdownOutlineWidget::headingActivated, this, &DocsSidebar::headingActivated);
}

void DocsSidebar::SetDocuments(const QVector<DocEntry>& entries) {
    document_tree_->clear();
    filter_edit_->setVisible(entries.size() > 5);

    QHash<QString, QTreeWidgetItem*> categories;
    for (const DocEntry& entry : entries) {
        QTreeWidgetItem* category = categories.value(entry.category);
        if (category == nullptr) {
            category = new QTreeWidgetItem(document_tree_);
            category->setText(0, entry.category);
            category->setFlags(Qt::ItemIsEnabled);
            category->setForeground(0, palette().color(QPalette::PlaceholderText));
            QFont font = category->font(0);
            font.setWeight(QFont::DemiBold);
            category->setFont(0, font);
            category->setExpanded(true);
            categories.insert(entry.category, category);
        }
        auto* item = new QTreeWidgetItem(category);
        item->setText(0, entry.title);
        item->setData(0, kPathRole, entry.absolute_path);
        item->setToolTip(0, entry.relative_path);
    }
}

void DocsSidebar::SetCurrentDocument(const QString& absolute_path) {
    if (absolute_path.isEmpty()) {
        return;
    }
    for (int i = 0; i < document_tree_->topLevelItemCount(); ++i) {
        QTreeWidgetItem* category = document_tree_->topLevelItem(i);
        for (int j = 0; j < category->childCount(); ++j) {
            QTreeWidgetItem* item = category->child(j);
            if (item->data(0, kPathRole).toString() != absolute_path) {
                continue;
            }
            const QSignalBlocker blocker(document_tree_);
            category->setExpanded(true);
            document_tree_->setCurrentItem(item);
            document_tree_->scrollToItem(item);
            return;
        }
    }
}

void DocsSidebar::SetOutline(const QVector<MarkdownHeading>& headings) {
    outline_->SetHeadings(headings);
}

void DocsSidebar::SetCurrentAnchor(const QString& anchor) {
    outline_->SetCurrentAnchor(anchor);
}

void DocsSidebar::ApplyFilter(const QString& text) {
    const QString query = text.trimmed();
    for (int i = 0; i < document_tree_->topLevelItemCount(); ++i) {
        QTreeWidgetItem* category = document_tree_->topLevelItem(i);
        int visible_children = 0;
        for (int j = 0; j < category->childCount(); ++j) {
            QTreeWidgetItem* item = category->child(j);
            const bool matches = query.isEmpty() || item->text(0).contains(query, Qt::CaseInsensitive) ||
                                 item->data(0, kPathRole).toString().contains(query, Qt::CaseInsensitive);
            item->setHidden(!matches);
            if (matches) {
                ++visible_children;
            }
        }
        category->setHidden(query.isEmpty() ? false : visible_children == 0);
    }
}
