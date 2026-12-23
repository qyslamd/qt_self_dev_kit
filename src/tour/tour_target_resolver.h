#ifndef QWIDGET_NEW_UI_TOUR_TOUR_TARGET_RESOLVER_H_
#define QWIDGET_NEW_UI_TOUR_TOUR_TARGET_RESOLVER_H_

#include "qt_self_dev_kit_export.h"
#include "tour_highlight_request.h"

class QWidget;

// 把外部请求里的目标描述解析成控件；具体写法由实现决定（路径 / 名称）
class QT_SELF_DEV_KIT_API TourTargetResolver {
public:
    virtual ~TourTargetResolver() = default;
    virtual QWidget* Resolve(const TourHighlightTarget& target) const = 0;
};

#endif  // QWIDGET_NEW_UI_TOUR_TOUR_TARGET_RESOLVER_H_
