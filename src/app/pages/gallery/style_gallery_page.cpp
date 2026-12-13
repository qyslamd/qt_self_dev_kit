#include "style_gallery_page.h"

#include "shared/style_sheet.h"
#include "shell/tabbar_style.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QPalette>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <QTextStream>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <Qsci/qscilexercss.h>
#include <Qsci/qsciscintilla.h>

namespace {

constexpr int kTabColumnWidth = 190;
constexpr int kSourceWidth = 460;

// 一行展示：小标题 + 控件
QWidget* MakeRow(const QString& caption, QLayout* content) {
    auto* row = new QWidget();
    auto* layout = new QVBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);
    auto* label = new QLabel(caption, row);
    label->setObjectName(QStringLiteral("gallery-caption"));
    layout->addWidget(label);
    layout->addLayout(content);
    return row;
}

QHBoxLayout* NewHBox() {
    auto* layout = new QHBoxLayout();
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    return layout;
}

QWidget* BuildButtonPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(18);

    auto* push_row = NewHBox();
    auto* normal = new QPushButton(QStringLiteral("普通按钮"), page);
    auto* disabled = new QPushButton(QStringLiteral("禁用按钮"), page);
    disabled->setEnabled(false);
    auto* checkable = new QPushButton(QStringLiteral("可选中"), page);
    checkable->setCheckable(true);
    checkable->setChecked(true);
    push_row->addWidget(normal);
    push_row->addWidget(disabled);
    push_row->addWidget(checkable);
    push_row->addStretch(1);
    layout->addWidget(MakeRow(QStringLiteral("QPushButton：常态 / 禁用 / 选中"), push_row));

    auto* check_row = NewHBox();
    auto* check = new QCheckBox(QStringLiteral("复选"), page);
    check->setChecked(true);
    auto* check_off = new QCheckBox(QStringLiteral("未选"), page);
    auto* check_disabled = new QCheckBox(QStringLiteral("禁用"), page);
    check_disabled->setEnabled(false);
    auto* radio = new QRadioButton(QStringLiteral("单选"), page);
    radio->setChecked(true);
    check_row->addWidget(check);
    check_row->addWidget(check_off);
    check_row->addWidget(check_disabled);
    check_row->addWidget(radio);
    check_row->addStretch(1);
    layout->addWidget(MakeRow(QStringLiteral("QCheckBox / QRadioButton"), check_row));

    layout->addStretch(1);
    return page;
}

QWidget* BuildInputPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(18);

    auto* line_row = NewHBox();
    auto* line = new QLineEdit(QStringLiteral("已填内容"), page);
    auto* placeholder = new QLineEdit(page);
    placeholder->setPlaceholderText(QStringLiteral("占位提示"));
    auto* line_disabled = new QLineEdit(QStringLiteral("禁用"), page);
    line_disabled->setEnabled(false);
    line_row->addWidget(line);
    line_row->addWidget(placeholder);
    line_row->addWidget(line_disabled);
    line_row->addStretch(1);
    layout->addWidget(MakeRow(QStringLiteral("QLineEdit：内容 / 占位 / 禁用"), line_row));

    auto* combo_row = NewHBox();
    auto* combo = new QComboBox(page);
    combo->addItems({QStringLiteral("第一项"), QStringLiteral("第二项"), QStringLiteral("第三项")});
    auto* spin = new QSpinBox(page);
    spin->setValue(42);
    combo_row->addWidget(combo);
    combo_row->addWidget(spin);
    combo_row->addStretch(1);
    layout->addWidget(MakeRow(QStringLiteral("QComboBox / QSpinBox"), combo_row));

    auto* text = new QTextEdit(page);
    text->setPlainText(QStringLiteral("QTextEdit 的多行文本。"));
    text->setFixedHeight(80);
    auto* text_row = NewHBox();
    text_row->addWidget(text, 1);
    layout->addWidget(MakeRow(QStringLiteral("QTextEdit"), text_row));

    layout->addStretch(1);
    return page;
}

