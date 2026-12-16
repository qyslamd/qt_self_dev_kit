#include "style_gallery_page.h"

#include "shared/design_tokens.h"
#include "shared/theme_style.h"
#include "shell/tabbar_style.h"

#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QPair>
#include <QPalette>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QSyntaxHighlighter>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextCharFormat>
#include <QTextDocument>
#include <QTextEdit>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace {

// QSS 语法高亮：注释、选择器、属性名、值、标点各一色。
// 不追求完整 CSS 文法，只覆盖样式墙里会出现的写法
class CssHighlighter : public QSyntaxHighlighter {
public:
    explicit CssHighlighter(QTextDocument* document) : QSyntaxHighlighter(document) {}

    void SetColors(const QColor& comment, const QColor& keyword, const QColor& name, const QColor& value,
                   const QColor& punct) {
        comment_ = comment;
        keyword_ = keyword;
        name_ = name;
        value_ = value;
        punct_ = punct;
        rehighlight();
    }

protected:
    void highlightBlock(const QString& text) override {
        // 先找出注释范围（可能跨行），后面的规则跳过这些位置
        QVector<QPair<int, int>> comments;
        bool open_comment = previousBlockState() == 1;
        int cursor = 0;
        if (open_comment) {
            const int end = text.indexOf(QStringLiteral("*/"));
            if (end < 0) {
                comments.append({0, text.length()});
                cursor = text.length();
            } else {
                comments.append({0, end + 2});
                cursor = end + 2;
                open_comment = false;
            }
        }
        while (cursor < text.length()) {
            const int start = text.indexOf(QStringLiteral("/*"), cursor);
            if (start < 0) {
                break;
            }
            const int end = text.indexOf(QStringLiteral("*/"), start + 2);
            if (end < 0) {
                comments.append({start, text.length()});
                open_comment = true;
                break;
            }
            comments.append({start, end + 2});
            cursor = end + 2;
        }
        const auto in_comment = [&comments](int position) {
            for (const auto& range : comments) {
                if (position >= range.first && position < range.second) {
                    return true;
                }
            }
            return false;
        };

        QTextCharFormat comment_format;
        comment_format.setForeground(comment_);
        for (const auto& range : comments) {
            setFormat(range.first, range.second - range.first, comment_format);
        }

        QTextCharFormat keyword_format;
        keyword_format.setForeground(keyword_);
        QTextCharFormat name_format;
        name_format.setForeground(name_);
        QTextCharFormat value_format;
        value_format.setForeground(value_);
        QTextCharFormat punct_format;
        punct_format.setForeground(punct_);

        // 选择器：行首到 '{' 之前
        static const QRegularExpression selector_re(QStringLiteral("^[^\\{\\}/;]+(?=\\{)"));
        const QRegularExpressionMatch selector = selector_re.match(text);
        if (selector.hasMatch() && !in_comment(selector.capturedStart())) {
            setFormat(selector.capturedStart(), selector.capturedLength(), keyword_format);
        }

        // 属性名：行首空白后、冒号前
        static const QRegularExpression property_re(QStringLiteral("^\\s*[-\\w]+(?=\\s*:)"));
        const QRegularExpressionMatch property = property_re.match(text);
        if (property.hasMatch() && !in_comment(property.capturedStart())) {
            setFormat(property.capturedStart(), property.capturedLength(), name_format);
        }

        // 值：冒号后到分号
        static const QRegularExpression value_re(QStringLiteral(":\\s*[^;{}]*;"));
        auto value_it = value_re.globalMatch(text);
        while (value_it.hasNext()) {
            const QRegularExpressionMatch match = value_it.next();
            if (!in_comment(match.capturedStart())) {
                setFormat(match.capturedStart() + 1, match.capturedLength() - 1, value_format);
            }
        }

        // @ 规则
        static const QRegularExpression at_re(QStringLiteral("@[\\w-]+"));
        auto at_it = at_re.globalMatch(text);
        while (at_it.hasNext()) {
            const QRegularExpressionMatch match = at_it.next();
            if (!in_comment(match.capturedStart())) {
                setFormat(match.capturedStart(), match.capturedLength(), keyword_format);
            }
        }

        // 标点最后画，压在选择器和值上面
        static const QRegularExpression punct_re(QStringLiteral("[{}:;,]"));
        auto punct_it = punct_re.globalMatch(text);
        while (punct_it.hasNext()) {
            const QRegularExpressionMatch match = punct_it.next();
            if (!in_comment(match.capturedStart())) {
                setFormat(match.capturedStart(), match.capturedLength(), punct_format);
            }
        }

        setCurrentBlockState(open_comment ? 1 : 0);
    }

private:
    QColor comment_;
    QColor keyword_;
    QColor name_;
    QColor value_;
    QColor punct_;
};

