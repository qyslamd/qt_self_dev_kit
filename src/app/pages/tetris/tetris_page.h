#ifndef QWIDGET_NEW_UI_TETRIS_PAGE_H_
#define QWIDGET_NEW_UI_TETRIS_PAGE_H_

#include <QWidget>

class QLabel;
class QPushButton;
class TetrisBoardWidget;
class TetrisNextWidget;

// 俄罗斯方块页：左侧棋盘，右侧下一个方块、分数与操作按钮
class TetrisPage : public QWidget {
    Q_OBJECT
public:
    explicit TetrisPage(QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* event) override;

private:
    void UpdateStats();
    void UpdatePauseButton(bool paused);

    TetrisBoardWidget* board_ = nullptr;
    TetrisNextWidget* next_ = nullptr;
    QLabel* score_value_ = nullptr;
    QLabel* level_value_ = nullptr;
    QLabel* lines_value_ = nullptr;
    QPushButton* start_button_ = nullptr;
    QPushButton* pause_button_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_TETRIS_PAGE_H_
