#include "pages/grid/tile_grid_page.h"

#include "pages/grid/tile_card.h"
#include "pages/grid/tile_grid_widget.h"
#include "widgets/md3_combobox.h"
#include "widgets/md3_switch.h"

#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {

QLabel* MakeSectionTitle(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("donut-section-title"));
    return label;
}

QLabel* MakeFieldLabel(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("donut-field-label"));
    return label;
}

QWidget* SwitchRow(QWidget* parent, const QString& title, Md3Switch** toggle) {
    auto* row = new QWidget(parent);
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    layout->addWidget(MakeFieldLabel(title, row));
    layout->addStretch(1);
    *toggle = new Md3Switch(row);
    layout->addWidget(*toggle);
    return row;
}

struct Inspector {
    QScrollArea* scroll = nullptr;
    QWidget* panel = nullptr;
    QVBoxLayout* layout = nullptr;
};

Inspector MakeInspector(QWidget* parent, const QString& object_name) {
    Inspector inspector;
    inspector.scroll = new QScrollArea(parent);
    inspector.scroll->setObjectName(object_name);
    inspector.scroll->setWidgetResizable(true);
    inspector.scroll->setFrameShape(QFrame::NoFrame);
    inspector.scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    inspector.scroll->setFixedWidth(320);

    inspector.panel = new QWidget(inspector.scroll);
    inspector.panel->setObjectName(object_name + QStringLiteral("-panel"));
    inspector.layout = new QVBoxLayout(inspector.panel);
    inspector.layout->setContentsMargins(18, 18, 18, 18);
    inspector.layout->setSpacing(12);
    inspector.scroll->setWidget(inspector.panel);
    return inspector;
}

}  // namespace