QWidget* BuildItemViewPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(18);

    auto* list = new QListWidget(page);
    for (int i = 1; i <= 4; ++i) {
        list->addItem(QStringLiteral("列表项 %1").arg(i));
    }
    list->setCurrentRow(0);
    list->setFixedHeight(112);
    auto* list_row = NewHBox();
    list_row->addWidget(list, 1);
    layout->addWidget(MakeRow(QStringLiteral("QListWidget"), list_row));

    auto* table = new QTableWidget(2, 3, page);
    table->setHorizontalHeaderLabels({QStringLiteral("列 A"), QStringLiteral("列 B"), QStringLiteral("列 C")});
    for (int r = 0; r < 2; ++r) {
        for (int c = 0; c < 3; ++c) {
            table->setItem(r, c, new QTableWidgetItem(QStringLiteral("%1-%2").arg(r + 1).arg(c + 1)));
        }
    }
    table->horizontalHeader()->setStretchLastSection(true);
    table->setFixedHeight(120);
    auto* table_row = NewHBox();
    table_row->addWidget(table, 1);
    layout->addWidget(MakeRow(QStringLiteral("QTableWidget（含表头）"), table_row));

    auto* tree = new QTreeWidget(page);
    tree->setHeaderLabels({QStringLiteral("节点")});
    auto* root = new QTreeWidgetItem(tree, {QStringLiteral("根节点")});
    new QTreeWidgetItem(root, {QStringLiteral("子节点 1")});
    new QTreeWidgetItem(root, {QStringLiteral("子节点 2")});
    root->setExpanded(true);
    tree->setFixedHeight(110);
    auto* tree_row = NewHBox();
    tree_row->addWidget(tree, 1);
    layout->addWidget(MakeRow(QStringLiteral("QTreeWidget"), tree_row));

    layout->addStretch(1);
    return page;
}

QWidget* BuildScrollbarPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(18);

    auto* text = new QTextEdit(page);
    text->setLineWrapMode(QTextEdit::NoWrap);
    QString content;
    for (int i = 1; i <= 40; ++i) {
        content += QStringLiteral("第 %1 行：滚动条样式在 scrollbar.qss 里，竖向与横向分开配。\n").arg(i);
    }
    content += QStringLiteral("这一行故意写得很长很长，用来逼出横向滚动条：") + QString(120, QLatin1Char('='));
    text->setPlainText(content);
    text->setFixedHeight(180);
    auto* text_row = NewHBox();
    text_row->addWidget(text, 1);
    layout->addWidget(MakeRow(QStringLiteral("QTextEdit：纵向 + 横向滚动条"), text_row));

    auto* slider = new QScrollBar(Qt::Vertical, page);
    slider->setRange(0, 100);
    slider->setValue(40);
    slider->setFixedHeight(120);
    auto* slider_row = NewHBox();
    slider_row->addWidget(slider);
    slider_row->addStretch(1);
    layout->addWidget(MakeRow(QStringLiteral("QScrollBar（单独摆放）"), slider_row));

    layout->addStretch(1);
    return page;
}

QWidget* BuildContainerPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(18);

    auto* group = new QGroupBox(QStringLiteral("QGroupBox"), page);
    auto* group_layout = new QVBoxLayout(group);
    group_layout->addWidget(new QLabel(QStringLiteral("分组框内的内容"), group));
    group->setFixedHeight(90);
    auto* group_row = NewHBox();
    group_row->addWidget(group, 1);
    layout->addWidget(MakeRow(QStringLiteral("QGroupBox"), group_row));

    auto* bordered = new QScrollArea(page);
    bordered->setWidgetResizable(true);
    bordered->setFixedHeight(110);
    auto* inner = new QLabel(QStringLiteral("这是底座样式里的 QScrollArea：带 1px 边框与圆角。\n"
                                            "页面容器那条用 pageScroll 属性关掉了边框，这里保持原样。"),
                             bordered);
    inner->setWordWrap(true);
    inner->setContentsMargins(10, 10, 10, 10);
    bordered->setWidget(inner);
    auto* border_row = NewHBox();
    border_row->addWidget(bordered, 1);
    layout->addWidget(MakeRow(QStringLiteral("QScrollArea（底座样式）"), border_row));

    auto* frame = new QFrame(page);
    frame->setFrameShape(QFrame::HLine);
    auto* frame_row = NewHBox();
    frame_row->addWidget(frame, 1);
    layout->addWidget(MakeRow(QStringLiteral("QFrame（HLine）"), frame_row));

    layout->addStretch(1);
    return page;
}

QWidget* BuildMenuPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(18);

    auto* button = new QPushButton(QStringLiteral("点我弹出菜单"), page);
    auto* menu = new QMenu(button);
    menu->addAction(QStringLiteral("普通菜单项"));
    menu->addAction(QStringLiteral("禁用菜单项"))->setEnabled(false);
    menu->addSeparator();
    menu->addAction(QStringLiteral("带分隔符的第二组"));
    button->setMenu(menu);
    auto* button_row = NewHBox();
    button_row->addWidget(button);
    button_row->addStretch(1);
    layout->addWidget(MakeRow(QStringLiteral("QMenu（按钮下拉）"), button_row));

    auto* bar = new QMenuBar(page);
    auto* file_menu = bar->addMenu(QStringLiteral("文件"));
    file_menu->addAction(QStringLiteral("打开"));
    file_menu->addAction(QStringLiteral("保存"));
    auto* help_menu = bar->addMenu(QStringLiteral("帮助"));
    help_menu->addAction(QStringLiteral("关于"));
    auto* bar_row = NewHBox();
    bar_row->addWidget(bar);
    bar_row->addStretch(1);
    layout->addWidget(MakeRow(QStringLiteral("QMenuBar"), bar_row));

    layout->addStretch(1);
    return page;
}

