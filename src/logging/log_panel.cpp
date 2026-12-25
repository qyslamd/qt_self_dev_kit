#include "logging/log_panel.h"

#include <algorithm>

#include <QAbstractListModel>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDesktopServices>
#include <QEvent>
#include <QFont>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QPainter>
#include <QPalette>
#include <QRegularExpression>
#include <QSet>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

#include "logging/log_store.h"
#include "logging/logger.h"
#include "theme/theme_style.h"
#include "widgets/md3_button.h"
#include "widgets/md3_combobox.h"
#include "widgets/md3_line_edit.h"

namespace {

// 与 spdlog::level::level_enum 对齐（trace=0, debug=1, info=2, warn=3, err=4, critical=5）
constexpr int kLevelDebug = 1;
constexpr int kLevelInfo = 2;
constexpr int kLevelWarn = 3;
constexpr int kLevelError = 4;
constexpr int kLevelFatal = 5;
constexpr int kMaxEntries = 5000;

QToolButton* MakeToolButton(const QString& text, const QString& object_name, QWidget* parent,
                            bool checkable = false) {
    auto* button = new QToolButton(parent);
    button->setObjectName(object_name);
    button->setText(text);
    button->setCheckable(checkable);
    button->setAutoRaise(true);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

}  // namespace

class LogListModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Role {
        LevelRole = Qt::UserRole + 1,
        ModuleRole,
        SequenceRole,
    };

    explicit LogListModel(QObject* parent = nullptr) : QAbstractListModel(parent) {
        for (int level = kLevelDebug; level <= kLevelFatal; ++level) {
            enabled_levels_.insert(level);
        }
    }

    int rowCount(const QModelIndex& parent = QModelIndex()) const override {
        return parent.isValid() ? 0 : visible_.size();
    }

    QVariant data(const QModelIndex& index, int role) const override {
        if (!index.isValid() || index.row() < 0 || index.row() >= visible_.size()) {
            return QVariant();
        }
        const LogEntry& entry = visible_.at(index.row());
        switch (role) {
            case Qt::DisplayRole:
            case Qt::ToolTipRole:
                return entry.text;
            case LevelRole:
                return entry.level;
            case ModuleRole:
                return entry.module;
            case SequenceRole:
                return entry.sequence;
            default:
                return QVariant();
        }
    }

    void Reset(QList<LogEntry> entries) {
        beginResetModel();
        all_ = std::move(entries);
        while (all_.size() > kMaxEntries) {
            all_.removeFirst();
        }
        RebuildVisible();
        endResetModel();
    }

    void Append(const LogEntry& entry) {
        all_.append(entry);
        while (all_.size() > kMaxEntries) {
            all_.removeFirst();
        }
        if (!Matches(entry)) {
            return;
        }
        const int row = visible_.size();
        beginInsertRows(QModelIndex(), row, row);
        visible_.append(entry);
        endInsertRows();
        while (visible_.size() > kMaxEntries) {
            beginRemoveRows(QModelIndex(), 0, 0);
            visible_.removeFirst();
            endRemoveRows();
        }
    }

    void Clear() {
        beginResetModel();
        all_.clear();
        visible_.clear();
        endResetModel();
    }

    void SetFilter(const QSet<int>& enabled_levels, const QString& module, const QString& text,
                   bool use_regex, bool case_sensitive) {
        beginResetModel();
        enabled_levels_ = enabled_levels;
        module_filter_ = module;
        text_filter_ = text;
        use_regex_ = use_regex;
        case_sensitive_ = case_sensitive;
        regex_valid_ = true;
        if (use_regex_ && !text_filter_.isEmpty()) {
            QRegularExpression::PatternOptions options;
            if (!case_sensitive_) {
                options |= QRegularExpression::CaseInsensitiveOption;
            }
            compiled_regex_ = QRegularExpression(text_filter_, options);
            regex_valid_ = compiled_regex_.isValid();
        } else {
            compiled_regex_ = QRegularExpression();
        }
        RebuildVisible();
        endResetModel();
    }

    QStringList Modules() const {
        QSet<QString> unique;
        for (const LogEntry& entry : all_) {
            if (!entry.module.isEmpty()) {
                unique.insert(entry.module);
            }
        }
        QStringList out = unique.values();
        out.sort(Qt::CaseInsensitive);
        return out;
    }

private:
    bool Matches(const LogEntry& entry) const {
        if (!enabled_levels_.contains(entry.level)) {
            return false;
        }
        if (!module_filter_.isEmpty() && entry.module != module_filter_) {
            return false;
        }
        if (text_filter_.isEmpty()) {
            return true;
        }
        if (use_regex_) {
            if (!regex_valid_) {
                return true;  // 非法正则退化为文本不限
            }
            return compiled_regex_.match(entry.text).hasMatch();
        }
        return entry.text.contains(text_filter_,
                                   case_sensitive_ ? Qt::CaseSensitive : Qt::CaseInsensitive);
    }

