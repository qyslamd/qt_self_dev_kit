#include "tetris_model.h"

#include <algorithm>

namespace tetris {
namespace {

using Mask = uint16_t;

// 4x4 网格里的方块掩码：bit(r * 4 + c) 表示该格有方块
constexpr std::array<Mask, 7> kSpawnMasks = {
    0x00F0,  // I：第 1 行铺满
    0x0033,  // O：左上 2x2
    0x0072,  // T
    0x0036,  // S
    0x0063,  // Z
    0x0071,  // J
    0x0074,  // L
};

Mask RotateCw(Mask mask) {
    Mask result = 0;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            const int src_r = 3 - c;
            const int src_c = r;
            if ((mask & (Mask{1} << (src_r * 4 + src_c))) != 0) {
                result |= Mask{1} << (r * 4 + c);
            }
        }
    }
    return result;
}

// 每种方块的 4 个旋转档；O 旋转不变，其余由基准掩码连续转 90 度
const std::array<std::array<Mask, 4>, 7>& Rotations() {
    static const std::array<std::array<Mask, 4>, 7> kTable = [] {
        std::array<std::array<Mask, 4>, 7> table{};
        for (int i = 0; i < 7; ++i) {
            const Mask base = kSpawnMasks[i];
            table[i][0] = base;
            Mask current = base;
            for (int rotation = 1; rotation < 4; ++rotation) {
                // O 的外框在 4x4 里不对称，旋转会挪位置，直接保持原样
                current = (i == 1) ? base : RotateCw(current);
                table[i][rotation] = current;
            }
        }
        return table;
    }();
    return kTable;
}

Mask MaskOf(PieceType type, int rotation) {
    if (type == PieceType::kNone) {
        return 0;
    }
    const int index = static_cast<int>(type) - 1;
    return Rotations()[index][rotation & 3];
}

}  // namespace

bool Occupied(PieceType type, int rotation, int row, int col) {
    const Mask mask = MaskOf(type, rotation);
    return (mask & (Mask{1} << (row * 4 + col))) != 0;
}

TetrisModel::TetrisModel() : rng_(std::random_device{}()) {
    Start();
}

void TetrisModel::Start() {
    Start(std::random_device{}());
}

void TetrisModel::Start(uint32_t seed) {
    rng_.seed(seed);
    board_.fill(0);
    piece_ = ActivePiece{};
    bag_index_ = 7;
    next_ = PieceType::kNone;
    score_ = 0;
    level_ = 1;
    lines_ = 0;
    game_over_ = false;
    next_ = TakeNext();
    Spawn();
}

bool TetrisModel::Collides(PieceType type, int rotation, int x, int y) const {
    const Mask mask = MaskOf(type, rotation);
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if ((mask & (Mask{1} << (r * 4 + c))) == 0) {
                continue;
            }
            const int bx = x + c;
            const int by = y + r;
            if (bx < 0 || bx >= kCols || by >= kRows) {
                return true;
            }
            if (by >= 0 && board_.at(by * kCols + bx) != 0) {
                return true;
            }
        }
    }
    return false;
}

bool TetrisModel::MoveLeft() {
    if (game_over_ || Collides(piece_.type, piece_.rotation, piece_.x - 1, piece_.y)) {
        return false;
    }
    --piece_.x;
    return true;
}

bool TetrisModel::MoveRight() {
    if (game_over_ || Collides(piece_.type, piece_.rotation, piece_.x + 1, piece_.y)) {
        return false;
    }
    ++piece_.x;
    return true;
}

bool TetrisModel::RotateCw() {
    if (game_over_) {
        return false;
    }
    const int next_rotation = (piece_.rotation + 1) & 3;
    // 简易踢墙：左右各试一格到两格，再试向上抬一格
    static const int kKicksX[] = {0, -1, 1, -2, 2};
    for (const int dx : kKicksX) {
        for (int dy = 0; dy >= -1; --dy) {
            if (!Collides(piece_.type, next_rotation, piece_.x + dx, piece_.y + dy)) {
                piece_.rotation = next_rotation;
                piece_.x += dx;
                piece_.y += dy;
                return true;
            }
        }
    }
    return false;
}

