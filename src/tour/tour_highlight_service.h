#ifndef QWIDGET_NEW_UI_TOUR_TOUR_HIGHLIGHT_SERVICE_H_
#define QWIDGET_NEW_UI_TOUR_TOUR_HIGHLIGHT_SERVICE_H_

#include "qt_self_dev_kit_export.h"

#include <QVariantMap>

class TourOverlay;
class TourWidgetResolver;

// 外部高亮的应用服务：解析请求、找靶、校验可见性/窗口一致性、交给 TourOverlay，
// 并组装返回值。
class QT_SELF_DEV_KIT_API TourHighlightService {
public:
    TourHighlightService(const TourWidgetResolver& resolver, TourOverlay* overlay);

    QVariantMap ShowHighlight(const QVariantMap& args);
    QVariantMap HideHighlight();

private:
    const TourWidgetResolver& resolver_;
    TourOverlay* overlay_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_TOUR_TOUR_HIGHLIGHT_SERVICE_H_
