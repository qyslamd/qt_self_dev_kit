#include "pages/help_doc/docs_viewer_page.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "qt_markdown_view.h"
#include "shared/svg_icon.h"
#include "shared/theme_style.h"
#include "pages/help_doc/docs_sidebar.h"
#include "pages/help_doc/image_lightbox.h"

#include <QAction>
#include <QActionGroup>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPrintDialog>
#include <QPrinter>
#include <QShortcut>
#include <QShowEvent>
#include <QSplitter>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVariant>
#include <QVariantAnimation>

namespace {

constexpr int kAnchorSlackPx = 48;
constexpr int kMessageTimeoutMs = 3000;
constexpr int kStyleDebounceMs = 250;
constexpr int kProgressRefreshMs = 120;
constexpr int kToolbarHeight = 40;
constexpr int kStatusHeight = 24;
constexpr int kToolButtonSize = 28;
constexpr int kToolIconSize = 16;
constexpr int kSidebarWidth = 280;
constexpr int kScrollDurationMs = 220;

QToolButton* CreateToolButton(const QString& object_name, const QString& icon_path, const QString& tooltip,
                              QWidget* parent) {
    auto* button = new QToolButton(parent);
    button->setObjectName(object_name);
    button->setProperty("iconPath", icon_path);
    button->setIcon(MakeSvgIcon(icon_path, theme_style::CurrentThemePalette().ink_muted));
    button->setIconSize(QSize(kToolIconSize, kToolIconSize));
    button->setFixedSize(kToolButtonSize, kToolButtonSize);
    button->setToolTip(tooltip);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QToolButton* CreateTextToolButton(const QString& object_name, const QString& text, const QString& tooltip, int width,
                                  QWidget* parent) {
    auto* button = new QToolButton(parent);
    button->setObjectName(object_name);
    button->setText(text);
    button->setFixedSize(width, kToolButtonSize);
    button->setToolTip(tooltip);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

}  // namespace

DocsProgressLine::DocsProgressLine(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("docsProgressLine"));
    setFixedHeight(2);
}

void DocsProgressLine::SetProgress(qreal progress) {
    progress_ = qBound(0.0, progress, 1.0);
    update();
}

void DocsProgressLine::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    painter.fillRect(rect(), palette.surface_alt);
    if (progress_ <= 0.0) {
        return;
    }
    QRect filled = rect();
    filled.setWidth(qRound(width() * progress_));
    painter.fillRect(filled, palette.accent.accent);
}

DocsViewerPage::DocsViewerPage(QWidget* parent) : QWidget(parent) {
    ConfigManager& config = ConfigManager::instance();
    preferences_.font_size =
        qBound(10, config.get<int>(QString::fromLatin1(kConfigDocsFontSize), kConfigDocsDefaultFontSize), 24);
    preferences_.line_height_percent =
        qBound(120, config.get<int>(QString::fromLatin1(kConfigDocsLineHeight), kConfigDocsDefaultLineHeight), 240);
    const int measure = config.get<int>(QString::fromLatin1(kConfigDocsMeasure), kConfigDocsDefaultMeasure);
    preferences_.measure_px = measure <= 0 ? 0 : qBound(480, measure, 1600);

    InitUi();
    InitSignals();
    LoadCatalog();
}