constexpr int kNavWidth = 176;
constexpr int kNavMinWidth = 132;
constexpr int kSourceWidth = 440;
constexpr int kSourceMinWidth = 320;
constexpr int kCaseColumnWidth = 150;

// 一格：控件在上、状态说明在下。样式指南的读法——先看东西，再看它是什么态
QWidget* MakeCase(const QString& caption, QWidget* control) {
    auto* box = new QWidget();
    box->setMinimumWidth(kCaseColumnWidth);
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);
    layout->addWidget(control, 0, Qt::AlignLeft | Qt::AlignVCenter);
    auto* label = new QLabel(caption, box);
    label->setObjectName(QStringLiteral("gallery-case-label"));
    layout->addWidget(label);
    return box;
}

// 宽一格：控件撑满整行
QWidget* MakeWideCase(const QString& caption, QWidget* control) {
    auto* box = new QWidget();
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);
    layout->addWidget(control);
    auto* label = new QLabel(caption, box);
    label->setObjectName(QStringLiteral("gallery-case-label"));
    layout->addWidget(label);
    return box;
}

QGridLayout* MakeCaseGrid() {
    auto* grid = new QGridLayout();
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(28);
    grid->setVerticalSpacing(20);
    return grid;
}

// 一张卡：标题、可选说明、控件区
QFrame* MakeCard(const QString& title, const QString& caption, QLayout* body) {
    auto* card = new QFrame();
    card->setObjectName(QStringLiteral("gallery-card"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 16, 20, 20);
    layout->setSpacing(4);

    auto* title_label = new QLabel(title, card);
    title_label->setObjectName(QStringLiteral("gallery-card-title"));
    layout->addWidget(title_label);
    if (!caption.isEmpty()) {
        auto* caption_label = new QLabel(caption, card);
        caption_label->setObjectName(QStringLiteral("gallery-card-caption"));
        caption_label->setWordWrap(true);
        layout->addWidget(caption_label);
    }
    layout->addSpacing(12);
    layout->addLayout(body);
    return card;
}

void PlaceCases(QGridLayout* grid, const QList<QWidget*>& cases, int per_row) {
    for (int i = 0; i < cases.size(); ++i) {
        grid->addWidget(cases.at(i), i / per_row, i % per_row, Qt::AlignTop);
    }
    grid->setColumnStretch(per_row, 1);
}

// 单张卡片里只有一行宽内容时的通用写法
QFrame* WideCard(const QString& title, const QString& caption, QWidget* content) {
    auto* grid = MakeCaseGrid();
    grid->addWidget(MakeWideCase(caption, content), 0, 0);
    grid->setColumnStretch(1, 1);
    return MakeCard(title, QString(), grid);
}

QWidget* BuildButtonPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 16, 24, 24);
    layout->setSpacing(16);

    auto* push_grid = MakeCaseGrid();
    auto* normal = new QPushButton(QStringLiteral("确定"), page);
    auto* checkable = new QPushButton(QStringLiteral("已选中"), page);
    checkable->setCheckable(true);
    checkable->setChecked(true);
    auto* disabled = new QPushButton(QStringLiteral("确定"), page);
    disabled->setEnabled(false);
    PlaceCases(push_grid,
               {MakeCase(QStringLiteral("常态"), normal), MakeCase(QStringLiteral("选中"), checkable),
                MakeCase(QStringLiteral("禁用"), disabled)},
               3);
    layout->addWidget(MakeCard(QStringLiteral("QPushButton"),
                               QStringLiteral("底色、圆角、按下位移三件事都在 button.qss 里。"), push_grid));

    auto* check_grid = MakeCaseGrid();
    auto* check_on = new QCheckBox(QStringLiteral("已勾选"), page);
    check_on->setChecked(true);
    auto* check_off = new QCheckBox(QStringLiteral("未勾选"), page);
    auto* check_disabled = new QCheckBox(QStringLiteral("已勾选"), page);
    check_disabled->setChecked(true);
    check_disabled->setEnabled(false);
    auto* radio = new QRadioButton(QStringLiteral("单选"), page);
    radio->setChecked(true);
    PlaceCases(check_grid,
               {MakeCase(QStringLiteral("复选 · 选中"), check_on), MakeCase(QStringLiteral("复选 · 未选"), check_off),
                MakeCase(QStringLiteral("复选 · 禁用"), check_disabled), MakeCase(QStringLiteral("单选"), radio)},
               4);
    layout->addWidget(MakeCard(QStringLiteral("QCheckBox / QRadioButton"),
                               QStringLiteral("勾选标记由样式表绘制，禁用态靠降低不透明度。"), check_grid));

    layout->addStretch(1);
    return page;
}

