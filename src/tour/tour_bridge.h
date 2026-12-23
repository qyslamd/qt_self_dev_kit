#ifndef QWIDGET_NEW_UI_TOUR_TOUR_BRIDGE_H_
#define QWIDGET_NEW_UI_TOUR_TOUR_BRIDGE_H_

#include "qt_self_dev_kit_export.h"

#include <QVariant>
#include <QWidget>
#include <memory>

class TourHighlightPresenter;
class TourHighlightService;
class TourTargetResolver;

// 外部高亮桥接只做协议适配：funq 的 call_slot 进出 QVariant，内部交给
// TourHighlightService；路径解析和遮罩展示分别由注入的接口实现。
class QT_SELF_DEV_KIT_API TourBridge : public QWidget {
    Q_OBJECT
public:
    TourBridge(std::unique_ptr<TourTargetResolver> resolver, std::unique_ptr<TourHighlightPresenter> presenter,
               QWidget* parent = nullptr);
    ~TourBridge() override;

    Q_INVOKABLE QVariant showHighlight(const QVariant& params);
    Q_INVOKABLE QVariant hideHighlight(const QVariant& params);

private:
    std::unique_ptr<TourTargetResolver> resolver_;
    std::unique_ptr<TourHighlightPresenter> presenter_;
    std::unique_ptr<TourHighlightService> service_;
};

#endif  // QWIDGET_NEW_UI_TOUR_TOUR_BRIDGE_H_
