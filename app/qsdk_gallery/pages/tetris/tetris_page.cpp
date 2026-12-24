#include "tetris_page.h"

#include "pages/tetris/tetris_board.h"
#include "widgets/md3_button.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QShowEvent>
#include <QVBoxLayout>

namespace {

QLabel* MakeStatTitle(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("tetris-stat-title"));
    return label;
}

QLabel* MakeStatValue(QWidget* parent) {
    auto* label = new QLabel(QStringLiteral("0"), parent);
    label->setObjectName(QStringLiteral("tetris-stat-value"));
    label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    return label;
}

QWidget* MakeStatRow(const QString& title, QLabel* value, QWidget* parent) {
    auto* row = new QWidget(parent);
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    layout->addWidget(MakeStatTitle(title, row));
    layout->addStretch(1);
    layout->addWidget(value);
    return row;
}

}  // namespace

TetrisPage::TetrisPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("tetris-page"));

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(18);

    board_ = new TetrisBoardWidget(this);
    root->addWidget(board_, 1);

    auto* side = new QFrame(this);
    side->setObjectName(QStringLiteral("tetris-side-card"));
    side->setFixedWidth(240);
    auto* side_layout = new QVBoxLayout(side);
    side_layout->setContentsMargins(18, 18, 18, 18);
    side_layout->setSpacing(10);

    auto* title = new QLabel(QStringLiteral("俄罗斯方块"), side);
    title->setObjectName(QStringLiteral("tetris-card-title"));
    side_layout->addWidget(title);

    side_layout->addWidget(MakeStatTitle(QStringLiteral("下一个"), side));
    next_ = new TetrisNextWidget(side);
    side_layout->addWidget(next_, 0, Qt::AlignLeft);

    score_value_ = MakeStatValue(side);
    level_value_ = MakeStatValue(side);
    lines_value_ = MakeStatValue(side);
    side_layout->addWidget(MakeStatRow(QStringLiteral("分数"), score_value_, side));
    side_layout->addWidget(MakeStatRow(QStringLiteral("等级"), level_value_, side));
    side_layout->addWidget(MakeStatRow(QStringLiteral("行数"), lines_value_, side));

    side_layout->addStretch(1);

    start_button_ = new Md3Button(QStringLiteral("开始"), side);
    start_button_->setObjectName(QStringLiteral("tetris-start-button"));
    start_button_->SetVariant(Md3Button::Variant::Filled);
    pause_button_ = new Md3Button(QStringLiteral("暂停"), side);
    pause_button_->setObjectName(QStringLiteral("tetris-pause-button"));
    pause_button_->SetVariant(Md3Button::Variant::Outlined);
    side_layout->addWidget(start_button_);
    side_layout->addWidget(pause_button_);

    auto* hint =
        new QLabel(QStringLiteral("← → 移动 · ↓ 软降 · 空格 硬降 · ↑/X 旋转 · Z 反向 · P 暂停 · R 重开"), side);
    hint->setObjectName(QStringLiteral("tetris-hint"));
    hint->setWordWrap(true);
    side_layout->addWidget(hint);

    root->addWidget(side);

    connect(board_, &TetrisBoardWidget::StateChanged, this, &TetrisPage::UpdateStats);
    connect(board_, &TetrisBoardWidget::PauseChanged, this, &TetrisPage::UpdatePauseButton);
    connect(start_button_, &QAbstractButton::clicked, this, [this]() {
        board_->StartGame();
        board_->setFocus();
    });
    connect(pause_button_, &QAbstractButton::clicked, this, [this]() {
        board_->TogglePause();
        board_->setFocus();
    });

    UpdateStats();
}

void TetrisPage::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    board_->setFocus();
}

void TetrisPage::UpdateStats() {
    const tetris::TetrisModel& model = board_->Model();
    score_value_->setText(QString::number(model.score()));
    level_value_->setText(QString::number(model.level()));
    lines_value_->setText(QString::number(model.lines()));
    // 未开局时预览也留空，避免棋盘是空的、右边却显示下一个方块
    next_->SetPiece(board_->HasStarted() ? model.NextPiece() : tetris::PieceType::kNone);

    start_button_->setText(board_->HasStarted() ? QStringLiteral("重新开始") : QStringLiteral("开始"));
    pause_button_->setEnabled(board_->HasStarted() && !model.game_over());
}

void TetrisPage::UpdatePauseButton(bool paused) {
    pause_button_->setText(paused ? QStringLiteral("继续") : QStringLiteral("暂停"));
}