QWidget* BuildInputPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 16, 24, 24);
    layout->setSpacing(16);

    auto* line_grid = MakeCaseGrid();
    auto* line = new QLineEdit(QStringLiteral("已填内容"), page);
    line->setMinimumWidth(180);
    auto* placeholder = new QLineEdit(page);
    placeholder->setPlaceholderText(QStringLiteral("占位提示"));
    placeholder->setMinimumWidth(180);
    auto* line_disabled = new QLineEdit(QStringLiteral("禁用"), page);
    line_disabled->setMinimumWidth(180);
    line_disabled->setEnabled(false);
    PlaceCases(line_grid,
               {MakeCase(QStringLiteral("有内容"), line), MakeCase(QStringLiteral("占位符"), placeholder),
                MakeCase(QStringLiteral("禁用"), line_disabled)},
               3);
    layout->addWidget(
        MakeCard(QStringLiteral("QLineEdit"), QStringLiteral("聚焦时边框换成主色，这条规则在 input.qss。"), line_grid));

    auto* picker_grid = MakeCaseGrid();
    auto* combo = new QComboBox(page);
    combo->addItems({QStringLiteral("第一项"), QStringLiteral("第二项"), QStringLiteral("第三项")});
    combo->setMinimumWidth(140);
    auto* spin = new QSpinBox(page);
    spin->setValue(42);
    spin->setMinimumWidth(110);
    PlaceCases(picker_grid, {MakeCase(QStringLiteral("下拉"), combo), MakeCase(QStringLiteral("数值"), spin)}, 3);
    layout->addWidget(MakeCard(QStringLiteral("QComboBox / QSpinBox"),
                               QStringLiteral("下拉弹层与微调按钮是两套独立规则。"), picker_grid));

    auto* text = new QTextEdit(page);
    text->setPlainText(QStringLiteral("QTextEdit 的多行文本。"));
    text->setFixedHeight(84);
    layout->addWidget(WideCard(QStringLiteral("QTextEdit"), QStringLiteral("多行文本"), text));

    layout->addStretch(1);
    return page;
}

