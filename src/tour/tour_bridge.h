#ifndef QWIDGET_NEW_UI_TOUR_TOUR_BRIDGE_H_
#define QWIDGET_NEW_UI_TOUR_TOUR_BRIDGE_H_

#include "qt_self_dev_kit_export.h"

#include <QVariant>
#include <QWidget>
#include <memory>

class TourHighlightService;
class TourOverlay;
class TourWidgetResolver;

// 外部高亮桥接只做协议适配：funq 的 call_slot 进出 QVariant，内部交给
// TourHighlightService；host 用于按 objectName 查找目标控件，overlay 负责展示。
class QT_SELF_DEV_KIT_API TourBridge : public QWidget {
    Q_OBJECT
public:
    TourBridge(QWidget* host, TourOverlay* overlay, QWidget* parent = nullptr);
    ~TourBridge() override;

    Q_INVOKABLE QVariant showHighlight(const QVariant& params);
    Q_INVOKABLE QVariant hideHighlight(const QVariant& params);

private:
    std::unique_ptr<TourWidgetResolver> resolver_;
    std::unique_ptr<TourHighlightService> service_;
};

#endif  // QWIDGET_NEW_UI_TOUR_TOUR_BRIDGE_H_