TileGridPage::TileGridPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("tile-grid-page"));

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(18);

    auto* stage = new QFrame(this);
    stage->setObjectName(QStringLiteral("tile-grid-stage"));
    auto* stage_layout = new QVBoxLayout(stage);
    stage_layout->setContentsMargins(18, 18, 18, 18);
    stage_layout->setSpacing(12);

    auto* canvas = new TileGridWidget(stage);
    canvas->setObjectName(QStringLiteral("tile-grid-canvas"));
    stage_layout->addWidget(canvas, 1);

    auto* status = new QLabel(QStringLiteral("拖拽磁贴重排；右侧可切换自动排列/自由布局和调试网格"), stage);
    status->setObjectName(QStringLiteral("tile-grid-status"));
    status->setWordWrap(true);
    stage_layout->addWidget(status);
    root->addWidget(stage, 1);

    auto add_tile = [canvas](const QString& id, const QString& title, const QString& subtitle, const QString& icon_path,
                             int columns, int rows, TileTone tone) {
        auto* card = new TileCard(id, title, subtitle, QIcon(icon_path), columns, rows, tone, canvas);
        card->setObjectName(QStringLiteral("tile-") + id);
        canvas->AddTile(card);
    };
    add_tile(QStringLiteral("hero"), QStringLiteral("磁贴网格"), QStringLiteral("拖拽重排 · 自动 / 自由布局"),
             QStringLiteral(":/icons/toolbox.svg"), 4, 2, TileTone::Accent);
    add_tile(QStringLiteral("donut"), QStringLiteral("环形"), QString(), QStringLiteral(":/icons/donut.svg"), 1, 1,
             TileTone::Soft);
    add_tile(QStringLiteral("settings"), QStringLiteral("设置"), QString(), QStringLiteral(":/icons/settings.svg"), 1,
             1, TileTone::Surface);
    add_tile(QStringLiteral("theme"), QStringLiteral("主题"), QStringLiteral("跟随明暗主题"),
             QStringLiteral(":/icons/layout-top.svg"), 2, 2, TileTone::Soft);
    add_tile(QStringLiteral("toast"), QStringLiteral("Toast"), QStringLiteral("临时提示"),
             QStringLiteral(":/icons/toast.svg"), 2, 1, TileTone::Surface);
    add_tile(QStringLiteral("home"), QStringLiteral("首页"), QStringLiteral("返回首页"),
             QStringLiteral(":/icons/home.svg"), 1, 2, TileTone::Surface);
    add_tile(QStringLiteral("tetris"), QStringLiteral("方块"), QString(), QStringLiteral(":/icons/tetris.svg"), 1, 1,
             TileTone::Soft);

    connect(canvas, &TileGridWidget::TileClicked, this,
            [status](const QString& title) { status->setText(QStringLiteral("TileClicked：%1").arg(title)); });
    connect(canvas, &TileGridWidget::TileMoved, this, [status](const QString& title, bool moved) {
        status->setText(moved ? QStringLiteral("TileMoved：%1 已移动到新位置").arg(title)
                              : QStringLiteral("TileMoveRejected：%1 保持原位").arg(title));
    });

    Inspector inspector = MakeInspector(this, QStringLiteral("tile-grid-inspector"));
    inspector.layout->addWidget(MakeSectionTitle(QStringLiteral("布局与拖拽"), inspector.panel));

    Md3Switch* auto_switch = nullptr;
    inspector.layout->addWidget(SwitchRow(inspector.panel, QStringLiteral("自动排列 AutoLayout"), &auto_switch));
    auto_switch->setObjectName(QStringLiteral("tile-grid-auto-switch"));
    auto_switch->setChecked(canvas->AutoLayout());
    connect(auto_switch, &QAbstractButton::clicked, this, [canvas, status](bool checked) {
        canvas->SetAutoLayout(checked);
        status->setText(checked ? QStringLiteral("布局模式：自动排列") : QStringLiteral("布局模式：自由布局"));
    });

    Md3Switch* edit_switch = nullptr;
    inspector.layout->addWidget(SwitchRow(inspector.panel, QStringLiteral("允许拖拽 EditEnabled"), &edit_switch));
    edit_switch->setObjectName(QStringLiteral("tile-grid-edit-switch"));
    edit_switch->setChecked(canvas->EditEnabled());
    connect(edit_switch, &QAbstractButton::clicked, this, [canvas](bool checked) { canvas->SetEditEnabled(checked); });

    inspector.layout->addWidget(MakeSectionTitle(QStringLiteral("调试覆盖"), inspector.panel));

    Md3Switch* base_switch = nullptr;
    inspector.layout->addWidget(SwitchRow(inspector.panel, QStringLiteral("基础网格 BaseGrid"), &base_switch));
    base_switch->setObjectName(QStringLiteral("tile-grid-base-switch"));
    base_switch->setChecked(canvas->ShowBaseGrid());
    connect(base_switch, &QAbstractButton::clicked, this, [canvas](bool checked) { canvas->SetShowBaseGrid(checked); });

    Md3Switch* judge_switch = nullptr;
    inspector.layout->addWidget(SwitchRow(inspector.panel, QStringLiteral("判定网格 JudgeGrid"), &judge_switch));
    judge_switch->setObjectName(QStringLiteral("tile-grid-judge-switch"));
    judge_switch->setChecked(canvas->ShowJudgeGrid());
    connect(judge_switch, &QAbstractButton::clicked, this,
            [canvas](bool checked) { canvas->SetShowJudgeGrid(checked); });

    Md3Switch* occupied_switch = nullptr;
    inspector.layout->addWidget(SwitchRow(inspector.panel, QStringLiteral("已占网格 OccupiedGrid"), &occupied_switch));
    occupied_switch->setObjectName(QStringLiteral("tile-grid-occupied-switch"));
    occupied_switch->setChecked(canvas->ShowOccupiedGrid());
    connect(occupied_switch, &QAbstractButton::clicked, this,
            [canvas](bool checked) { canvas->SetShowOccupiedGrid(checked); });

    auto* style_row = new QWidget(inspector.panel);
    auto* style_layout = new QHBoxLayout(style_row);
    style_layout->setContentsMargins(0, 0, 0, 0);
    style_layout->setSpacing(8);
    style_layout->addWidget(MakeFieldLabel(QStringLiteral("落点样式 DropStyle"), style_row));
    style_layout->addStretch(1);
    auto* style_combo = new Md3ComboBox(style_row);
    style_combo->setObjectName(QStringLiteral("tile-grid-drop-style"));
    style_combo->addItem(QStringLiteral("填充色块"), static_cast<int>(TileGridWidget::DropStyle::Fill));
    style_combo->addItem(QStringLiteral("虚线描边"), static_cast<int>(TileGridWidget::DropStyle::Outline));
    style_combo->addItem(QStringLiteral("半透明预览"), static_cast<int>(TileGridWidget::DropStyle::Ghost));
    style_combo->setCurrentIndex(canvas->DropStyleValue());
    style_layout->addWidget(style_combo);
    inspector.layout->addWidget(style_row);
    connect(style_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [canvas, style_combo](int) { canvas->SetDropStyle(style_combo->currentData().toInt()); });

    inspector.layout->addStretch(1);
    auto* hint = new QLabel(
        QStringLiteral("占用表 + 策略模式：自动排列按顺序流式填充，自由布局保留空格并支持交换；非法落点自动回滚。"),
        inspector.panel);
    hint->setObjectName(QStringLiteral("donut-status"));
    hint->setWordWrap(true);
    inspector.layout->addWidget(hint);
    root->addWidget(inspector.scroll, 0);
}