QWidget* BuildProgressPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(18);

    auto* determinate = new QProgressBar(page);
    determinate->setRange(0, 100);
    determinate->setValue(45);
    auto* row1 = NewHBox();
    row1->addWidget(determinate, 1);
    layout->addWidget(MakeRow(QStringLiteral("QProgressBar：45%"), row1));

    auto* busy = new QProgressBar(page);
    busy->setRange(0, 0);
    auto* row2 = NewHBox();
    row2->addWidget(busy, 1);
    layout->addWidget(MakeRow(QStringLiteral("QProgressBar：不确定态"), row2));

    layout->addStretch(1);
    return page;
}

QWidget* BuildLabelPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(12);

    auto* normal = new QLabel(QStringLiteral("普通文本：QLabel 的默认颜色"), page);
    auto* disabled = new QLabel(QStringLiteral("禁用文本：QLabel:disabled"), page);
    disabled->setEnabled(false);
    auto* hint = new QLabel(QStringLiteral("提示文本：role=hint"), page);
    hint->setProperty("role", "hint");
    auto* error = new QLabel(QStringLiteral("错误文本：role=error"), page);
    error->setProperty("role", "error");
    auto* caption = new QLabel(QStringLiteral("说明：底座 label.qss 用 role 动态属性区分语义色"), page);
    caption->setObjectName(QStringLiteral("gallery-caption"));

    auto* row = NewHBox();
    auto* column = new QVBoxLayout();
    column->setSpacing(8);
    column->addWidget(normal);
    column->addWidget(disabled);
    column->addWidget(hint);
    column->addWidget(error);
    column->addWidget(caption);
    row->addLayout(column);
    row->addStretch(1);
    layout->addWidget(MakeRow(QStringLiteral("QLabel 的几种语义"), row));

    layout->addStretch(1);
    return page;
}

QWidget* BuildTabPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(18);

    auto* tabs = new QTabWidget(page);
    auto* first = new QLabel(QStringLiteral("第一个页签的内容"), tabs);
    first->setAlignment(Qt::AlignCenter);
    auto* second = new QLabel(QStringLiteral("第二个页签的内容"), tabs);
    second->setAlignment(Qt::AlignCenter);
    tabs->addTab(first, QStringLiteral("页签一"));
    tabs->addTab(second, QStringLiteral("页签二"));
    tabs->setFixedHeight(160);
    auto* row = NewHBox();
    row->addWidget(tabs, 1);
    layout->addWidget(MakeRow(QStringLiteral("QTabWidget（底座 tab.qss）"), row));

    layout->addStretch(1);
    return page;
}

// 每个分页自己套滚动区：页面本身固定大小，内容长了在内部滚，
// 不去和外面那层"页面滚动容器"抢
QWidget* WrapScroll(QWidget* page) {
    auto* scroll = new QScrollArea();
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setProperty("pageScroll", true);
    scroll->setBackgroundRole(QPalette::NoRole);
    scroll->viewport()->setAutoFillBackground(false);
    scroll->setWidget(page);
    return scroll;
}

}  // namespace

