#include "home_page.h"

#include "pages/grid/tile_card.h"
#include "pages/grid/tile_grid_widget.h"

#include <QLabel>
#include <QVBoxLayout>

namespace {

struct TilePreset {
    int columns = 1;
    int rows = 1;
    TileTone tone = TileTone::Surface;
};

// 首页磁贴尺寸按页面权重分配；11 项合计 19 格，排进 7x3 网格
TilePreset PresetFor(const QString& id) {
    if (id == QLatin1String("guide")) {
        return TilePreset{2, 2, TileTone::Accent};
    }
    if (id == QLatin1String("tilegrid")) {
        return TilePreset{2, 2, TileTone::Soft};
    }
    if (id == QLatin1String("toolbox")) {
        return TilePreset{2, 1, TileTone::Surface};
    }
    if (id == QLatin1String("donut")) {
        return TilePreset{2, 1, TileTone::Soft};
    }
    return TilePreset{1, 1, TileTone::Surface};
}

}  // namespace

HomePage::HomePage(const QList<HomePageEntry>& entries, QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("home-page"));

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("qwidget_new_ui"), this);
    title->setObjectName(QStringLiteral("home-title"));
    layout->addWidget(title);

    auto* desc = new QLabel(QStringLiteral("选一个页面开始。打开的页面会出现在标签条上，右上角的叉可以关掉它。"), this);
    desc->setObjectName(QStringLiteral("home-desc"));
    layout->addWidget(desc);

    auto* grid = new TileGridWidget(this);
    grid->setObjectName(QStringLiteral("home-tile-grid"));
    grid->SetGridShape(7, 3);
    grid->SetEditEnabled(false);
    grid->SetShowBaseGrid(false);
    grid->setFixedHeight(480);
    grid->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    for (const HomePageEntry& entry : entries) {
        const TilePreset preset = PresetFor(entry.id);
        auto* card = new TileCard(entry.id, entry.title, entry.description, entry.icon, preset.columns, preset.rows,
                                  preset.tone, grid);
        // 保留 home-card-<id> 名字，引导高亮、funq 别名与首页探针都按它定位
        card->setObjectName(QStringLiteral("home-card-") + entry.id);
        connect(card, &TileCard::Clicked, this, [this, id = entry.id](TileCard*) { emit PageRequested(id); });
        grid->AddTile(card);
    }

    layout->addWidget(grid, 0);
    layout->addStretch(1);
}