QWidget* BuildItemViewPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 16, 24, 24);
    layout->setSpacing(16);

    auto* list = new QListWidget(page);
    for (int i = 1; i <= 4; ++i) {
        list->addItem(QStringLiteral("列表项 %1").arg(i));
    }
    list->setCurrentRow(0);
    list->setFixedHeight(112);
    layout->addWidget(WideCard(QStringLiteral("QListWidget"), QStringLiteral("选中行用主色底"), list));

    auto* table = new QTableWidget(2, 3, page);
    table->setHorizontalHeaderLabels({QStringLiteral("列 A"), QStringLiteral("列 B"), QStringLiteral("列 C")});
    for (int r = 0; r < 2; ++r) {
        for (int c = 0; c < 3; ++c) {
            table->setItem(r, c, new QTableWidgetItem(QStringLiteral("%1-%2").arg(r + 1).arg(c + 1)));
        }
    }
    table->horizontalHeader()->setStretchLastSection(true);
    table->verticalHeader()->setVisible(false);
    table->setFixedHeight(120);
    layout->addWidget(WideCard(QStringLiteral("QTableWidget"), QStringLiteral("表头单独一套规则"), table));

    auto* tree = new QTreeWidget(page);
    tree->setHeaderLabels({QStringLiteral("节点")});
    auto* root = new QTreeWidgetItem(tree, {QStringLiteral("根节点")});
    new QTreeWidgetItem(root, {QStringLiteral("子节点 1")});
    new QTreeWidgetItem(root, {QStringLiteral("子节点 2")});
    root->setExpanded(true);
    tree->setFixedHeight(110);
    layout->addWidget(WideCard(QStringLiteral("QTreeWidget"), QStringLiteral("展开箭头与缩进由样式表决定"), tree));

    layout->addStretch(1);
    return page;
}

QWidget* BuildScrollbarPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 16, 24, 24);
    layout->setSpacing(16);

    auto* text = new QTextEdit(page);
    text->setLineWrapMode(QTextEdit::NoWrap);
    QString content;
    for (int i = 1; i <= 40; ++i) {
        content += QStringLiteral("第 %1 行：竖向与横向滚动条分开配。\n").arg(i);
    }
    content += QStringLiteral("这一行故意很长，用来逼出横向滚动条：") + QString(120, QLatin1Char('='));
    text->setPlainText(content);
    text->setFixedHeight(176);
    layout->addWidget(
        MakeCard(QStringLiteral("QScrollBar"), QStringLiteral("细条、无箭头、悬停加深，都写在 scrollbar.qss。"), [&]() {
            auto* grid = MakeCaseGrid();
            grid->addWidget(MakeWideCase(QStringLiteral("同时出现纵向与横向滚动条"), text), 0, 0);
            grid->setColumnStretch(1, 1);
            return grid;
        }()));

    auto* slider = new QScrollBar(Qt::Vertical, page);
    slider->setRange(0, 100);
    slider->setValue(40);
    slider->setFixedHeight(120);
    auto* slider_grid = MakeCaseGrid();
    slider_grid->addWidget(MakeCase(QStringLiteral("单独摆放"), slider), 0, 0);
    slider_grid->setColumnStretch(1, 1);
    layout->addWidget(MakeCard(QStringLiteral("拆开看"), QString(), slider_grid));

    layout->addStretch(1);
    return page;
}

QWidget* BuildContainerPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 16, 24, 24);
    layout->setSpacing(16);

    auto* group = new QGroupBox(QStringLiteral("QGroupBox 标题"), page);
    auto* group_layout = new QVBoxLayout(group);
    group_layout->addWidget(new QLabel(QStringLiteral("分组框内的内容"), group));
    group->setFixedHeight(96);
    layout->addWidget(WideCard(QStringLiteral("QGroupBox"), QStringLiteral("标题压在边框上"), group));

    auto* bordered = new QScrollArea(page);
    bordered->setWidgetResizable(true);
    bordered->setFixedHeight(112);
    auto* inner = new QLabel(QStringLiteral("底座里的 QScrollArea：1px 边框 + 圆角。\n"
                                            "页面容器用 pageScroll 属性关掉了这层边框，这里保持原样。"),
                             bordered);
    inner->setWordWrap(true);
    inner->setContentsMargins(12, 12, 12, 12);
    bordered->setWidget(inner);
    layout->addWidget(WideCard(QStringLiteral("QScrollArea"), QStringLiteral("带边框的滚动容器"), bordered));

    auto* frame = new QFrame(page);
    frame->setFrameShape(QFrame::HLine);
    layout->addWidget(WideCard(QStringLiteral("QFrame"), QStringLiteral("HLine 分隔线"), frame));

    layout->addStretch(1);
    return page;
}