void DocsViewerPage::InitUi() {
    setObjectName(QStringLiteral("docsViewerPage"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(8);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setChildrenCollapsible(false);

    sidebar_ = new DocsSidebar(splitter);
    sidebar_->setMinimumWidth(220);
    sidebar_->setMaximumWidth(360);
    splitter->addWidget(sidebar_);

    reader_card_ = new QFrame(splitter);
    reader_card_->setObjectName(QStringLiteral("docsReaderCard"));
    reader_card_->installEventFilter(this);
    splitter->addWidget(reader_card_);

    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({kSidebarWidth, 900});
    root->addWidget(splitter, 1);

    auto* reader_layout = new QVBoxLayout(reader_card_);
    reader_layout->setContentsMargins(1, 1, 1, 1);
    reader_layout->setSpacing(0);

    toolbar_ = new QFrame(reader_card_);
    toolbar_->setObjectName(QStringLiteral("docsToolbar"));
    toolbar_->setFixedHeight(kToolbarHeight);
    auto* toolbar_layout = new QHBoxLayout(toolbar_);
    toolbar_layout->setContentsMargins(8, 0, 8, 0);
    toolbar_layout->setSpacing(2);

    back_button_ =
        CreateToolButton(QStringLiteral("docsBackButton"), QStringLiteral(":/resources/icons/svg/chevron_left.svg"),
                         QStringLiteral("后退"), toolbar_);
    forward_button_ =
        CreateToolButton(QStringLiteral("docsForwardButton"), QStringLiteral(":/resources/icons/svg/chevron_right.svg"),
                         QStringLiteral("前进"), toolbar_);
    breadcrumb_ = new QLabel(toolbar_);
    breadcrumb_->setObjectName(QStringLiteral("docsBreadcrumb"));
    breadcrumb_->setMinimumWidth(0);
    breadcrumb_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    find_button_ =
        CreateToolButton(QStringLiteral("docsFindButton"), QStringLiteral(":/resources/icons/svg/search.svg"),
                         QStringLiteral("在文档中查找 (Ctrl+F)"), toolbar_);
    appearance_button_ = CreateTextToolButton(QStringLiteral("docsAppearanceButton"), QStringLiteral("Aa"),
                                              QStringLiteral("阅读外观"), 34, toolbar_);
    zoom_out_button_ =
        CreateToolButton(QStringLiteral("docsZoomOutButton"), QStringLiteral(":/resources/icons/svg/zoom_out.svg"),
                         QStringLiteral("缩小"), toolbar_);
    zoom_reset_button_ = CreateTextToolButton(QStringLiteral("docsZoomResetButton"), QStringLiteral("100%"),
                                              QStringLiteral("恢复 100%"), 52, toolbar_);
    zoom_in_button_ =
        CreateToolButton(QStringLiteral("docsZoomInButton"), QStringLiteral(":/resources/icons/svg/zoom_in.svg"),
                         QStringLiteral("放大"), toolbar_);
    export_button_ =
        CreateToolButton(QStringLiteral("docsExportButton"), QStringLiteral(":/resources/icons/svg/export.svg"),
                         QStringLiteral("导出 HTML"), toolbar_);
    print_button_ =
        CreateToolButton(QStringLiteral("docsPrintButton"), QStringLiteral(":/resources/icons/svg/print.svg"),
                         QStringLiteral("打印"), toolbar_);

    toolbar_layout->addWidget(back_button_);
    toolbar_layout->addWidget(forward_button_);
    toolbar_layout->addSpacing(6);
    toolbar_layout->addWidget(breadcrumb_, 1);
    toolbar_layout->addSpacing(8);
    toolbar_layout->addWidget(find_button_);
    toolbar_layout->addWidget(appearance_button_);
    toolbar_layout->addSpacing(8);
    toolbar_layout->addWidget(zoom_out_button_);
    toolbar_layout->addWidget(zoom_reset_button_);
    toolbar_layout->addWidget(zoom_in_button_);
    toolbar_layout->addSpacing(8);
    toolbar_layout->addWidget(export_button_);
    toolbar_layout->addWidget(print_button_);
    reader_layout->addWidget(toolbar_);

    find_bar_ = new QFrame(reader_card_);
    find_bar_->setObjectName(QStringLiteral("docsFindBar"));
    find_bar_->hide();
    auto* find_layout = new QHBoxLayout(find_bar_);
    find_layout->setContentsMargins(8, 4, 8, 4);
    find_layout->setSpacing(6);

    find_edit_ = new QLineEdit(find_bar_);
    find_edit_->setObjectName(QStringLiteral("docsFindEdit"));
    find_edit_->setPlaceholderText(QStringLiteral("在文档中查找"));
    find_edit_->setClearButtonEnabled(true);
    find_edit_->installEventFilter(this);
    find_prev_button_ =
        CreateToolButton(QStringLiteral("docsFindPrevButton"), QStringLiteral(":/resources/icons/svg/chevron_left.svg"),
                         QStringLiteral("上一个 (Shift+Enter)"), find_bar_);
    find_next_button_ = CreateToolButton(QStringLiteral("docsFindNextButton"),
                                         QStringLiteral(":/resources/icons/svg/chevron_right.svg"),
                                         QStringLiteral("下一个 (Enter)"), find_bar_);
    find_close_button_ =
        CreateToolButton(QStringLiteral("docsFindCloseButton"), QStringLiteral(":/resources/icons/svg/close.svg"),
                         QStringLiteral("关闭查找 (Esc)"), find_bar_);

    find_layout->addWidget(find_edit_, 1);
    find_layout->addWidget(find_prev_button_);
    find_layout->addWidget(find_next_button_);
    find_layout->addWidget(find_close_button_);
    reader_layout->addWidget(find_bar_);

    progress_ = new DocsProgressLine(reader_card_);
    progress_->hide();
    reader_layout->addWidget(progress_);

    view_ = new QtMarkdownView(reader_card_);
    view_->setObjectName(QStringLiteral("docsMarkdownView"));
    // 帮助页只保留 F1；阅读器内置的 Ctrl+=/-/0 缩放快捷键不再启用
    for (QShortcut* shortcut : view_->findChildren<QShortcut*>()) {
        shortcut->setEnabled(false);
    }
    ApplyReaderStyles(false);
    reader_layout->addWidget(view_, 1);

    status_bar_ = new QFrame(reader_card_);
    status_bar_->setObjectName(QStringLiteral("docsStatusBar"));
    status_bar_->setFixedHeight(kStatusHeight);
    auto* status_layout = new QHBoxLayout(status_bar_);
    status_layout->setContentsMargins(12, 0, 12, 0);
    status_layout->setSpacing(8);
    status_label_ = new QLabel(status_bar_);
    status_label_->setObjectName(QStringLiteral("docsStatusLabel"));
    stats_label_ = new QLabel(status_bar_);
    stats_label_->setObjectName(QStringLiteral("docsStatsLabel"));
    stats_label_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    status_layout->addWidget(status_label_, 1);
    status_layout->addWidget(stats_label_);
    reader_layout->addWidget(status_bar_);

    back_to_top_ =
        CreateToolButton(QStringLiteral("docsBackToTop"), QStringLiteral(":/resources/icons/svg/arrow_up.svg"),
                         QStringLiteral("回到顶部"), reader_card_);
    back_to_top_->setFixedSize(36, 36);
    back_to_top_->setIconSize(QSize(18, 18));
    back_to_top_->hide();
    back_to_top_->raise();

    style_timer_ = new QTimer(this);
    style_timer_->setSingleShot(true);
    message_timer_ = new QTimer(this);
    message_timer_->setSingleShot(true);
    progress_timer_ = new QTimer(this);
    progress_timer_->setSingleShot(true);
    progress_timer_->setInterval(kProgressRefreshMs);

    scroll_animation_ = new QVariantAnimation(this);
    scroll_animation_->setDuration(kScrollDurationMs);
    scroll_animation_->setEasingCurve(QEasingCurve::OutCubic);

    BuildAppearanceMenu();
    UpdateHistoryButtons();
    UpdateDocumentActions();
    UpdateStatusStats();
}

void DocsViewerPage::InitSignals() {
    connect(sidebar_, &DocsSidebar::documentActivated, this, &DocsViewerPage::onDocumentActivated);
    connect(sidebar_, &DocsSidebar::headingActivated, this, &DocsViewerPage::onHeadingActivated);

    connect(view_, &QtMarkdownView::linkClicked, this, &DocsViewerPage::onLinkClicked);
    connect(view_, &QtMarkdownView::imageClicked, this, &DocsViewerPage::onImageClicked);
    connect(view_, &QtMarkdownView::outlineChanged, this, &DocsViewerPage::onOutlineChanged);
    connect(view_, &QtMarkdownView::viewportScrolled, this, &DocsViewerPage::onViewportScrolled);
    connect(view_, &QtMarkdownView::zoomChanged, this, &DocsViewerPage::onZoomChanged);
    connect(view_, &QtMarkdownView::renderFinished, this, &DocsViewerPage::onRenderFinished);
    connect(view_, &QtMarkdownView::loadFailed, this, &DocsViewerPage::onLoadFailed);

    connect(back_button_, &QToolButton::clicked, this, &DocsViewerPage::onBack);
    connect(forward_button_, &QToolButton::clicked, this, &DocsViewerPage::onForward);
    connect(find_button_, &QToolButton::clicked, this, &DocsViewerPage::onShowFind);
    connect(zoom_out_button_, &QToolButton::clicked, this, &DocsViewerPage::onZoomOut);
    connect(zoom_reset_button_, &QToolButton::clicked, this, &DocsViewerPage::onZoomReset);
    connect(zoom_in_button_, &QToolButton::clicked, this, &DocsViewerPage::onZoomIn);
    connect(export_button_, &QToolButton::clicked, this, &DocsViewerPage::onExportHtml);
    connect(print_button_, &QToolButton::clicked, this, &DocsViewerPage::onPrint);
    connect(find_prev_button_, &QToolButton::clicked, this, &DocsViewerPage::onFindPrevious);
    connect(find_next_button_, &QToolButton::clicked, this, &DocsViewerPage::onFindNext);
    connect(find_close_button_, &QToolButton::clicked, this, &DocsViewerPage::onCloseFind);
    connect(back_to_top_, &QToolButton::clicked, this, &DocsViewerPage::onScrollToTop);

    connect(find_edit_, &QLineEdit::textChanged, this, &DocsViewerPage::onFindTextChanged);

    connect(appearance_button_, &QToolButton::clicked, this, [this]() {
        appearance_menu_->exec(appearance_button_->mapToGlobal(QPoint(0, appearance_button_->height())));
    });
    connect(appearance_menu_, &QMenu::triggered, this, &DocsViewerPage::onAppearanceAction);

    connect(style_timer_, &QTimer::timeout, this, &DocsViewerPage::ApplyReaderPreferences);
    connect(message_timer_, &QTimer::timeout, this, &DocsViewerPage::RestorePathLabel);
    connect(progress_timer_, &QTimer::timeout, this, &DocsViewerPage::UpdateReadingProgress);
    connect(scroll_animation_, &QVariantAnimation::valueChanged, this,
            [this](const QVariant& value) { view_->SetScrollPosition(value.toInt()); });
}

void DocsViewerPage::LoadCatalog() {
    QString docs_root = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("docs"));
    if (!QFileInfo(docs_root).isDir()) {
        docs_root = QDir::current().filePath(QStringLiteral("docs"));
    }
    if (!catalog_.Load(docs_root)) {
        view_->ShowPlaceholder(catalog_.error());
        path_label_ = QStringLiteral("文档目录不可用");
        status_label_->setText(path_label_);
        UpdateDocumentActions();
        return;
    }

    has_documents_ = true;
    sidebar_->SetDocuments(catalog_.entries());
    if (!catalog_.entries().isEmpty()) {
        OpenEntry(catalog_.entries().first(), QString(), true);
    }
}

void DocsViewerPage::OpenEntry(const DocEntry& entry, const QString& anchor, bool push_history) {
    if (entry.absolute_path == current_path_ && view_->has_document() && !view_->is_rendering()) {
        if (!anchor.isEmpty()) {
            view_->ScrollToAnchor(anchor);
            UpdateCurrentHeading();
        }
        return;
    }

    current_path_ = entry.absolute_path;
    path_label_ = entry.relative_path;
    status_label_->setText(path_label_);
    headings_.clear();
    sidebar_->SetOutline(headings_);
    pending_anchor_ = anchor;
    pending_scroll_ = anchor.isEmpty() ? positions_.value(current_path_, -1) : -1;
    if (push_history) {
        history_.Push(current_path_, anchor);
    }
    UpdateHistoryButtons();
    sidebar_->SetCurrentDocument(current_path_);
    SetRendering(true);
    UpdateBreadcrumb(QString());
    if (!view_->LoadFile(current_path_)) {
        SetRendering(false);
        ShowMessage(QStringLiteral("打开失败: %1").arg(entry.relative_path));
    }
}

void DocsViewerPage::NavigateToHistory(const DocsNavigationHistory::Entry& entry) {
    const DocEntry* doc = FindEntry(entry.path);
    if (doc == nullptr) {
        ShowMessage(QStringLiteral("文档不存在: %1").arg(entry.path));
        return;
    }
    if (doc->absolute_path == current_path_ && view_->has_document() && !view_->is_rendering()) {
        if (!entry.anchor.isEmpty()) {
            view_->ScrollToAnchor(entry.anchor);
        }
        UpdateCurrentHeading();
        return;
    }
    OpenEntry(*doc, entry.anchor, false);
}

const DocEntry* DocsViewerPage::FindEntry(const QString& absolute_path) const {
    if (absolute_path.isEmpty()) {
        return nullptr;
    }
    const QString canonical = QFileInfo(absolute_path).canonicalFilePath();
#ifdef Q_OS_WIN
    const Qt::CaseSensitivity kCase = Qt::CaseInsensitive;
#else
    const Qt::CaseSensitivity kCase = Qt::CaseSensitive;
#endif
    for (const DocEntry& entry : catalog_.entries()) {
        if (entry.absolute_path.compare(canonical, kCase) == 0) {
            return &entry;
        }
    }
    return nullptr;
}

bool DocsViewerPage::ResolveDocumentLink(const QUrl& url, QString* path, QString* anchor) const {
    QUrl resolved = url;
    if (url.scheme().isEmpty()) {
        const QUrl base = QUrl::fromLocalFile(QFileInfo(current_path_).absolutePath() + QLatin1Char('/'));
        resolved = base.resolved(url);
    }
    if (!resolved.isLocalFile()) {
        return false;
    }
    const QString candidate = QFileInfo(resolved.toLocalFile()).canonicalFilePath();
    if (candidate.isEmpty() || !catalog_.Contains(candidate)) {
        return false;
    }
    const QString suffix = QFileInfo(candidate).suffix().toLower();
    if (suffix != QLatin1String("md") && suffix != QLatin1String("markdown")) {
        return false;
    }
    *path = candidate;
    *anchor = resolved.fragment();
    return true;
}

QString DocsViewerPage::DocumentTitle(const QString& absolute_path) const {
    const DocEntry* entry = FindEntry(absolute_path);
    if (entry != nullptr) {
        return entry->title;
    }
    if (absolute_path.isEmpty()) {
        return QString();
    }
    return QFileInfo(absolute_path).completeBaseName();
}

QString DocsViewerPage::CurrentHeadingAnchor() const {
    if (headings_.isEmpty()) {
        return QString();
    }
    const int y = view_->ScrollPosition() + kAnchorSlackPx;
    QString first;
    QString current;
    for (const MarkdownHeading& heading : headings_) {
        const std::optional<int> anchor_y = view_->AnchorY(heading.anchor);
        if (!anchor_y.has_value()) {
            continue;
        }
        if (first.isEmpty()) {
            first = heading.anchor;
        }
        if (*anchor_y <= y) {
            current = heading.anchor;
        }
    }
    return current.isEmpty() ? first : current;
}

void DocsViewerPage::UpdateHistoryButtons() {
    back_button_->setEnabled(history_.CanGoBack());
    forward_button_->setEnabled(history_.CanGoForward());
}

void DocsViewerPage::UpdateDocumentActions() {
    const bool has_doc = has_documents_ && view_->has_document() && !rendering_;
    find_button_->setEnabled(has_doc);
    export_button_->setEnabled(has_doc);
    print_button_->setEnabled(has_doc);
    zoom_in_button_->setEnabled(has_doc);
    zoom_out_button_->setEnabled(has_doc);
    zoom_reset_button_->setEnabled(has_doc);
}

void DocsViewerPage::UpdateBreadcrumb(const QString& anchor) {
    const QString title = DocumentTitle(current_path_);
    QString heading;
    for (const MarkdownHeading& item : headings_) {
        if (item.anchor == anchor) {
            heading = item.text;
            break;
        }
    }
    if (heading.isEmpty() || heading == title) {
        breadcrumb_->setText(title);
    } else {
        breadcrumb_->setText(title + QStringLiteral(" / ") + heading);
    }
}

void DocsViewerPage::UpdateCurrentHeading() {
    if (!view_->has_document() || rendering_) {
        return;
    }
    const QString anchor = CurrentHeadingAnchor();
    sidebar_->SetCurrentAnchor(anchor);
    UpdateBreadcrumb(anchor);
}

void DocsViewerPage::UpdateReadingProgress() {
    const bool has_doc = view_->has_document() && !rendering_;
    const int max_scroll = view_->DocumentHeight() - view_->ViewportHeight();
    const bool scrollable = has_doc && max_scroll > 0;

    if (!scrollable) {
        progress_->SetProgress(0.0);
        progress_->hide();
        back_to_top_->hide();
    } else {
        const qreal progress = qBound(0.0, static_cast<qreal>(view_->ScrollPosition()) / max_scroll, 1.0);
        progress_->SetProgress(progress);
        progress_->show();
        back_to_top_->setVisible(view_->ScrollPosition() > view_->ViewportHeight() / 2);
    }
    UpdateStatusStats();
}

void DocsViewerPage::UpdateStatusStats() {
    const int zoom_percent = qRound(view_->zoom() * 100.0);
    if (!view_->has_document()) {
        stats_label_->setText(QStringLiteral("缩放 %1%").arg(zoom_percent));
        return;
    }
    if (rendering_) {
        stats_label_->setText(QStringLiteral("渲染中 · 缩放 %1%").arg(zoom_percent));
        return;
    }
    const int max_scroll = view_->DocumentHeight() - view_->ViewportHeight();
    int percent = 100;
    if (max_scroll > 0) {
        percent = qRound(100.0 * view_->ScrollPosition() / max_scroll);
    }
    percent = qBound(0, percent, 100);
    stats_label_->setText(QStringLiteral("阅读 %1% · 缩放 %2%").arg(percent).arg(zoom_percent));
}

void DocsViewerPage::PositionBackToTop() {
    if (reader_card_ == nullptr || back_to_top_ == nullptr) {
        return;
    }
    const int margin = 16;
    const int bottom = 40;
    back_to_top_->move(reader_card_->width() - back_to_top_->width() - margin,
                       reader_card_->height() - back_to_top_->height() - bottom);
    back_to_top_->raise();
}

void DocsViewerPage::ShowMessage(const QString& text) {
    status_label_->setText(text);
    message_timer_->start(kMessageTimeoutMs);
}

void DocsViewerPage::RestorePathLabel() {
    status_label_->setText(path_label_);
}

void DocsViewerPage::SetRendering(bool rendering) {
    rendering_ = rendering;
    if (rendering_) {
        progress_->hide();
        back_to_top_->hide();
    }
    UpdateDocumentActions();
    UpdateStatusStats();
    if (!rendering_) {
        UpdateReadingProgress();
        UpdateCurrentHeading();
    }
}

void DocsViewerPage::ApplyReaderStyles(bool persist_preferences) {
    if (view_ == nullptr) {
        return;
    }
    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    const MarkdownTheme theme = palette.dark ? MarkdownTheme::Dark : MarkdownTheme::Light;
    for (QToolButton* button : findChildren<QToolButton*>()) {
        const QVariant path = button->property("iconPath");
        if (path.isValid()) {
            button->setIcon(MakeSvgIcon(path.toString(), palette.ink_muted));
        }
    }
    const QString css = DocsReaderStyleSheet(preferences_, palette);
    if (css != applied_css_) {
        pending_anchor_ = CurrentHeadingAnchor();
        applied_css_ = css;
        view_->SetThemeStyleSheet(theme, css);
    }
    view_->SetTheme(theme);
    view_->SetPageBackground(DocsReaderPageBackground(palette));
    if (persist_preferences) {
        ConfigManager& config = ConfigManager::instance();
        config.set(QString::fromLatin1(kConfigDocsFontSize), preferences_.font_size);
        config.set(QString::fromLatin1(kConfigDocsLineHeight), preferences_.line_height_percent);
        config.set(QString::fromLatin1(kConfigDocsMeasure), preferences_.measure_px);
    }
}

void DocsViewerPage::ApplyReaderPreferences() {
    ApplyReaderStyles(true);
}

void DocsViewerPage::BuildAppearanceMenu() {
    appearance_menu_ = new QMenu(this);
    const auto add_group = [this](const QString& title, const QString& kind,
                                  const QVector<QPair<QString, int>>& options, int current) {
        appearance_menu_->addSection(title);
        auto* group = new QActionGroup(appearance_menu_);
        group->setExclusive(true);
        for (const QPair<QString, int>& option : options) {
            QAction* action = appearance_menu_->addAction(option.first);
            action->setCheckable(true);
            action->setChecked(option.second == current);
            QVariantList data;
            data << kind << option.second;
            action->setData(data);
            group->addAction(action);
            appearance_actions_.append(action);
        }
    };

    add_group(QStringLiteral("字号"), QStringLiteral("font"),
              {{QStringLiteral("小 14"), 14},
               {QStringLiteral("标准 15"), 15},
               {QStringLiteral("大 17"), 17},
               {QStringLiteral("特大 19"), 19}},
              preferences_.font_size);
    add_group(
        QStringLiteral("行距"), QStringLiteral("line"),
        {{QStringLiteral("紧凑 1.55"), 155}, {QStringLiteral("标准 1.75"), 175}, {QStringLiteral("宽松 1.95"), 195}},
        preferences_.line_height_percent);
    add_group(QStringLiteral("栏宽"), QStringLiteral("measure"),
              {{QStringLiteral("窄 720"), 720},
               {QStringLiteral("标准 860"), 860},
               {QStringLiteral("宽 1000"), 1000},
               {QStringLiteral("全宽"), 0}},
              preferences_.measure_px);

    appearance_menu_->addSeparator();
    reset_appearance_action_ = appearance_menu_->addAction(QStringLiteral("恢复默认"));
}

void DocsViewerPage::SyncAppearanceActions() {
    for (QAction* action : appearance_actions_) {
        const QVariantList action_data = action->data().toList();
        if (action_data.size() < 2) {
            continue;
        }
        const QString kind = action_data.at(0).toString();
        const int value = action_data.at(1).toInt();
        bool checked = false;
        if (kind == QLatin1String("font")) {
            checked = value == preferences_.font_size;
        } else if (kind == QLatin1String("line")) {
            checked = value == preferences_.line_height_percent;
        } else if (kind == QLatin1String("measure")) {
            checked = value == preferences_.measure_px;
        }
        action->setChecked(checked);
    }
}

void DocsViewerPage::onDocumentActivated(const QString& absolute_path) {
    const DocEntry* entry = FindEntry(absolute_path);
    if (entry == nullptr) {
        ShowMessage(QStringLiteral("文档不存在: %1").arg(absolute_path));
        return;
    }
    OpenEntry(*entry, QString(), true);
}

void DocsViewerPage::onHeadingActivated(const QString& anchor) {
    if (!view_->has_document() || rendering_) {
        return;
    }
    view_->ScrollToAnchor(anchor);
    history_.Push(current_path_, anchor);
    UpdateHistoryButtons();
    UpdateCurrentHeading();
}

void DocsViewerPage::onLinkClicked(const QUrl& url) {
    if (url.scheme().isEmpty() && url.path().isEmpty() && url.hasFragment()) {
        const QString anchor = url.fragment();
        view_->ScrollToAnchor(anchor);
        history_.Push(current_path_, anchor);
        UpdateHistoryButtons();
        return;
    }

    QString path;
    QString anchor;
    if (ResolveDocumentLink(url, &path, &anchor)) {
        const DocEntry* entry = FindEntry(path);
        if (entry == nullptr) {
            ShowMessage(QStringLiteral("文档不存在: %1").arg(path));
            return;
        }
        if (entry->absolute_path == current_path_) {
            if (!anchor.isEmpty()) {
                view_->ScrollToAnchor(anchor);
                history_.Push(current_path_, anchor);
                UpdateHistoryButtons();
            }
            return;
        }
        OpenEntry(*entry, anchor, true);
        return;
    }

    if (url.scheme() == QLatin1String("http") || url.scheme() == QLatin1String("https") ||
        url.scheme() == QLatin1String("mailto") || url.isLocalFile()) {
        QDesktopServices::openUrl(url);
        return;
    }
    ShowMessage(QStringLiteral("忽略链接: %1").arg(url.toString()));
}

void DocsViewerPage::onImageClicked(const QUrl& url) {
    const QPixmap pixmap = view_->ImagePixmap(url);
    if (pixmap.isNull()) {
        ShowMessage(QStringLiteral("图片无法加载"));
        return;
    }
    QString title = QStringLiteral("图片预览");
    const std::optional<MarkdownImageInfo> info = view_->ImageInfo(url);
    if (info.has_value()) {
        title = info->kind == MarkdownImageKind::kFormula ? QStringLiteral("公式预览") : QStringLiteral("Mermaid 预览");
    }
    ImageLightbox lightbox(pixmap, title, this);
    lightbox.exec();
}

void DocsViewerPage::onFindTextChanged(const QString& text) {
    if (text.isEmpty()) {
        view_->ClearSelection();
    }
}

void DocsViewerPage::onFindNext() {
    if (!view_->has_document() || rendering_ || find_edit_->text().isEmpty()) {
        return;
    }
    bool wrapped = false;
    const bool found = view_->FindText(find_edit_->text(), QtMarkdownView::FindNoFlag, &wrapped);
    if (!found) {
        ShowMessage(QStringLiteral("没有找到"));
    } else if (wrapped) {
        ShowMessage(QStringLiteral("已回到开头"));
    }
}

void DocsViewerPage::onFindPrevious() {
    if (!view_->has_document() || rendering_ || find_edit_->text().isEmpty()) {
        return;
    }
    bool wrapped = false;
    const bool found = view_->FindText(find_edit_->text(), QtMarkdownView::FindBackward, &wrapped);
    if (!found) {
        ShowMessage(QStringLiteral("没有找到"));
    } else if (wrapped) {
        ShowMessage(QStringLiteral("已回到末尾"));
    }
}

void DocsViewerPage::onShowFind() {
    if (!isVisible() || !view_->has_document()) {
        return;
    }
    find_bar_->show();
    find_edit_->setFocus();
    find_edit_->selectAll();
}

void DocsViewerPage::onCloseFind() {
    if (!isVisible() || find_bar_ == nullptr || !find_bar_->isVisible()) {
        return;
    }
    find_bar_->hide();
    view_->ClearSelection();
    view_->setFocus();
}

void DocsViewerPage::onZoomIn() {
    view_->ZoomIn();
}

void DocsViewerPage::onZoomOut() {
    view_->ZoomOut();
}

void DocsViewerPage::onZoomReset() {
    view_->ResetZoom();
}

void DocsViewerPage::onZoomChanged(qreal zoom) {
    Q_UNUSED(zoom);
    zoom_reset_button_->setText(QStringLiteral("%1%").arg(qRound(view_->zoom() * 100.0)));
    UpdateStatusStats();
    progress_timer_->start();
}

void DocsViewerPage::onExportHtml() {
    if (!view_->has_document() || rendering_) {
        ShowMessage(QStringLiteral("正在渲染，请稍候"));
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 HTML"), QDir::homePath(),
                                                      QStringLiteral("HTML (*.html)"));
    if (path.isEmpty()) {
        return;
    }
    QString error;
    if (!view_->ExportHtml(path, &error)) {
        QMessageBox::warning(this, QStringLiteral("导出失败"), error);
        return;
    }
    ShowMessage(QStringLiteral("已导出: %1").arg(path));
}

void DocsViewerPage::onPrint() {
    if (!view_->has_document() || rendering_) {
        ShowMessage(QStringLiteral("正在渲染，请稍候"));
        return;
    }
    QPrinter printer(QPrinter::HighResolution);
    QPrintDialog dialog(&printer, this);
    if (dialog.exec() == QDialog::Accepted) {
        view_->Print(&printer);
    }
}

void DocsViewerPage::onBack() {
    const DocsNavigationHistory::Entry* entry = history_.GoBack();
    if (entry == nullptr) {
        return;
    }
    const DocsNavigationHistory::Entry target = *entry;
    UpdateHistoryButtons();
    NavigateToHistory(target);
}

void DocsViewerPage::onForward() {
    const DocsNavigationHistory::Entry* entry = history_.GoForward();
    if (entry == nullptr) {
        return;
    }
    const DocsNavigationHistory::Entry target = *entry;
    UpdateHistoryButtons();
    NavigateToHistory(target);
}

void DocsViewerPage::onRenderFinished(quint64 request_id) {
    Q_UNUSED(request_id);
    SetRendering(false);

    if (!pending_anchor_.isEmpty()) {
        const QString anchor = pending_anchor_;
        pending_anchor_.clear();
        view_->ScrollToAnchor(anchor);
    } else if (pending_scroll_ >= 0) {
        const int scroll = pending_scroll_;
        pending_scroll_ = -1;
        view_->SetScrollPosition(scroll);
    }

    headings_ = view_->outline();
    sidebar_->SetOutline(headings_);
    UpdateCurrentHeading();
    UpdateReadingProgress();
    PositionBackToTop();
}

void DocsViewerPage::onOutlineChanged() {
    headings_ = view_->outline();
    sidebar_->SetOutline(headings_);
    UpdateCurrentHeading();
}

void DocsViewerPage::onViewportScrolled(int y) {
    Q_UNUSED(y);
    if (view_->has_document() && !view_->is_rendering()) {
        positions_.insert(current_path_, view_->ScrollPosition());
    }
    UpdateReadingProgress();
    UpdateCurrentHeading();
}

void DocsViewerPage::onLoadFailed(const QString& path, const QString& reason) {
    Q_UNUSED(path);
    SetRendering(false);
    headings_.clear();
    sidebar_->SetOutline(headings_);
    ShowMessage(QStringLiteral("打开失败: %1").arg(reason));
    UpdateReadingProgress();
    UpdateBreadcrumb(QString());
}

void DocsViewerPage::onScrollToTop() {
    if (!view_->has_document()) {
        return;
    }
    scroll_animation_->stop();
    scroll_animation_->setStartValue(view_->ScrollPosition());
    scroll_animation_->setEndValue(0);
    scroll_animation_->start();
}

void DocsViewerPage::onAppearanceAction(QAction* action) {
    if (action == reset_appearance_action_) {
        preferences_ = DocsReaderPreferences();
    } else {
        const QVariantList action_data = action->data().toList();
        if (action_data.size() < 2) {
            return;
        }
        const QString kind = action_data.at(0).toString();
        const int value = action_data.at(1).toInt();
        if (kind == QLatin1String("font")) {
            preferences_.font_size = value;
        } else if (kind == QLatin1String("line")) {
            preferences_.line_height_percent = value;
        } else if (kind == QLatin1String("measure")) {
            preferences_.measure_px = value;
        }
    }
    SyncAppearanceActions();
    style_timer_->start(kStyleDebounceMs);
}

void DocsViewerPage::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::ApplicationPaletteChange ||
        event->type() == QEvent::StyleChange) {
        QTimer::singleShot(0, this, [this]() { ApplyReaderStyles(false); });
    }
}

void DocsViewerPage::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    PositionBackToTop();
    UpdateReadingProgress();
}

bool DocsViewerPage::eventFilter(QObject* watched, QEvent* event) {
    if (watched == find_edit_ && event->type() == QEvent::KeyPress) {
        auto* key_event = static_cast<QKeyEvent*>(event);
        if (key_event->key() == Qt::Key_Return || key_event->key() == Qt::Key_Enter) {
            if (key_event->modifiers() & Qt::ShiftModifier) {
                onFindPrevious();
            } else {
                onFindNext();
            }
            return true;
        }
    }
    if (watched == reader_card_ && event->type() == QEvent::Resize) {
        PositionBackToTop();
        if (progress_timer_ != nullptr) {
            progress_timer_->start();
        }
    }
    return QWidget::eventFilter(watched, event);
}