    void RebuildVisible() {
        visible_.clear();
        visible_.reserve(all_.size());
        for (const LogEntry& entry : all_) {
            if (Matches(entry)) {
                visible_.append(entry);
            }
        }
        while (visible_.size() > kMaxEntries) {
            visible_.removeFirst();
        }
    }

    QList<LogEntry> all_;
    QList<LogEntry> visible_;
    QSet<int> enabled_levels_;
    QString module_filter_;
    QString text_filter_;
    bool use_regex_ = false;
    bool case_sensitive_ = false;
    bool regex_valid_ = true;
    QRegularExpression compiled_regex_;
};

class LogItemDelegate : public QStyledItemDelegate {
public:
    explicit LogItemDelegate(QObject* parent = nullptr) : QStyledItemDelegate(parent) {}

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);
        const QString text = opt.text;
        const int level = index.data(LogListModel::LevelRole).toInt();
        opt.text.clear();

        QStyle* style = opt.widget != nullptr ? opt.widget->style() : QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);

        const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
        QColor color = theme.ink;
        bool bold = false;
        switch (level) {
            case kLevelDebug:
                color = theme.ink_muted;
                break;
            case kLevelInfo:
                color = theme.ink;
                break;
            case kLevelWarn:
                color = theme.md3.warning;
                break;
            case kLevelError:
                color = theme.md3.error;
                break;
            case kLevelFatal:
                color = theme.md3.error;
                bold = true;
                break;
            default:
                break;
        }

        painter->save();
        QFont font = opt.font;
        if (bold) {
            font.setBold(true);
        }
        painter->setFont(font);
        painter->setPen(color);
        const QRect text_rect = opt.rect.adjusted(8, 0, -8, 0);
        const QString elided =
            opt.fontMetrics.elidedText(text, Qt::ElideRight, text_rect.width());
        painter->drawText(text_rect, Qt::AlignLeft | Qt::AlignVCenter, elided);
        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override {
        const QFontMetrics metrics(option.font);
        const QString text = index.data(Qt::DisplayRole).toString();
        return QSize(metrics.horizontalAdvance(text) + 20, metrics.height() + 8);
    }
};

LogPanel::LogPanel(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("log-panel"));
    setAttribute(Qt::WA_StyledBackground, true);
    BuildUi();
    if (qApp != nullptr) {
        qApp->installEventFilter(this);
    }
    RefreshLogFont();
    SetStore(Logger::Store());
}

LogPanel::~LogPanel() {
    if (qApp != nullptr) {
        qApp->removeEventFilter(this);
    }
}