QWidget* BuildMenuPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 16, 24, 24);
    layout->setSpacing(16);

    auto* button = new QPushButton(QStringLiteral("点我弹出菜单"), page);
    auto* menu = new QMenu(button);
    menu->addAction(QStringLiteral("普通菜单项"));
    menu->addAction(QStringLiteral("禁用菜单项"))->setEnabled(false);
    menu->addSeparator();
    menu->addAction(QStringLiteral("带分隔符的第二组"));
    button->setMenu(menu);
    auto* menu_grid = MakeCaseGrid();
    menu_grid->addWidget(MakeCase(QStringLiteral("按钮下拉"), button), 0, 0);
    menu_grid->setColumnStretch(1, 1);
    layout->addWidget(
        MakeCard(QStringLiteral("QMenu"), QStringLiteral("弹层的圆角、阴影与项高在 menu.qss。"), menu_grid));

    auto* bar = new QMenuBar(page);
    auto* file_menu = bar->addMenu(QStringLiteral("文件"));
    file_menu->addAction(QStringLiteral("打开"));
    file_menu->addAction(QStringLiteral("保存"));
    auto* help_menu = bar->addMenu(QStringLiteral("帮助"));
    help_menu->addAction(QStringLiteral("关于"));
    layout->addWidget(WideCard(QStringLiteral("QMenuBar"), QStringLiteral("菜单栏"), bar));

    layout->addStretch(1);
    return page;
}

QWidget* BuildProgressPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 16, 24, 24);
    layout->setSpacing(16);

    auto* determinate = new QProgressBar(page);
    determinate->setRange(0, 100);
    determinate->setValue(45);
    layout->addWidget(WideCard(QStringLiteral("QProgressBar"), QStringLiteral("45%：填充色是主色"), determinate));

    auto* busy = new QProgressBar(page);
    busy->setRange(0, 0);
    layout->addWidget(WideCard(QStringLiteral("忙碌态"), QStringLiteral("range 设成 0..0"), busy));

    layout->addStretch(1);
    return page;
}

QWidget* BuildLabelPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 16, 24, 24);
    layout->setSpacing(16);

    auto* grid = MakeCaseGrid();
    auto* normal = new QLabel(QStringLiteral("普通文本"), page);
    auto* disabled = new QLabel(QStringLiteral("禁用文本"), page);
    disabled->setEnabled(false);
    auto* hint = new QLabel(QStringLiteral("提示文本"), page);
    hint->setProperty("role", "hint");
    auto* error = new QLabel(QStringLiteral("错误文本"), page);
    error->setProperty("role", "error");
    PlaceCases(grid,
               {MakeCase(QStringLiteral("默认"), normal), MakeCase(QStringLiteral("禁用"), disabled),
                MakeCase(QStringLiteral("role=hint"), hint), MakeCase(QStringLiteral("role=error"), error)},
               4);
    layout->addWidget(
        MakeCard(QStringLiteral("QLabel"), QStringLiteral("底座用动态属性 role 区分语义色，不用另起类名。"), grid));

    layout->addStretch(1);
    return page;
}

