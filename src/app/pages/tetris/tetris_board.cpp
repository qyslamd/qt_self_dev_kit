#include "tetris_board.h"

#include "shared/theme_style.h"

#include <QColor>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QShowEvent>
#include <QTimer>

namespace {

constexpr int kMinIntervalMs = 100;
constexpr int kBaseIntervalMs = 750;

QColor BoardColor(bool dark) {
    return dark ? QColor(0x0F, 0x11, 0x15) : QColor(0xF8, 0xFA, 0xFC);
}

QColor GridColor(bool dark) {
    return dark ? QColor(0x23, 0x26, 0x2C) : QColor(0xE6, 0xEA, 0xF0);
}

QColor BorderColor(bool dark) {
    return dark ? QColor(0x2E, 0x32, 0x3A) : QColor(0xD8, 0xDE, 0xE7);
}

QColor TextColor(bool dark) {
    return dark ? QColor(0xE5, 0xE7, 0xEB) : QColor(0x1F, 0x29, 0x33);
}

char PieceLetter(tetris::PieceType type) {
    switch (type) {
    case tetris::PieceType::kI:
        return 'I';
    case tetris::PieceType::kO:
        return 'O';
    case tetris::PieceType::kT:
        return 'T';
    case tetris::PieceType::kS:
        return 'S';
    case tetris::PieceType::kZ:
        return 'Z';
    case tetris::PieceType::kJ:
        return 'J';
    case tetris::PieceType::kL:
        return 'L';
    default:
        return '0';
    }
}

}  // namespace

TetrisBoardWidget::TetrisBoardWidget(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("tetris-board"));
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(240, 480);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &TetrisBoardWidget::OnTick);
}

void TetrisBoardWidget::StartGame() {
    model_.Start();
    started_ = true;
    paused_ = false;
    SyncTimerInterval();
    if (isVisible()) {
        timer_->start();
    }
    update();
    emit StateChanged();
    emit PauseChanged(false);
}

void TetrisBoardWidget::TogglePause() {
    if (!started_ || model_.game_over()) {
        return;
    }
    paused_ = !paused_;
    if (paused_) {
        timer_->stop();
    } else {
        timer_->start();
    }
    update();
    emit PauseChanged(paused_);
}

QSize TetrisBoardWidget::sizeHint() const {
    return QSize(300, 600);
}

QString TetrisBoardWidget::State() const {
    QJsonObject root;
    root[QStringLiteral("over")] = model_.game_over();
    root[QStringLiteral("paused")] = paused_;
    root[QStringLiteral("started")] = started_;
    root[QStringLiteral("score")] = model_.score();
    root[QStringLiteral("level")] = model_.level();
    root[QStringLiteral("lines")] = model_.lines();

    const tetris::ActivePiece& piece = model_.CurrentPiece();
    root[QStringLiteral("piece")] = QString(QLatin1Char(PieceLetter(piece.type)));
    root[QStringLiteral("rotation")] = piece.rotation;
    root[QStringLiteral("x")] = piece.x;
    root[QStringLiteral("y")] = piece.y;
    root[QStringLiteral("ghostY")] = model_.GhostY();
    root[QStringLiteral("next")] = QString(QLatin1Char(PieceLetter(model_.NextPiece())));

    QJsonArray rows;
    for (int row = 0; row < tetris::kRows; ++row) {
        QString line;
        line.reserve(tetris::kCols);
        for (int col = 0; col < tetris::kCols; ++col) {
            line.append(QLatin1Char(PieceLetter(model_.CellAt(col, row))));
        }
        rows.append(line);
    }
    root[QStringLiteral("rows")] = rows;
    return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
}

QVariant TetrisBoardWidget::StartWithSeed(const QVariant& seed) {
    model_.Start(seed.toUInt());
    started_ = true;
    paused_ = false;
    SyncTimerInterval();
    if (isVisible()) {
        timer_->start();
    }
    update();
    emit StateChanged();
    emit PauseChanged(false);
    return seed;
}

void TetrisBoardWidget::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (started_ && !paused_ && !model_.game_over()) {
        timer_->start();
    }
    setFocus();
}

void TetrisBoardWidget::hideEvent(QHideEvent* event) {
    timer_->stop();
    QWidget::hideEvent(event);
}

void TetrisBoardWidget::mousePressEvent(QMouseEvent* event) {
    setFocus();
    if (!started_) {
        StartGame();
    }
    QWidget::mousePressEvent(event);
}

