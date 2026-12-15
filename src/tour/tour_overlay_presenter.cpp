#include "tour_overlay_presenter.h"

#include "tour_overlay.h"

TourOverlayPresenter::TourOverlayPresenter(TourOverlay* overlay) : overlay_(overlay) {}

bool TourOverlayPresenter::IsReady() const {
    return overlay_ != nullptr;
}

void TourOverlayPresenter::SetPassiveMode(bool passive) {
    if (overlay_ != nullptr) {
        overlay_->setPassiveMode(passive);
    }
}

bool TourOverlayPresenter::ShowWidget(QWidget* anchor, const QList<QWidget*>& extras, const QString& title,
                                      const QString& text) {
    if (overlay_ == nullptr || anchor == nullptr) {
        return false;
    }
    overlay_->showHighlight(anchor, title, text, extras);
    return true;
}

bool TourOverlayPresenter::ShowRect(QWidget* host, const QRect& global_rect, const QList<QRect>& extra_rects,
                                    const QString& title, const QString& text) {
    if (overlay_ == nullptr || host == nullptr) {
        return false;
    }
    overlay_->showHighlightRect(host, global_rect, title, text, extra_rects);
    return true;
}

void TourOverlayPresenter::ShowCountdown(int seconds) {
    if (overlay_ != nullptr) {
        overlay_->showCountdown(seconds);
    }
}

void TourOverlayPresenter::Clear() {
    if (overlay_ != nullptr) {
        overlay_->clearHighlight();
    }
}

QRect TourOverlayPresenter::HighlightRect() const {
    return overlay_ != nullptr ? overlay_->highlightRect() : QRect();
}

int TourOverlayPresenter::HighlightCount() const {
    return overlay_ != nullptr ? overlay_->highlightCount() : 0;
}

QRect TourOverlayPresenter::OverlayGeometry() const {
    return overlay_ != nullptr ? overlay_->geometry() : QRect();
}
