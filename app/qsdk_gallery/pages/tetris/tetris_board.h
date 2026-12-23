#ifndef QWIDGET_NEW_UI_TETRIS_WIDGET_H_
#define QWIDGET_NEW_UI_TETRIS_WIDGET_H_

#include "pages/tetris/tetris_model.h"

#include <QVariant>
#include <QWidget>

class QTimer;

// 棋盘自绘控件：画板、当前方块、落点预览，处理键盘与重力定时器。
// 只负责显示与输入，规则都在 tetris::TetrisModel 里。
class TetrisBoardWidget : public QWidget {
    Q_OBJECT
    // 只读状态快照（JSON 字符串），供 funq 等外部工具读取
    Q_PROPERTY(QString state READ State)
public:
    explicit TetrisBoardWidget(QWidget* parent = nullptr);

    void StartGame();
    void TogglePause();
    bool IsPaused() const { return paused_; }
    bool HasStarted() const { return started_; }
    const tetris::TetrisModel& Model() const { return model_; }

    // 棋盘、当前块、下一个、统计的 JSON 快照
    QString State() const;

    QSize sizeHint() const override;

signals:
    void StateChanged();
    void PauseChanged(bool paused);

public slots:
    // 用固定种子重开一局；funq 用 call_slot 调用
    QVariant StartWithSeed(const QVariant& seed);

protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    void OnTick();
    void SyncTimerInterval();
    QRectF BoardRect() const;
    qreal CellSize() const;
    QColor PieceColor(tetris::PieceType type) const;
    void DrawCell(QPainter& painter, int col, int row, const QColor& color, bool ghost) const;
    void DrawOverlay(QPainter& painter, const QString& title, const QString& subtitle) const;

    tetris::TetrisModel model_;
    QTimer* timer_ = nullptr;
    bool paused_ = false;
    // 打开页面先停在待开始状态，由开始按钮/回车启动
    bool started_ = false;
};

// 下一块预览：4x4 网格居中画一个方块
class TetrisNextWidget : public QWidget {
    Q_OBJECT
public:
    explicit TetrisNextWidget(QWidget* parent = nullptr);

    void SetPiece(tetris::PieceType type);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    tetris::PieceType type_ = tetris::PieceType::kNone;
};

#endif  // QWIDGET_NEW_UI_TETRIS_WIDGET_H_
