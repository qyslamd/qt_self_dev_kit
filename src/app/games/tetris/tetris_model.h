#ifndef QWIDGET_NEW_UI_TETRIS_MODEL_H_
#define QWIDGET_NEW_UI_TETRIS_MODEL_H_

#include <array>
#include <cstdint>
#include <random>

namespace tetris {

constexpr int kCols = 10;
constexpr int kRows = 20;

enum class PieceType : uint8_t {
    kNone = 0,
    kI,
    kO,
    kT,
    kS,
    kZ,
    kJ,
    kL,
};

// 当前活动方块：4x4 网格内的左上角坐标 + 旋转档位
struct ActivePiece {
    PieceType type = PieceType::kNone;
    int rotation = 0;
    int x = 0;
    int y = 0;
};

// 4x4 网格中该格是否有方块（绘制与预览共用）
bool Occupied(PieceType type, int rotation, int row, int col);

// 纯模型：不依赖 Qt，棋盘/旋转/消行/计分全在这里，便于单独测试。
// 坐标约定：x 为列（0..9），y 为行（0..19，0 在顶部）。
class TetrisModel {
public:
    TetrisModel();

    // 清空棋盘并开始一局；seed 给定时随机序列可复现
    void Start();
    void Start(uint32_t seed);

    // 操作；返回是否生效（撞墙、已结束等返回 false）
    bool MoveLeft();
    bool MoveRight();
    bool RotateCw();
    bool RotateCcw();
    bool SoftDrop();
    void HardDrop();

    // 重力前进一步；落不下去就锁定并生成下一个
    void Tick();

    PieceType CellAt(int x, int y) const;
    const ActivePiece& CurrentPiece() const;
    int GhostY() const;
    PieceType NextPiece() const;

    int score() const { return score_; }
    int level() const { return level_; }
    int lines() const { return lines_; }
    bool game_over() const { return game_over_; }

private:
    using Board = std::array<uint8_t, kCols * kRows>;

    bool Collides(PieceType type, int rotation, int x, int y) const;
    void LockPiece();
    int ClearLines();
    void Spawn();
    PieceType TakeNext();
    void FillBag();

    Board board_{};
    ActivePiece piece_;
    std::array<PieceType, 7> bag_{};
    int bag_index_ = 7;
    PieceType next_ = PieceType::kNone;
    std::mt19937 rng_;
    int score_ = 0;
    int level_ = 1;
    int lines_ = 0;
    bool game_over_ = true;
};

}  // namespace tetris

#endif  // QWIDGET_NEW_UI_TETRIS_MODEL_H_