bool LogPanel::eventFilter(QObject* watched, QEvent* event) {
    if (watched == qApp) {
        if (event->type() == QEvent::ApplicationFontChange || event->type() == QEvent::StyleChange) {
            RefreshLogFont();
        } else if (event->type() == QEvent::ApplicationPaletteChange ||
                   event->type() == QEvent::PaletteChange) {
            if (list_view_ != nullptr) {
                list_view_->viewport()->update();
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void LogPanel::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event != nullptr && event->type() == QEvent::FontChange) {
        RefreshLogFont();
    } else if (event != nullptr &&
               (event->type() == QEvent::PaletteChange ||
                event->type() == QEvent::ApplicationPaletteChange)) {
        if (list_view_ != nullptr) {
            list_view_->viewport()->update();
        }
    }
}

void LogPanel::RefreshLogFont() {
    if (list_view_ == nullptr) {
        return;
    }
    // 日志按列对齐：拉丁字符用等宽字体，中文/其他字符回退到当前界面字体链
    QStringList families;
    const QString fixed_family = QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
    if (!fixed_family.isEmpty()) {
        families.append(fixed_family);
    }
    const QStringList ui_families =
        qApp != nullptr ? qApp->property("uiFontFamilies").toStringList() : QStringList();
    for (const QString& family : ui_families) {
        if (!family.isEmpty() && !families.contains(family)) {
            families.append(family);
        }
    }
    if (families.isEmpty()) {
        families.append(QApplication::font().family());
    }

    QFont font = QApplication::font();
#if QT_VERSION >= QT_VERSION_CHECK(5, 13, 0)
    font.setFamilies(families);
#else
    font.setFamily(families.first());
#endif
    font.setStyleHint(QFont::Monospace);
    list_view_->setFont(font);
    list_view_->viewport()->update();
}

void LogPanel::BuildUi() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(4);

    struct LevelDef {
        const char* text;
        const char* tooltip;
        const char* object_name;
        int level;
    };
    const LevelDef levels[] = {
        {"D", "Debug", "log-level-debug", kLevelDebug},
        {"I", "Info", "log-level-info", kLevelInfo},
        {"W", "Warn", "log-level-warn", kLevelWarn},
        {"E", "Error", "log-level-error", kLevelError},
        {"F", "Fatal", "log-level-fatal", kLevelFatal},
    };
    for (const LevelDef& def : levels) {
        auto* button = MakeToolButton(QString::fromLatin1(def.text),
                                      QString::fromLatin1(def.object_name), this, true);
        button->setToolTip(QString::fromLatin1(def.tooltip));
        button->setChecked(true);
        button->setFixedWidth(28);
        connect(button, &QToolButton::clicked, this, [this, button](bool checked) {
            if (!checked) {
                // 至少保留一个级别
                bool any_checked = false;
                for (QToolButton* sibling : findChildren<QToolButton*>()) {
                    if (sibling != button &&
                        sibling->objectName().startsWith(QStringLiteral("log-level-")) &&
                        sibling->isChecked()) {
                        any_checked = true;
                        break;
                    }
                }
                if (!any_checked) {
                    button->setChecked(true);
                    return;
                }
            }
            ApplyFilter();
        });
        toolbar->addWidget(button);
    }

    module_combo_ = new Md3ComboBox(this);
    module_combo_->setObjectName(QStringLiteral("log-module-filter"));
    module_combo_->setMinimumWidth(110);
    module_combo_->addItem(QStringLiteral("全部模块"), QString());
    connect(module_combo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { ApplyFilter(); });
    toolbar->addWidget(module_combo_);

    search_edit_ = new Md3LineEdit(this);
    search_edit_->setObjectName(QStringLiteral("log-search-edit"));
    search_edit_->setPlaceholderText(QStringLiteral("过滤文本"));
    search_edit_->setClearButtonEnabled(true);
    search_edit_->setMinimumWidth(160);
    toolbar->addWidget(search_edit_, 1);

    regex_btn_ = MakeToolButton(QStringLiteral(".*"), QStringLiteral("log-regex-button"), this, true);
    regex_btn_->setToolTip(QStringLiteral("正则过滤"));
    toolbar->addWidget(regex_btn_);

    case_btn_ = MakeToolButton(QStringLiteral("Aa"), QStringLiteral("log-case-button"), this, true);
    case_btn_->setToolTip(QStringLiteral("区分大小写"));
    toolbar->addWidget(case_btn_);

    follow_btn_ = MakeToolButton(QStringLiteral("跟随"), QStringLiteral("log-follow-button"), this, true);
    follow_btn_->setToolTip(QStringLiteral("新日志到达时自动滚到底部"));
    follow_btn_->setChecked(true);
    toolbar->addWidget(follow_btn_);

    auto* copy_btn = new Md3Button(QStringLiteral("复制"), this);
    copy_btn->setObjectName(QStringLiteral("log-copy-button"));
    copy_btn->SetVariant(Md3Button::Variant::Text);
    copy_btn->setFixedHeight(30);
    toolbar->addWidget(copy_btn);
    connect(copy_btn, &QAbstractButton::clicked, this, [this]() { CopyVisible(); });

    auto* clear_btn = new Md3Button(QStringLiteral("清空"), this);
    clear_btn->setObjectName(QStringLiteral("log-clear-button"));
    clear_btn->SetVariant(Md3Button::Variant::Text);
    clear_btn->setFixedHeight(30);
    toolbar->addWidget(clear_btn);
    connect(clear_btn, &QAbstractButton::clicked, this, [this]() {
        if (model_ != nullptr) {
            model_->Clear();
            UpdateCount();
        }
    });

    auto* open_dir_btn = new Md3Button(QStringLiteral("打开目录"), this);
    open_dir_btn->setObjectName(QStringLiteral("log-open-dir-button"));
    open_dir_btn->SetVariant(Md3Button::Variant::Text);
    open_dir_btn->setFixedHeight(30);
    toolbar->addWidget(open_dir_btn);
    connect(open_dir_btn, &QAbstractButton::clicked, this, []() {
        const QString dir = Logger::LogDirectory();
        if (!dir.isEmpty()) {
            QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
        }
    });

    layout->addLayout(toolbar);

    model_ = new LogListModel(this);
    list_view_ = new QListView(this);
    list_view_->setObjectName(QStringLiteral("log-list-view"));
    list_view_->setModel(model_);
    list_view_->setItemDelegate(new LogItemDelegate(list_view_));
    list_view_->setFrameShape(QFrame::NoFrame);
    list_view_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    list_view_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    list_view_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    layout->addWidget(list_view_, 1);

    auto* footer = new QHBoxLayout();
    count_label_ = new QLabel(QStringLiteral("0 条"), this);
    count_label_->setObjectName(QStringLiteral("log-count-label"));
    footer->addWidget(count_label_);
    footer->addStretch(1);
    layout->addLayout(footer);

    filter_timer_ = new QTimer(this);
    filter_timer_->setSingleShot(true);
    filter_timer_->setInterval(250);
    connect(filter_timer_, &QTimer::timeout, this, &LogPanel::ApplyFilter);
    connect(search_edit_, &QLineEdit::textChanged, this, [this](const QString&) {
        filter_timer_->start();
    });
    connect(regex_btn_, &QToolButton::toggled, this, [this](bool) { filter_timer_->start(); });
    connect(case_btn_, &QToolButton::toggled, this, [this](bool) { filter_timer_->start(); });
}

void LogPanel::SetStore(LogStore* store) {
    if (store_ != nullptr) {
        disconnect(store_, nullptr, this, nullptr);
    }
    store_ = store;
    if (store_ == nullptr) {
        if (model_ != nullptr) {
            model_->Reset({});
            UpdateCount();
        }
        return;
    }
    connect(store_, &LogStore::entryAppended, this, &LogPanel::OnEntryAppended,
            Qt::QueuedConnection);
    model_->Reset(store_->Snapshot());
    RebuildModules();
    UpdateCount();
    if (follow_btn_ != nullptr && follow_btn_->isChecked()) {
        list_view_->scrollToBottom();
    }
}

void LogPanel::RebuildModules() {
    if (module_combo_ == nullptr || model_ == nullptr) {
        return;
    }
    const QString current = module_combo_->currentData().toString();
    const QStringList modules = model_->Modules();
    module_combo_->blockSignals(true);
    module_combo_->clear();
    module_combo_->addItem(QStringLiteral("全部模块"), QString());
    for (const QString& module : modules) {
        module_combo_->addItem(module, module);
    }
    const int index = module_combo_->findData(current);
    module_combo_->setCurrentIndex(index < 0 ? 0 : index);
    module_combo_->blockSignals(false);
}

void LogPanel::ApplyFilter() {
    if (model_ == nullptr) {
        return;
    }
    QSet<int> levels;
    const struct {
        int level;
        const char* object_name;
    } definitions[] = {
        {kLevelDebug, "log-level-debug"},
        {kLevelInfo, "log-level-info"},
        {kLevelWarn, "log-level-warn"},
        {kLevelError, "log-level-error"},
        {kLevelFatal, "log-level-fatal"},
    };
    for (const auto& def : definitions) {
        auto* button = findChild<QToolButton*>(QString::fromLatin1(def.object_name));
        if (button != nullptr && button->isChecked()) {
            levels.insert(def.level);
        }
    }
    const QString module = module_combo_ != nullptr ? module_combo_->currentData().toString()
                                                    : QString();
    model_->SetFilter(levels, module, search_edit_ != nullptr ? search_edit_->text() : QString(),
                      regex_btn_ != nullptr && regex_btn_->isChecked(),
                      case_btn_ != nullptr && case_btn_->isChecked());
    UpdateCount();
    if (follow_btn_ != nullptr && follow_btn_->isChecked()) {
        list_view_->scrollToBottom();
    }
}

void LogPanel::UpdateCount() {
    if (count_label_ != nullptr && model_ != nullptr) {
        count_label_->setText(QStringLiteral("%1 条").arg(model_->rowCount()));
    }
}

void LogPanel::OnEntryAppended(int level, const QString& module, const QString& text,
                               quint64 sequence) {
    if (model_ == nullptr) {
        return;
    }
    LogEntry entry;
    entry.level = level;
    entry.module = module;
    entry.text = text;
    entry.sequence = sequence;
    model_->Append(entry);
    if (!module.isEmpty() && module_combo_ != nullptr &&
        module_combo_->findData(module) < 0) {
        module_combo_->blockSignals(true);
        module_combo_->addItem(module, module);
        module_combo_->blockSignals(false);
    }
    UpdateCount();
    if (follow_btn_ != nullptr && follow_btn_->isChecked()) {
        list_view_->scrollToBottom();
    }
}

void LogPanel::CopyVisible() {
    if (model_ == nullptr || list_view_ == nullptr) {
        return;
    }
    QStringList lines;
    const QModelIndexList selected = list_view_->selectionModel()->selectedIndexes();
    if (!selected.isEmpty()) {
        for (const QModelIndex& index : selected) {
            lines.append(index.data(Qt::DisplayRole).toString());
        }
    } else {
        for (int row = 0; row < model_->rowCount(); ++row) {
            lines.append(model_->index(row, 0).data(Qt::DisplayRole).toString());
        }
    }
    if (!lines.isEmpty()) {
        QGuiApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    }
}

#include "log_panel.moc"
