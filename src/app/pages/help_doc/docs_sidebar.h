#ifndef QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_DOCS_SIDEBAR_H_
#define QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_DOCS_SIDEBAR_H_

#include "docs_catalog.h"
#include "markdown_types.h"

#include <QFrame>
#include <QString>
#include <QVector>

class QLineEdit;
class QTreeWidget;
class MarkdownOutlineWidget;

// 文档查看器左栏：文档树（按分类分组）+ 当前文档大纲。
// 只负责展示与发信号，文件加载由 DocsViewerPage 决定。
class DocsSidebar : public QFrame {
    Q_OBJECT

public:
    explicit DocsSidebar(QWidget* parent = nullptr);

    void SetDocuments(const QVector<DocEntry>& entries);
    void SetCurrentDocument(const QString& absolute_path);
    void SetOutline(const QVector<MarkdownHeading>& headings);
    void SetCurrentAnchor(const QString& anchor);

signals:
    void documentActivated(const QString& absolute_path);
    void headingActivated(const QString& anchor);

private:
    void InitUi();
    void InitSignals();
    void ApplyFilter(const QString& text);

    QLineEdit* filter_edit_ = nullptr;
    QTreeWidget* document_tree_ = nullptr;
    MarkdownOutlineWidget* outline_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_DOCS_SIDEBAR_H_
