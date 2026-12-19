#ifndef QWIDGET_NEW_UI_PAGES_GRID_TILE_CARD_H_
#define QWIDGET_NEW_UI_PAGES_GRID_TILE_CARD_H_

#include <QIcon>
#include <QString>
#include <QWidget>

class QKeyEvent;

enum class TileTone {
    Accent,
    Soft,
    Surface,
};

// 磁贴卡片：只负责绘制内容，尺寸与位置由 TileGridLayout 驱动。
class TileCard : public QWidget {
    Q_OBJECT
    Q_DISABLE_COPY(TileCard)

public:
    TileCard(const QString& tile_id, const QString& title, const QString& subtitle, const QIcon& icon, int columns,
             int rows, TileTone tone, QWidget* parent = nullptr);

    const QString& TileId() const;
    const QString& Title() const;
    int GridColumns() const;
    int GridRows() const;
    void SetDragging(bool dragging);

    QSize sizeHint() const override;

signals:
    void Clicked(TileCard* card);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void enterEvent(QEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    QString tile_id_;
    QString title_;
    QString subtitle_;
    QIcon icon_;
    int columns_ = 1;
    int rows_ = 1;
    TileTone tone_ = TileTone::Surface;
    bool dragging_ = false;
};

#endif  // QWIDGET_NEW_UI_PAGES_GRID_TILE_CARD_H_
