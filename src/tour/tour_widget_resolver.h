#ifndef QWIDGET_NEW_UI_TOUR_TOUR_WIDGET_RESOLVER_H_
#define QWIDGET_NEW_UI_TOUR_TOUR_WIDGET_RESOLVER_H_

#include "qt_self_dev_kit_export.h"
#include "tour_target_resolver.h"

class QWidget;

// 默认解析器：路径按 funq 的 ObjectPath 规则（objectName 为空退到类名，
// 同名兄弟加 "-序号"，各段 "::" 拼接）；名称按 objectName 在宿主下递归查找。
// 路径规则自己重写一份，不拷 funq 的 CeCILL 源码。
class QT_SELF_DEV_KIT_API TourWidgetResolver : public TourTargetResolver {
public:
    explicit TourWidgetResolver(QWidget* host = nullptr);

    QWidget* Resolve(const TourHighlightTarget& target) const override;

private:
    QWidget* ResolvePath(const QString& path) const;
    QWidget* ResolveName(const QString& name) const;

    QWidget* host_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_TOUR_TOUR_WIDGET_RESOLVER_H_