QWidget* BuildTabPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 16, 24, 24);
    layout->setSpacing(16);

    auto* tabs = new QTabWidget(page);
    auto* first = new QLabel(QStringLiteral("第一个页签的内容"), tabs);
    first->setAlignment(Qt::AlignCenter);
    auto* second = new QLabel(QStringLiteral("第二个页签的内容"), tabs);
    second->setAlignment(Qt::AlignCenter);
    tabs->addTab(first, QStringLiteral("页签一"));
    tabs->addTab(second, QStringLiteral("页签二"));
    tabs->setFixedHeight(168);
    layout->addWidget(MakeCard(QStringLiteral("QTabWidget"),
                               QStringLiteral("tab.qss 只管页签条；主窗口那条标签栏是自绘的，不吃这套。"), [&]() {
                                   auto* grid = MakeCaseGrid();
                                   grid->addWidget(
                                       MakeWideCase(QStringLiteral("页签条与内容面板是分开的两段样式"), tabs), 0, 0);
                                   grid->setColumnStretch(1, 1);
                                   return grid;
                               }()));

    layout->addStretch(1);
    return page;
}

// 每个分类页自己套滚动区：页面本身大小固定，内容长了在内部滚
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

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("样式墙"), this);
    title->setObjectName(QStringLiteral("gallery-title"));
    root->addWidget(title);
    auto* desc = new QLabel(QStringLiteral("底座样式表覆盖到的控件，按类别摆在这里；右侧同步显示这一类的 QSS 原文。"
                                           "悬停与按下要靠真实鼠标，页面里只能展示静态态。"),
                            this);
    desc->setObjectName(QStringLiteral("gallery-desc"));
    desc->setWordWrap(true);
    root->addWidget(desc);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setObjectName(QStringLiteral("gallery-splitter"));
    splitter->setChildrenCollapsible(false);
    splitter->setHandleWidth(8);

    auto* nav = new QFrame(splitter);
    nav->setObjectName(QStringLiteral("gallery-nav"));
    auto* nav_layout = new QVBoxLayout(nav);
    // 顶16 与中栏卡片、右栏源码标题的顶内边距一致：三栏首元素顶边对齐。
    // QSS 给 nav 加了 1px 边框，contentsRect 内缩 1，故上边距写 15 抵掉
    nav_layout->setContentsMargins(8, 15, 8, 16);
    nav_layout->setSpacing(0);

    tabs_ = new QTabBar(nav);
    tabs_->setObjectName(QStringLiteral("gallery-tabs"));
    tabs_->setShape(QTabBar::RoundedWest);
    tabs_->setDrawBase(false);
    tabs_->setExpanding(false);
    tabs_->setMovable(false);
    tabs_->setUsesScrollButtons(false);
    // 页内这条固定用 Firefox 外观：整块圆角、彼此留白
    tabs_->setStyle(CreateTabBarStyle(CreateFirefoxTabAppearance(), tabs_));
    tabs_->setAutoFillBackground(false);
    ApplyTabPalette();
    nav_layout->addWidget(tabs_);
    nav_layout->addStretch(1);
    nav->setMinimumWidth(kNavMinWidth);
    nav->setMaximumWidth(240);
    splitter->addWidget(nav);

    stack_ = new QStackedWidget(splitter);
    stack_->setObjectName(QStringLiteral("gallery-stack"));
    splitter->addWidget(stack_);

    auto* source_panel = new QFrame(splitter);
    source_panel->setObjectName(QStringLiteral("gallery-source-panel"));
    auto* source_layout = new QVBoxLayout(source_panel);
    // 顶 15 + 1px QSS 边框 = 16，与导航栏、中栏首元素顶边齐平
    source_layout->setContentsMargins(16, 15, 16, 16);
    source_layout->setSpacing(10);
    source_title_ = new QLabel(source_panel);
    source_title_->setObjectName(QStringLiteral("gallery-source-title"));
    source_layout->addWidget(source_title_);

    source_ = new QTextEdit(source_panel);
    source_->setObjectName(QStringLiteral("gallery-source"));
    source_->setReadOnly(true);
    source_->setAcceptRichText(false);
    QFont source_font = source_->font();
    source_font.setFamily(QStringLiteral("Consolas"));
    source_font.setStyleHint(QFont::Monospace);
    source_font.setPixelSize(design_tokens::kFontCaption);
    source_->setFont(source_font);
    highlighter_ = new CssHighlighter(source_->document());
    source_layout->addWidget(source_, 1);
    source_panel->setMinimumWidth(kSourceMinWidth);
    splitter->addWidget(source_panel);

    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setStretchFactor(2, 0);
    splitter->setSizes({kNavWidth, 620, kSourceWidth});
    root->addWidget(splitter, 1);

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
    // TabBarStyle 取的就是这几列：Window 是轨道底，Base 是选中块，
    // AlternateBase 是悬停块，Text/HighlightedText 是文字。
    const bool dark = theme_style::IsDarkTheme();
    QPalette palette = tabs_->palette();
    palette.setColor(QPalette::Window, dark ? QColor(0x20, 0x20, 0x23) : QColor(0xF5, 0xF6, 0xF8));
    palette.setColor(QPalette::Base, dark ? QColor(0x2C, 0x2C, 0x30) : QColor(0xFF, 0xFF, 0xFF));
    palette.setColor(QPalette::AlternateBase, dark ? QColor(0x33, 0x33, 0x38) : QColor(0xEC, 0xEE, 0xF1));
    palette.setColor(QPalette::Text, dark ? QColor(0x9A, 0xA3, 0xAD) : QColor(0x6B, 0x72, 0x80));
    palette.setColor(QPalette::HighlightedText, dark ? QColor(0xE6, 0xED, 0xF3) : QColor(0x1F, 0x29, 0x33));
    palette.setColor(QPalette::Mid, dark ? QColor(0x3A, 0x3A, 0x3E) : QColor(0xE5, 0xE7, 0xEB));
    tabs_->setPalette(palette);
}

