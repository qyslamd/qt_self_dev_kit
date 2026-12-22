#include "pages/help_doc/image_lightbox.h"

#include <QFrame>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QShowEvent>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <functional>

namespace {

constexpr qreal kMinScale = 0.05;
constexpr qreal kMaxScale = 20.0;

class LightboxView final : public QGraphicsView {
public:
    explicit LightboxView(QWidget* parent = nullptr) : QGraphicsView(parent) {
        setDragMode(QGraphicsView::ScrollHandDrag);
        setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
        setResizeAnchor(QGraphicsView::AnchorViewCenter);
        setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        setFrameShape(QFrame::NoFrame);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setBackgroundBrush(QColor("#1e1e1e"));
    }

    std::function<void(qreal)> zoom_requested;
    std::function<void()> double_clicked;

protected:
    void wheelEvent(QWheelEvent* event) override {
        if (zoom_requested && event->angleDelta().y() != 0) {
            zoom_requested(event->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15);
            event->accept();
            return;
        }
        QGraphicsView::wheelEvent(event);
    }

    void mouseDoubleClickEvent(QMouseEvent* event) override {
        if (double_clicked && event->button() == Qt::LeftButton) {
            double_clicked();
            event->accept();
            return;
        }
        QGraphicsView::mouseDoubleClickEvent(event);
    }
};

}  // namespace

ImageLightbox::ImageLightbox(const QPixmap& pixmap, const QString& title, QWidget* parent) : QDialog(parent) {
    setObjectName(QStringLiteral("imageLightbox"));
    setAttribute(Qt::WA_StyledBackground, true);
    setWindowTitle(title);
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setModal(true);

    auto* bar = new QFrame(this);
    bar->setObjectName(QStringLiteral("lightboxBar"));
    bar->setFixedHeight(40);

    auto* bar_layout = new QHBoxLayout(bar);
    bar_layout->setContentsMargins(12, 0, 8, 0);
    bar_layout->setSpacing(8);

    auto* title_label = new QLabel(title, bar);
    title_label->setObjectName(QStringLiteral("lightboxTitle"));
    scale_label_ = new QLabel(bar);
    scale_label_->setObjectName(QStringLiteral("lightboxScale"));

    auto* fit_button = new QToolButton(bar);
    fit_button->setObjectName(QStringLiteral("lightboxFitButton"));
    fit_button->setText(QStringLiteral("适应窗口"));
    fit_button->setToolTip(QStringLiteral("适应窗口"));
    fit_button->setCursor(Qt::PointingHandCursor);

    auto* actual_button = new QToolButton(bar);
    actual_button->setObjectName(QStringLiteral("lightboxActualButton"));
    actual_button->setText(QStringLiteral("1:1"));
    actual_button->setToolTip(QStringLiteral("原始大小"));
    actual_button->setCursor(Qt::PointingHandCursor);

    auto* close_button = new QToolButton(bar);
    close_button->setObjectName(QStringLiteral("lightboxCloseButton"));
    close_button->setIcon(QIcon(QStringLiteral(":/resources/icons/svg/close.svg")));
    close_button->setToolTip(QStringLiteral("关闭"));
    close_button->setCursor(Qt::PointingHandCursor);

    bar_layout->addWidget(title_label);
    bar_layout->addStretch();
    bar_layout->addWidget(scale_label_);
    bar_layout->addWidget(fit_button);
    bar_layout->addWidget(actual_button);
    bar_layout->addWidget(close_button);

    auto* lightbox_view = new LightboxView(this);
    view_ = lightbox_view;
    view_->setObjectName(QStringLiteral("lightboxView"));
    auto* scene = new QGraphicsScene(this);
    item_ = scene->addPixmap(pixmap);
    view_->setScene(scene);

    lightbox_view->zoom_requested = [this](qreal factor) { ZoomBy(factor); };
    lightbox_view->double_clicked = [this]() {
        if (fit_mode_) {
            ActualSize();
        } else {
            FitToWindow();
        }
    };

    connect(fit_button, &QToolButton::clicked, this, &ImageLightbox::FitToWindow);
    connect(actual_button, &QToolButton::clicked, this, &ImageLightbox::ActualSize);
    connect(close_button, &QToolButton::clicked, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(bar);
    layout->addWidget(view_, 1);

    QSize target(900, 700);
    if (parent != nullptr) {
        target = parent->window()->size() * 0.9;
        target = target.expandedTo(QSize(640, 480));
    }
    resize(target);
}

void ImageLightbox::FitToWindow() {
    if (item_ == nullptr || item_->pixmap().isNull()) {
        return;
    }
    view_->fitInView(item_, Qt::KeepAspectRatio);
    fit_mode_ = true;
    UpdateScaleLabel();
}

void ImageLightbox::ActualSize() {
    view_->resetTransform();
    view_->centerOn(item_);
    fit_mode_ = false;
    UpdateScaleLabel();
}

void ImageLightbox::ZoomBy(qreal factor) {
    const qreal current = view_->transform().m11();
    const qreal target = qBound(kMinScale, current * factor, kMaxScale);
    if (qFuzzyCompare(current, target)) {
        return;
    }
    view_->scale(target / current, target / current);
    fit_mode_ = false;
    UpdateScaleLabel();
}

void ImageLightbox::UpdateScaleLabel() {
    const qreal scale = view_->transform().m11();
    scale_label_->setText(QStringLiteral("%1%").arg(qRound(scale * 100.0)));
}

void ImageLightbox::resizeEvent(QResizeEvent* event) {
    QDialog::resizeEvent(event);
    if (fit_mode_) {
        FitToWindow();
    }
}

void ImageLightbox::showEvent(QShowEvent* event) {
    QDialog::showEvent(event);
    FitToWindow();
}
