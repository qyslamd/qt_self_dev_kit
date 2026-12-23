#ifndef QWIDGET_NEW_UI_TOUR_TOUR_OVERLAY_PRESENTER_H_
#define QWIDGET_NEW_UI_TOUR_TOUR_OVERLAY_PRESENTER_H_

#include "qt_self_dev_kit_export.h"
#include "tour_highlight_presenter.h"

class TourOverlay;

// 用 TourOverlay 实现展示端口；overlay 的生命周期由调用方（TourController）持有
class QT_SELF_DEV_KIT_API TourOverlayPresenter : public TourHighlightPresenter {
public:
    explicit TourOverlayPresenter(TourOverlay* overlay);

    bool IsReady() const override;
    void SetPassiveMode(bool passive) override;
    bool ShowWidget(QWidget* anchor, const QList<QWidget*>& extras, const QString& title, const QString& text) override;
    bool ShowRect(QWidget* host, const QRect& global_rect, const QList<QRect>& extra_rects, const QString& title,
                  const QString& text) override;
    void ShowCountdown(int seconds) override;
    void Clear() override;
    QRect HighlightRect() const override;
    int HighlightCount() const override;
    QRect OverlayGeometry() const override;

private:
    TourOverlay* overlay_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_TOUR_TOUR_OVERLAY_PRESENTER_H_
