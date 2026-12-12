#include "games/tetris/tetris_model.h"

#include <gtest/gtest.h>

namespace {

int FilledCells(const tetris::TetrisModel& model) {
    int count = 0;
    for (int row = 0; row < tetris::kRows; ++row) {
        for (int col = 0; col < tetris::kCols; ++col) {
            if (model.CellAt(col, row) != tetris::PieceType::kNone) {
                ++count;
            }
        }
    }
    return count;
}

int PieceCells(tetris::PieceType type, int rotation) {
    int count = 0;
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            if (tetris::Occupied(type, rotation, row, col)) {
                ++count;
            }
        }
    }
    return count;
}

}  // namespace

TEST(TetrisModel, StartClearsBoardAndSpawns) {
    tetris::TetrisModel model;
    model.Start();

    EXPECT_FALSE(model.game_over());
    EXPECT_EQ(FilledCells(model), 0);
    EXPECT_NE(model.CurrentPiece().type, tetris::PieceType::kNone);
    EXPECT_NE(model.NextPiece(), tetris::PieceType::kNone);
}

TEST(TetrisModel, HardDropLocksFourCells) {
    tetris::TetrisModel model;
    model.Start();
    model.HardDrop();

    EXPECT_EQ(FilledCells(model), 4);
    EXPECT_GT(model.score(), 0);
}

TEST(TetrisModel, MovementStopsAtWalls) {
    tetris::TetrisModel model;
    model.Start();

    for (int i = 0; i < 20; ++i) {
        model.MoveLeft();
    }
    const int left_x = model.CurrentPiece().x;
    EXPECT_GE(left_x, 0);
    EXPECT_FALSE(model.MoveLeft());

    for (int i = 0; i < 20; ++i) {
        model.MoveRight();
    }
    EXPECT_GT(model.CurrentPiece().x, left_x);
    EXPECT_FALSE(model.MoveRight());
}

TEST(TetrisModel, RotationsKeepFourCells) {
    tetris::TetrisModel model;
    model.Start();

    for (int i = 0; i < 8; ++i) {
        model.RotateCw();
        EXPECT_EQ(PieceCells(model.CurrentPiece().type, model.CurrentPiece().rotation), 4);
    }
}
