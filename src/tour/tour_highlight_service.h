#ifndef QWIDGET_NEW_UI_TOUR_TOUR_HIGHLIGHT_SERVICE_H_
#define QWIDGET_NEW_UI_TOUR_TOUR_HIGHLIGHT_SERVICE_H_

#include "qt_self_dev_kit_export.h"

#include <QVariantMap>

class TourHighlightPresenter;
class TourTargetResolver;

// 外部高亮的应用服务：解析请求、找靶、校验可见性/窗口一致性、交给展示端口，
// 并组装返回值。依赖解析器与展示端口的抽象，可单测替换。
class QT_SELF_DEV_KIT_API TourHighlightService {
public:
    TourHighlightService(const TourTargetResolver& resolver, TourHighlightPresenter& presenter);

    QVariantMap ShowHighlight(const QVariantMap& args);
    QVariantMap HideHighlight();

private:
    const TourTargetResolver& resolver_;
    TourHighlightPresenter& presenter_;
};

#endif  // QWIDGET_NEW_UI_TOUR_TOUR_HIGHLIGHT_SERVICE_H_
