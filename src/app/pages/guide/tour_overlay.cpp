#include "tour_overlay.h"

#include "tour_bubble.h"
#include "tour_geometry.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QResizeEvent>
#include <QVariantAnimation>

namespace {

constexpr int kHoleMargin = 10;
constexpr int kBubbleGap = 12;
constexpr int kAnimationMs = 260;

}  // namespace

TourOverlay::TourOverlay(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("tour-overlay"));
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::NoDropShadowWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(false);

    bubble_ = new TourBubble(this);
    bubble_->hide();
    connect(bubble_, &TourBubble::PrevRequested, this, &TourOverlay::PrevRequested);
    connect(bubble_, &TourBubble::NextRequested, this, &TourOverlay::NextRequested);
    connect(bubble_, &TourBubble::SkipRequested, this, &TourOverlay::CloseRequested);

    anchor_animation_ = new QVariantAnimation(this);
    anchor_animation_->setDuration(kAnimationMs);
    anchor_animation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(anchor_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        shown_anchor_ = value.toRect();
        update();
    });
}

void TourOverlay::SetAnchors(const QList<QRect>& anchors) {
    anchors_ = anchors;
    const QRect target = anchors_.isEmpty() ? QRect() : anchors_.first();

    anchor_animation_->stop();
    if (!isVisible() || !shown_anchor_.isValid()) {
        shown_anchor_ = target;
        update();
    } else {
        anchor_animation_->setStartValue(shown_anchor_);
        anchor_animation_->setEndValue(target);
        anchor_animation_->start();
    }

    bubble_->show();
    UpdateBubblePlacement();
}

void TourOverlay::SetContent(const QString& title, const QString& text, int index, int total, bool can_prev,
                             bool is_last) {
    bubble_->SetContent(title, text, index, total, can_prev, is_last);
    bubble_->show();
    UpdateBubblePlacement();
}

void TourOverlay::SetPassive(bool passive) {
    bubble_->SetPassive(passive);
    UpdateBubblePlacement();
}

void TourOverlay::Clear() {
    anchor_animation_->stop();
    anchors_.clear();
    shown_anchor_ = QRect();
    bubble_->hide();
    update();
}

QList<QRect> TourOverlay::TargetRects() const {
    QList<QRect> rects;
    if (shown_anchor_.isValid()) {
        rects.append(shown_anchor_);
    }
    for (int i = 1; i < anchors_.size(); ++i) {
        if (anchors_.at(i).isValid()) {
            rects.append(anchors_.at(i));
        }
    }
    return rects;
}

void TourOverlay::UpdateBubblePlacement() {
    if (!bubble_->isVisible()) {
        return;
    }
    const QRect anchor = anchors_.isEmpty() ? QRect() : anchors_.first();
    const QSize bubble_size = bubble_->sizeHint();
    const BubblePlacement placement = PlaceBubble(anchor, bubble_size, size(), kBubbleGap);
    bubble_->move(placement.top_left);
    bubble_->raise();
}

void TourOverlay::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QPainterPath dim;
    dim.addRect(rect());
    for (const QRect& target : TargetRects()) {
        QPainterPath hole;
        hole.addRoundedRect(QRectF(target).adjusted(-kHoleMargin, -kHoleMargin, kHoleMargin, kHoleMargin), 12, 12);
        dim = dim.subtracted(hole);
    }
    painter.fillPath(dim, QColor(0, 0, 0, 150));

    // 洞口虚线框：提示“这里是本步要看的地方”
    QPen border(QColor(255, 255, 255, 200), 2, Qt::DashLine);
    painter.setPen(border);
    painter.setBrush(Qt::NoBrush);
    for (const QRect& target : TargetRects()) {
        painter.drawRoundedRect(QRectF(target).adjusted(-kHoleMargin, -kHoleMargin, kHoleMargin, kHoleMargin), 12, 12);
    }
}

void TourOverlay::mousePressEvent(QMouseEvent* event) {
    for (const QRect& target : TargetRects()) {
        if (target.adjusted(-kHoleMargin, -kHoleMargin, kHoleMargin, kHoleMargin).contains(event->pos())) {
            event->accept();
            return;
        }
    }
    // 点空白 = 退出引导
    emit CloseRequested();
    event->accept();
}

void TourOverlay::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    UpdateBubblePlacement();
}