void TetrisBoardWidget::keyPressEvent(QKeyEvent* event) {
    if (!started_) {
        switch (event->key()) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Space:
        case Qt::Key_R:
            StartGame();
            event->accept();
            return;
        default:
            QWidget::keyPressEvent(event);
            return;
        }
    }
    switch (event->key()) {
    case Qt::Key_Left:
        if (!paused_ && model_.MoveLeft()) {
            update();
        }
        break;
    case Qt::Key_Right:
        if (!paused_ && model_.MoveRight()) {
            update();
        }
        break;
    case Qt::Key_Down:
        if (!paused_) {
            model_.SoftDrop();
            SyncTimerInterval();
            update();
            emit StateChanged();
        }
        break;
    case Qt::Key_Space:
        if (!paused_ && !model_.game_over()) {
            model_.HardDrop();
            SyncTimerInterval();
            update();
            emit StateChanged();
        }
        break;
    case Qt::Key_Up:
    case Qt::Key_X:
        if (!paused_ && model_.RotateCw()) {
            update();
        }
        break;
    case Qt::Key_Z:
        if (!paused_ && model_.RotateCcw()) {
            update();
        }
        break;
    case Qt::Key_P:
        TogglePause();
        break;
    case Qt::Key_R:
        StartGame();
        break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (model_.game_over()) {
            StartGame();
        }
        break;
    default:
        QWidget::keyPressEvent(event);
        return;
    }
    event->accept();
}

void TetrisBoardWidget::OnTick() {
    if (paused_ || model_.game_over()) {
        return;
    }
    model_.Tick();
    SyncTimerInterval();
    update();
    emit StateChanged();
    if (model_.game_over()) {
        timer_->stop();
        emit StateChanged();
    }
}

void TetrisBoardWidget::SyncTimerInterval() {
    const int interval = qMax(kMinIntervalMs, kBaseIntervalMs - (model_.level() - 1) * 70);
    if (timer_->interval() != interval) {
        timer_->setInterval(interval);
    }
}

qreal TetrisBoardWidget::CellSize() const {
    const qreal cell_w = (width() - 16.0) / tetris::kCols;
    const qreal cell_h = (height() - 16.0) / tetris::kRows;
    return qMax(4.0, qMin(cell_w, cell_h));
}

QRectF TetrisBoardWidget::BoardRect() const {
    const qreal cell = CellSize();
    const qreal board_w = cell * tetris::kCols;
    const qreal board_h = cell * tetris::kRows;
    return QRectF((width() - board_w) / 2.0, (height() - board_h) / 2.0, board_w, board_h);
}

QColor TetrisBoardWidget::PieceColor(tetris::PieceType type) const {
    switch (type) {
    case tetris::PieceType::kI:
        return QColor(0x22, 0xD3, 0xEE);
    case tetris::PieceType::kO:
        return QColor(0xFA, 0xCC, 0x15);
    case tetris::PieceType::kT:
        return QColor(0xA8, 0x55, 0xF7);
    case tetris::PieceType::kS:
        return QColor(0x34, 0xD3, 0x99);
    case tetris::PieceType::kZ:
        return QColor(0xF8, 0x71, 0x71);
    case tetris::PieceType::kJ:
        return QColor(0x60, 0xA5, 0xFA);
    case tetris::PieceType::kL:
        return QColor(0xFB, 0x92, 0x3C);
    default:
        return QColor(0x94, 0xA3, 0xB8);
    }
}

