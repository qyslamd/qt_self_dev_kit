#ifndef QWIDGET_NEW_UI_TOUR_TOUR_HIGHLIGHT_PRESENTER_H_
#define QWIDGET_NEW_UI_TOUR_TOUR_HIGHLIGHT_PRESENTER_H_

#include "qt_self_dev_kit_export.h"

#include <QList>
#include <QRect>
#include <QString>

class QWidget;

// 高亮的展示端口：服务层只认这几个操作，不知道底下用的是 TourOverlay
class QT_SELF_DEV_KIT_API TourHighlightPresenter {
public:
    virtual ~TourHighlightPresenter() = default;

    virtual bool IsReady() const = 0;
    virtual void SetPassiveMode(bool passive) = 0;
    virtual bool ShowWidget(QWidget* anchor, const QList<QWidget*>& extras, const QString& title,
                            const QString& text) = 0;
    virtual bool ShowRect(QWidget* host, const QRect& global_rect, const QList<QRect>& extra_rects,
                          const QString& title, const QString& text) = 0;
    virtual void ShowCountdown(int seconds) = 0;
    virtual void Clear() = 0;
    virtual QRect HighlightRect() const = 0;
    virtual int HighlightCount() const = 0;
    virtual QRect OverlayGeometry() const = 0;
};

#endif  // QWIDGET_NEW_UI_TOUR_TOUR_HIGHLIGHT_PRESENTER_H_