void StyleGalleryPage::ApplySourceTheme() {
    if (highlighter_ == nullptr) {
        return;
    }
    // 纸色和字色由 QSS（@surface / @ink）负责；这里只给语法高亮配两套颜色
    const bool dark = theme_style::IsDarkTheme();
    const QColor comment = dark ? QColor(0x7E, 0xA8, 0x6A) : QColor(0x6A, 0x73, 0x7D);
    const QColor keyword = dark ? QColor(0x6C, 0xA8, 0xE0) : QColor(0x00, 0x5C, 0xC5);
    const QColor value = dark ? QColor(0xD9, 0x9A, 0x7A) : QColor(0xA3, 0x15, 0x15);
    const QColor name = dark ? QColor(0xD6, 0xD6, 0xA8) : QColor(0x79, 0x50, 0x00);
    const QColor punct = dark ? QColor(0x9A, 0xA3, 0xAD) : QColor(0x4B, 0x55, 0x63);
    static_cast<CssHighlighter*>(highlighter_)->SetColors(comment, keyword, name, value, punct);
}

QString StyleGalleryPage::sourceText() const {
    return source_ != nullptr ? source_->toPlainText() : QString();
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
    source_title_->setText(QStringLiteral("qss/base/%1").arg(category.qss_file));

    // 样式表是运行时从 exe 旁的 qss/ 读的，这里读同一份，改样式不用重编
    const QString path =
        QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("qss/base/%1").arg(category.qss_file));
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        source_->setPlainText(QStringLiteral("<!-- 读不到 %1 -->").arg(path));
        return;
    }
    source_->setPlainText(QString::fromUtf8(file.readAll()));
    ApplySourceTheme();
}

void StyleGalleryPage::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    // 切主题时页面可能不可见，PaletteChange 不一定落在它身上；每次显示都重算一次
    ApplyTabPalette();
    ReloadSource();
}

void StyleGalleryPage::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) {
        ApplyTabPalette();
        ReloadSource();
    }
}