void TetrisBoardWidget::DrawCell(QPainter& painter, int col, int row, const QColor& color, bool ghost) const {
    const QRectF board = BoardRect();
    const qreal cell = CellSize();
    const QRectF rect(board.left() + col * cell, board.top() + row * cell, cell, cell);
    const QRectF inner = rect.adjusted(1.5, 1.5, -1.5, -1.5);
    if (ghost) {
        QColor outline = color;
        outline.setAlpha(150);
        painter.setPen(QPen(outline, 1.4));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(inner, 4, 4);
        return;
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawRoundedRect(inner, 4, 4);
    QColor highlight = color.lighter(135);
    highlight.setAlpha(90);
    painter.setBrush(highlight);
    painter.drawRoundedRect(inner.adjusted(2, 2, -2, -inner.height() * 0.55), 3, 3);
}

void TetrisBoardWidget::DrawOverlay(QPainter& painter, const QString& title, const QString& subtitle) const {
    const bool dark = theme_style::IsDarkTheme();
    const QRectF board = BoardRect();
    QColor mask = dark ? QColor(15, 17, 21, 190) : QColor(248, 250, 252, 205);
    painter.setPen(Qt::NoPen);
    painter.setBrush(mask);
    painter.drawRoundedRect(board, 8, 8);

    QFont title_font = font();
    title_font.setPointSizeF(qMax(14.0, title_font.pointSizeF() + 6));
    title_font.setBold(true);
    painter.setFont(title_font);
    painter.setPen(TextColor(dark));
    painter.drawText(board, Qt::AlignCenter, title);

    if (!subtitle.isEmpty()) {
        QFont sub_font = font();
        sub_font.setPointSizeF(qMax(9.0, sub_font.pointSizeF()));
        painter.setFont(sub_font);
        QColor muted = TextColor(dark);
        muted.setAlpha(200);
        painter.setPen(muted);
        painter.drawText(board.adjusted(0, board.height() * 0.18, 0, 0), Qt::AlignCenter, subtitle);
    }
}

void TetrisBoardWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const bool dark = theme.dark;
    const QRectF board = BoardRect();
    const qreal cell = CellSize();

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QColor border = BorderColor(dark);
    if (hasFocus()) {
        border = theme.accent.accent;
    }
    QColor board_fill = BoardColor(dark);
    if (theme.HasMaterial()) {
        board_fill = theme.glass_panel;
    }
    painter.setPen(QPen(border, hasFocus() ? 2.0 : 1.0));
    painter.setBrush(board_fill);
    painter.drawRoundedRect(board.adjusted(-4, -4, 4, 4), 8, 8);

    // 网格
    painter.setPen(QPen(GridColor(dark), 1.0));
    for (int col = 1; col < tetris::kCols; ++col) {
        const qreal x = board.left() + col * cell;
        painter.drawLine(QPointF(x, board.top()), QPointF(x, board.bottom()));
    }
    for (int row = 1; row < tetris::kRows; ++row) {
        const qreal y = board.top() + row * cell;
        painter.drawLine(QPointF(board.left(), y), QPointF(board.right(), y));
    }

    // 已锁定的方块
    for (int row = 0; row < tetris::kRows; ++row) {
        for (int col = 0; col < tetris::kCols; ++col) {
            const tetris::PieceType type = model_.CellAt(col, row);
            if (type != tetris::PieceType::kNone) {
                DrawCell(painter, col, row, PieceColor(type), false);
            }
        }
    }

    if (started_ && !model_.game_over()) {
        const tetris::ActivePiece& piece = model_.CurrentPiece();
        // 落点预览
        const int ghost_y = model_.GhostY();
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                if (!tetris::Occupied(piece.type, piece.rotation, row, col)) {
                    continue;
                }
                const int by = ghost_y + row;
                if (by >= 0 && by < tetris::kRows) {
                    DrawCell(painter, piece.x + col, by, PieceColor(piece.type), true);
                }
            }
        }
        // 当前方块
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                if (!tetris::Occupied(piece.type, piece.rotation, row, col)) {
                    continue;
                }
                const int by = piece.y + row;
                if (by >= 0 && by < tetris::kRows) {
                    DrawCell(painter, piece.x + col, by, PieceColor(piece.type), false);
                }
            }
        }
    }

    if (!started_) {
        DrawOverlay(painter, QStringLiteral("俄罗斯方块"), QStringLiteral("按 Enter 或点开始"));
    } else if (paused_) {
        DrawOverlay(painter, QStringLiteral("已暂停"), QStringLiteral("按 P 继续"));
    } else if (model_.game_over()) {
        DrawOverlay(painter, QStringLiteral("游戏结束"), QStringLiteral("按 R 重新开始"));
    }
}

TetrisNextWidget::TetrisNextWidget(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("tetris-next"));
    setFixedSize(96, 72);
}

void TetrisNextWidget::SetPiece(tetris::PieceType type) {
    type_ = type;
    update();
}

QSize TetrisNextWidget::sizeHint() const {
    return QSize(96, 72);
}

void TetrisBoardWidget::changeEvent(QEvent* event) {
    const QEvent::Type type = event->type();
    if (type == QEvent::PaletteChange || type == QEvent::ApplicationPaletteChange || type == QEvent::StyleChange) {
        update();
    }
    QWidget::changeEvent(event);
}

void TetrisNextWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    if (type_ == tetris::PieceType::kNone) {
        return;
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const qreal cell = qMin(width() / 5.0, height() / 5.0);
    int min_col = 4;
    int max_col = -1;
    int min_row = 4;
    int max_row = -1;
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            if (tetris::Occupied(type_, 0, row, col)) {
                min_col = qMin(min_col, col);
                max_col = qMax(max_col, col);
                min_row = qMin(min_row, row);
                max_row = qMax(max_row, row);
            }
        }
    }
    if (max_col < 0) {
        return;
    }
    const qreal piece_w = (max_col - min_col + 1) * cell;
    const qreal piece_h = (max_row - min_row + 1) * cell;
    const qreal ox = (width() - piece_w) / 2.0 - min_col * cell;
    const qreal oy = (height() - piece_h) / 2.0 - min_row * cell;

    const auto color_of = [](tetris::PieceType type) {
        switch (type) {
        case tetris::PieceType::kI:
            return QColor(0x22, 0xD3, 0xEE);
        case tetris::PieceType::kO:
            return QColor(0xFA, 0xCC, 0x15);
        case tetris::PieceType::kT:
            return QColor(0xA8, 0x55, 0xF7);
        case tetris::PieceType::kS:
            return QColor(0x34, 0xD3, 0x99);
        case tetris::PieceType::kZ:
            return QColor(0xF8, 0x71, 0x71);
        case tetris::PieceType::kJ:
            return QColor(0x60, 0xA5, 0xFA);
        case tetris::PieceType::kL:
            return QColor(0xFB, 0x92, 0x3C);
        default:
            return QColor(0x94, 0xA3, 0xB8);
        }
    };
    painter.setPen(Qt::NoPen);
    painter.setBrush(color_of(type_));
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            if (!tetris::Occupied(type_, 0, row, col)) {
                continue;
            }
            const QRectF rect(ox + col * cell, oy + row * cell, cell, cell);
            painter.drawRoundedRect(rect.adjusted(1.5, 1.5, -1.5, -1.5), 4, 4);
        }
    }
}