StyleGalleryPage::StyleGalleryPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("style-gallery-page"));

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    tabs_ = new QTabBar(this);
    tabs_->setObjectName(QStringLiteral("gallery-tabs"));
    tabs_->setShape(QTabBar::RoundedWest);
    tabs_->setDrawBase(false);
    tabs_->setExpanding(false);
    tabs_->setMovable(false);
    tabs_->setUsesScrollButtons(false);
    // 页内这条固定用 Firefox 外观：整块圆角、彼此留白
    tabs_->setStyle(CreateTabBarStyle(CreateFirefoxTabAppearance(), tabs_));
    tabs_->setFixedWidth(kTabColumnWidth);
    tabs_->setAutoFillBackground(true);
    ApplyTabPalette();
    root->addWidget(tabs_);

    stack_ = new QStackedWidget(this);
    stack_->setObjectName(QStringLiteral("gallery-stack"));
    root->addWidget(stack_, 1);

    auto* source_panel = new QWidget(this);
    source_panel->setObjectName(QStringLiteral("gallery-source-panel"));
    source_panel->setFixedWidth(kSourceWidth);
    auto* source_layout = new QVBoxLayout(source_panel);
    source_layout->setContentsMargins(12, 12, 12, 12);
    source_layout->setSpacing(8);
    source_title_ = new QLabel(source_panel);
    source_title_->setObjectName(QStringLiteral("gallery-source-title"));
    source_layout->addWidget(source_title_);

    source_ = new QsciScintilla(source_panel);
    source_->setObjectName(QStringLiteral("gallery-source"));
    source_->setReadOnly(true);
    source_->setUtf8(true);
    source_->setMarginType(0, QsciScintilla::NumberMargin);
    source_->setMarginWidth(0, QStringLiteral("0000"));
    source_->setWrapMode(QsciScintilla::WrapWord);
    auto* lexer = new QsciLexerCSS(source_);
    source_->setLexer(lexer);
    source_layout->addWidget(source_, 1);
    root->addWidget(source_panel);

    AddCategory(QStringLiteral("按钮"), QStringLiteral("button.qss"), BuildButtonPage());
    AddCategory(QStringLiteral("输入"), QStringLiteral("input.qss"), BuildInputPage());
    AddCategory(QStringLiteral("视图"), QStringLiteral("itemview.qss"), BuildItemViewPage());
    AddCategory(QStringLiteral("滚动条"), QStringLiteral("scrollbar.qss"), BuildScrollbarPage());
    AddCategory(QStringLiteral("容器"), QStringLiteral("container.qss"), BuildContainerPage());
    AddCategory(QStringLiteral("菜单"), QStringLiteral("menu.qss"), BuildMenuPage());
    AddCategory(QStringLiteral("进度"), QStringLiteral("progress.qss"), BuildProgressPage());
    AddCategory(QStringLiteral("文本"), QStringLiteral("label.qss"), BuildLabelPage());
    AddCategory(QStringLiteral("标签页"), QStringLiteral("tab.qss"), BuildTabPage());

    connect(tabs_, &QTabBar::currentChanged, this, &StyleGalleryPage::ShowCategory);
    if (tabs_->count() > 0) {
        ShowCategory(0);
    }
}

void StyleGalleryPage::AddCategory(const QString& title, const QString& qss_file, QWidget* page) {
    tabs_->addTab(title);
    stack_->addWidget(WrapScroll(page));
    categories_.append(Category{title, qss_file, page});
}

void StyleGalleryPage::ApplyTabPalette() {
    if (tabs_ == nullptr) {
        return;
    }
    // 页内标签条不跟品牌色走，用中性的"轨道 + 卡片"配色。
    // TabBarStyle 取的就是这四个角色：Window 是轨道底，Base 是选中块，
    // AlternateBase 是悬停块，Text/HighlightedText 是文字。
    const bool dark = IsDarkTheme();
    QPalette palette = tabs_->palette();
    palette.setColor(QPalette::Window, dark ? QColor(0x20, 0x20, 0x23) : QColor(0xF5, 0xF6, 0xF8));
    palette.setColor(QPalette::Base, dark ? QColor(0x2C, 0x2C, 0x30) : QColor(0xFF, 0xFF, 0xFF));
    palette.setColor(QPalette::AlternateBase, dark ? QColor(0x33, 0x33, 0x38) : QColor(0xEC, 0xEE, 0xF1));
    palette.setColor(QPalette::Text, dark ? QColor(0x9A, 0xA3, 0xAD) : QColor(0x6B, 0x72, 0x80));
    palette.setColor(QPalette::HighlightedText, dark ? QColor(0xE6, 0xED, 0xF3) : QColor(0x1F, 0x29, 0x33));
    palette.setColor(QPalette::Mid, dark ? QColor(0x3A, 0x3A, 0x3E) : QColor(0xE5, 0xE7, 0xEB));
    tabs_->setPalette(palette);
}

QString StyleGalleryPage::sourceText() const {
    return source_ != nullptr ? source_->text() : QString();
}

void StyleGalleryPage::ShowCategory(int index) {
    if (index < 0 || index >= categories_.size()) {
        return;
    }
    stack_->setCurrentIndex(index);
    ReloadSource();
}

void StyleGalleryPage::ReloadSource() {
    const int index = tabs_->currentIndex();
    if (index < 0 || index >= categories_.size() || source_ == nullptr) {
        return;
    }
    const Category& category = categories_.at(index);
    source_title_->setText(QStringLiteral("qss/%1/%2")
                               .arg(IsDarkTheme() ? QStringLiteral("dark") : QStringLiteral("light"))
                               .arg(category.qss_file));

    // 样式表是运行时从 exe 旁的 qss/ 读的，这里读同一份，改样式不用重编
    const QString path = QDir(QCoreApplication::applicationDirPath())
                             .filePath(QStringLiteral("qss/%1/%2")
                                           .arg(IsDarkTheme() ? QStringLiteral("dark") : QStringLiteral("light"))
                                           .arg(category.qss_file));
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        source_->setText(QStringLiteral("<!-- 读不到 %1 -->").arg(path));
        return;
    }
    source_->setText(QString::fromUtf8(file.readAll()));
}

void StyleGalleryPage::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) {
        ApplyTabPalette();
        ReloadSource();
    }
}