bool TetrisModel::RotateCcw() {
    if (game_over_) {
        return false;
    }
    const int next_rotation = (piece_.rotation + 3) & 3;
    static const int kKicksX[] = {0, -1, 1, -2, 2};
    for (const int dx : kKicksX) {
        for (int dy = 0; dy >= -1; --dy) {
            if (!Collides(piece_.type, next_rotation, piece_.x + dx, piece_.y + dy)) {
                piece_.rotation = next_rotation;
                piece_.x += dx;
                piece_.y += dy;
                return true;
            }
        }
    }
    return false;
}

bool TetrisModel::SoftDrop() {
    if (game_over_) {
        return false;
    }
    if (Collides(piece_.type, piece_.rotation, piece_.x, piece_.y + 1)) {
        LockPiece();
        return false;
    }
    ++piece_.y;
    ++score_;
    return true;
}

void TetrisModel::HardDrop() {
    if (game_over_) {
        return;
    }
    while (!Collides(piece_.type, piece_.rotation, piece_.x, piece_.y + 1)) {
        ++piece_.y;
        score_ += 2;
    }
    LockPiece();
}

void TetrisModel::Tick() {
    if (game_over_) {
        return;
    }
    if (Collides(piece_.type, piece_.rotation, piece_.x, piece_.y + 1)) {
        LockPiece();
        return;
    }
    ++piece_.y;
}

void TetrisModel::LockPiece() {
    const Mask mask = MaskOf(piece_.type, piece_.rotation);
    bool out_of_board = false;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if ((mask & (Mask{1} << (r * 4 + c))) == 0) {
                continue;
            }
            const int bx = piece_.x + c;
            const int by = piece_.y + r;
            if (by < 0) {
                out_of_board = true;
                continue;
            }
            if (bx >= 0 && bx < kCols && by < kRows) {
                board_.at(by * kCols + bx) = static_cast<uint8_t>(piece_.type);
            }
        }
    }

    const int cleared = ClearLines();
    if (cleared > 0) {
        static const int kLineScore[] = {0, 100, 300, 500, 800};
        score_ += kLineScore[cleared] * level_;
        lines_ += cleared;
        level_ = 1 + lines_ / 10;
    }

    if (out_of_board) {
        game_over_ = true;
        return;
    }
    Spawn();
}

int TetrisModel::ClearLines() {
    int write_row = kRows - 1;
    int cleared = 0;
    for (int row = kRows - 1; row >= 0; --row) {
        bool full = true;
        for (int col = 0; col < kCols; ++col) {
            if (board_.at(row * kCols + col) == 0) {
                full = false;
                break;
            }
        }
        if (full) {
            ++cleared;
            continue;
        }
        if (write_row != row) {
            for (int col = 0; col < kCols; ++col) {
                board_.at(write_row * kCols + col) = board_.at(row * kCols + col);
            }
        }
        --write_row;
    }
    for (int row = write_row; row >= 0; --row) {
        for (int col = 0; col < kCols; ++col) {
            board_.at(row * kCols + col) = 0;
        }
    }
    return cleared;
}

void TetrisModel::Spawn() {
    piece_.type = next_;
    piece_.rotation = 0;
    piece_.x = 3;
    piece_.y = 0;
    next_ = TakeNext();
    if (Collides(piece_.type, piece_.rotation, piece_.x, piece_.y)) {
        game_over_ = true;
    }
}

PieceType TetrisModel::TakeNext() {
    if (bag_index_ >= static_cast<int>(bag_.size())) {
        FillBag();
    }
    return bag_.at(static_cast<size_t>(bag_index_++));
}

void TetrisModel::FillBag() {
    // 7-bag：每七个一组打乱，避免长时间不出某一种方块
    bag_ = {PieceType::kI, PieceType::kO, PieceType::kT, PieceType::kS, PieceType::kZ, PieceType::kJ, PieceType::kL};
    std::shuffle(bag_.begin(), bag_.end(), rng_);
    bag_index_ = 0;
}

PieceType TetrisModel::CellAt(int x, int y) const {
    if (x < 0 || x >= kCols || y < 0 || y >= kRows) {
        return PieceType::kNone;
    }
    return static_cast<PieceType>(board_.at(y * kCols + x));
}

const ActivePiece& TetrisModel::CurrentPiece() const {
    return piece_;
}

int TetrisModel::GhostY() const {
    int y = piece_.y;
    while (!Collides(piece_.type, piece_.rotation, piece_.x, y + 1)) {
        ++y;
    }
    return y;
}

PieceType TetrisModel::NextPiece() const {
    return next_;
}

}  // namespace tetris
