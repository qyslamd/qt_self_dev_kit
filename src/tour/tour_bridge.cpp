#include "tour_bridge.h"

#include "tour_highlight_presenter.h"
#include "tour_highlight_service.h"
#include "tour_target_resolver.h"

#include <QVariantMap>

TourBridge::TourBridge(std::unique_ptr<TourTargetResolver> resolver, std::unique_ptr<TourHighlightPresenter> presenter,
                       QWidget* parent)
    : QWidget(parent),
      resolver_(std::move(resolver)),
      presenter_(std::move(presenter)),
      service_(std::make_unique<TourHighlightService>(*resolver_, *presenter_)) {
    // show() 不能省：funq 客户端等控件 visible 才返回。0 尺寸 + 不挡鼠标，
    // 它只是 funq 的寻址落脚点（objectName 是脚本的锚点）
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    setObjectName(QStringLiteral("tourBridge"));
    resize(0, 0);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    show();
}

TourBridge::~TourBridge() = default;

QVariant TourBridge::showHighlight(const QVariant& params) {
    return service_->ShowHighlight(params.toMap());
}

QVariant TourBridge::hideHighlight(const QVariant& params) {
    Q_UNUSED(params);
    return service_->HideHighlight();
}
