#ifndef QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_IMAGE_LIGHTBOX_H_
#define QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_IMAGE_LIGHTBOX_H_

#include <QDialog>
#include <QPixmap>

class QGraphicsPixmapItem;
class QGraphicsView;
class QLabel;
class QResizeEvent;
class QShowEvent;

// 文档图片查看器：深色底、滚轮缩放、拖动平移、双击在适应窗口与 1:1
// 之间切换。模态显示，Esc 关闭。
class ImageLightbox : public QDialog {
public:
    ImageLightbox(const QPixmap& pixmap, const QString& title, QWidget* parent = nullptr);

protected:
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    void FitToWindow();
    void ActualSize();
    void ZoomBy(qreal factor);
    void UpdateScaleLabel();

    QGraphicsView* view_ = nullptr;
    QGraphicsPixmapItem* item_ = nullptr;
    QLabel* scale_label_ = nullptr;
    bool fit_mode_ = true;
};

#endif  // QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_IMAGE_LIGHTBOX_H_
