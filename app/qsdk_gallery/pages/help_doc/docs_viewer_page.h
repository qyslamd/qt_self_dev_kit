#ifndef QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_DOCS_VIEWER_PAGE_H_
#define QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_DOCS_VIEWER_PAGE_H_

#include "docs_catalog.h"
#include "docs_navigation_history.h"
#include "docs_reader_style.h"
#include "markdown_types.h"

#include <QHash>
#include <QString>
#include <QUrl>
#include <QVector>
#include <QWidget>

class QAction;
class QEvent;
class QFrame;
class QLabel;
class QLineEdit;
class QMenu;
class QShowEvent;
class QTimer;
class QVariantAnimation;
class QtMarkdownView;
class Md3Button;
class Md3IconButton;

class DocsSidebar;

// 阅读进度线：2px 强调色，进度由查看器计算。
class DocsProgressLine : public QWidget {
public:
    explicit DocsProgressLine(QWidget* parent = nullptr);

    void SetProgress(qreal progress);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    qreal progress_ = 0.0;
};

// 应用内文档中心：左侧文档树与大纲，右侧阅读卡。
// 文档来自 <app>/docs，按 manifest.json 排序；作为帮助页子页嵌入。
class DocsViewerPage : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString currentDocument READ CurrentDocument)
    Q_PROPERTY(bool rendering READ Rendering)

public:
    explicit DocsViewerPage(QWidget* parent = nullptr);
    QString CurrentDocument() const { return path_label_; }
    bool Rendering() const { return rendering_; }

protected:
    void changeEvent(QEvent* event) override;
    void showEvent(QShowEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onDocumentActivated(const QString& absolute_path);
    void onHeadingActivated(const QString& anchor);
    void onLinkClicked(const QUrl& url);
    void onImageClicked(const QUrl& url);
    void onFindTextChanged(const QString& text);
    void onFindNext();
    void onFindPrevious();
    void onShowFind();
    void onCloseFind();
    void onZoomIn();
    void onZoomOut();
    void onZoomReset();
    void onZoomChanged(qreal zoom);
    void onExportHtml();
    void onPrint();
    void onBack();
    void onForward();
    void onRenderFinished(quint64 request_id);
    void onOutlineChanged();
    void onViewportScrolled(int y);
    void onLoadFailed(const QString& path, const QString& reason);
    void onScrollToTop();
    void onAppearanceAction(QAction* action);

private:
    void InitUi();
    void InitSignals();
    void LoadCatalog();
    void OpenEntry(const DocEntry& entry, const QString& anchor, bool push_history);
    void NavigateToHistory(const DocsNavigationHistory::Entry& entry);
    const DocEntry* FindEntry(const QString& absolute_path) const;
    bool ResolveDocumentLink(const QUrl& url, QString* path, QString* anchor) const;
    QString DocumentTitle(const QString& absolute_path) const;
    QString CurrentHeadingAnchor() const;
    void UpdateHistoryButtons();
    void UpdateDocumentActions();
    void UpdateBreadcrumb(const QString& anchor);
    void UpdateCurrentHeading();
    void UpdateReadingProgress();
    void UpdateStatusStats();
    void PositionBackToTop();
    void ShowMessage(const QString& text);
    void RestorePathLabel();
    void SetRendering(bool rendering);
    void ApplyReaderStyles(bool persist_preferences);
    void ApplyReaderPreferences();
    void BuildAppearanceMenu();
    void SyncAppearanceActions();

    DocsCatalog catalog_;
    DocsSidebar* sidebar_ = nullptr;
    QFrame* reader_card_ = nullptr;
    QFrame* toolbar_ = nullptr;
    QFrame* find_bar_ = nullptr;
    QFrame* status_bar_ = nullptr;
    QtMarkdownView* view_ = nullptr;
    DocsProgressLine* progress_ = nullptr;
    QLabel* breadcrumb_ = nullptr;
    QLabel* status_label_ = nullptr;
    QLabel* stats_label_ = nullptr;
    QLineEdit* find_edit_ = nullptr;
    Md3IconButton* back_button_ = nullptr;
    Md3IconButton* forward_button_ = nullptr;
    Md3IconButton* find_button_ = nullptr;
    Md3Button* appearance_button_ = nullptr;
    Md3IconButton* zoom_out_button_ = nullptr;
    Md3Button* zoom_reset_button_ = nullptr;
    Md3IconButton* zoom_in_button_ = nullptr;
    Md3IconButton* export_button_ = nullptr;
    Md3IconButton* print_button_ = nullptr;
    Md3IconButton* find_prev_button_ = nullptr;
    Md3IconButton* find_next_button_ = nullptr;
    Md3IconButton* find_close_button_ = nullptr;
    Md3IconButton* back_to_top_ = nullptr;
    QMenu* appearance_menu_ = nullptr;
    QAction* reset_appearance_action_ = nullptr;
    QVector<QAction*> appearance_actions_;
    QVariantAnimation* scroll_animation_ = nullptr;
    QTimer* style_timer_ = nullptr;
    QTimer* message_timer_ = nullptr;
    QTimer* progress_timer_ = nullptr;
    QVector<MarkdownHeading> headings_;
    QHash<QString, int> positions_;
    DocsNavigationHistory history_;
    DocsReaderPreferences preferences_;
    QString applied_css_;
    QString current_path_;
    QString pending_anchor_;
    QString path_label_;
    int pending_scroll_ = -1;
    bool has_documents_ = false;
    bool rendering_ = false;
};

#endif  // QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_DOCS_VIEWER_PAGE_H_
