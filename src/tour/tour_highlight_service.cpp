#include "tour_highlight_service.h"

#include "tour_highlight_presenter.h"
#include "tour_highlight_request.h"
#include "tour_target_resolver.h"

#include <QDebug>
#include <QList>
#include <QPointer>
#include <QRect>
#include <QString>
#include <QTabBar>
#include <QVariant>
#include <QVariantMap>
#include <QWidget>

namespace {

QVariantMap ErrorResult(const QString& message) {
    QVariantMap result;
    result[QStringLiteral("ok")] = false;
    result[QStringLiteral("message")] = message;
    return result;
}

QString TargetLabel(const TourHighlightTarget& target) {
    return target.kind == TourTargetKind::kName ? QStringLiteral("name:%1").arg(target.value) : target.value;
}

QString RectText(const QRect& rect) {
    return QStringLiteral("%1,%2 %3x%4").arg(rect.x()).arg(rect.y()).arg(rect.width()).arg(rect.height());
}

}  // namespace

TourHighlightService::TourHighlightService(const TourTargetResolver& resolver, TourHighlightPresenter& presenter)
    : resolver_(resolver), presenter_(presenter) {}

QVariantMap TourHighlightService::ShowHighlight(const QVariantMap& args) {
    if (!presenter_.IsReady()) {
        return ErrorResult(QStringLiteral("演示层尚未就绪"));
    }

    TourHighlightRequest request;
    QString parse_error;
    if (!ParseTourHighlightRequest(args, &request, &parse_error)) {
        return ErrorResult(parse_error);
    }

    const TourHighlightTarget anchor_spec = request.targets.first();
    QWidget* anchor = resolver_.Resolve(anchor_spec);
    if (anchor == nullptr) {
        const QString message = QStringLiteral("找不到目标控件（路径要写成 funq 那种完整路径，或给 name）: %1")
                                    .arg(TargetLabel(anchor_spec));
        qWarning() << "引导桥接：" << message;
        return ErrorResult(message);
    }

    // 不可见的控件几何未初始化，宁可报失败也不要画假框
    if (!anchor->isVisible() || anchor->size().isEmpty()) {
        return ErrorResult(QStringLiteral("目标不可见或尺寸为空，不给高亮: %1").arg(TargetLabel(anchor_spec)));
    }

    QList<QWidget*> extras;
    const QWidget* anchor_window = anchor->window();
    for (int i = 1; i < request.targets.size(); ++i) {
        const TourHighlightTarget& spec = request.targets.at(i);
        QWidget* extra = resolver_.Resolve(spec);
        if (extra == nullptr) {
            return ErrorResult(QStringLiteral("第 %1 个额外靶找不到控件: %2").arg(i).arg(TargetLabel(spec)));
        }
        if (!extra->isVisible() || extra->size().isEmpty()) {
            return ErrorResult(QStringLiteral("第 %1 个额外靶不可见或尺寸为空: %2").arg(i).arg(TargetLabel(spec)));
        }
        if (extra->window() != anchor_window) {
            return ErrorResult(
                QStringLiteral("第 %1 个额外靶与锚点不在同一个窗口里: %2").arg(i).arg(TargetLabel(spec)));
        }
        extras.append(extra);
    }

    // 被动模式：只显示、不交互，推进全由外部脚本给
    presenter_.SetPassiveMode(true);

    if (request.tab_index >= 0) {
        QTabBar* bar = qobject_cast<QTabBar*>(anchor);
        if (bar == nullptr) {
            return ErrorResult(QStringLiteral("给了 tab，但目标不是页签条: %1").arg(TargetLabel(anchor_spec)));
        }
        if (request.tab_index >= bar->count()) {
            return ErrorResult(
                QStringLiteral("页签下标越界：%1 只有 %2 个页签").arg(TargetLabel(anchor_spec)).arg(bar->count()));
        }
        const QRect tab_rect = bar->tabRect(request.tab_index);
        if (tab_rect.isEmpty()) {
            return ErrorResult(QStringLiteral("第 %1 个页签的矩形是空的（它被藏起来了？）: %2")
                                   .arg(request.tab_index)
                                   .arg(TargetLabel(anchor_spec)));
        }
        QList<QRect> extra_rects;
        for (QWidget* extra : extras) {
            extra_rects.append(QRect(extra->mapToGlobal(QPoint(0, 0)), extra->size()));
        }
        const QRect global_tab(bar->mapToGlobal(tab_rect.topLeft()), tab_rect.size());
        if (!presenter_.ShowRect(bar->window(), global_tab, extra_rects, request.title, request.text)) {
            return ErrorResult(QStringLiteral("演示层尚未就绪"));
        }
    } else if (!presenter_.ShowWidget(anchor, extras, request.title, request.text)) {
        return ErrorResult(QStringLiteral("演示层尚未就绪"));
    }

    if (request.countdown_seconds > 0) {
        presenter_.ShowCountdown(request.countdown_seconds);
    }

    const QRect rect = presenter_.HighlightRect();
    const QRect overlay = presenter_.OverlayGeometry();
    QVariantMap result;
    result[QStringLiteral("ok")] = true;
    result[QStringLiteral("message")] = QStringLiteral("高亮 %1").arg(TargetLabel(anchor_spec));
    result[QStringLiteral("count")] = presenter_.HighlightCount();
    result[QStringLiteral("rect")] = RectText(rect);
    result[QStringLiteral("overlay")] = RectText(overlay);
    QWidget* host_window = anchor->window();
    result[QStringLiteral("host")] =
        host_window == nullptr
            ? QStringLiteral("(无)")
            : QStringLiteral("%1 %2,%3 %4x%5")
                  .arg(host_window->objectName().isEmpty() ? QString::fromLatin1(host_window->metaObject()->className())
                                                           : host_window->objectName())
                  .arg(host_window->mapToGlobal(QPoint(0, 0)).x())
                  .arg(host_window->mapToGlobal(QPoint(0, 0)).y())
                  .arg(host_window->width())
                  .arg(host_window->height());
    return result;
}

QVariantMap TourHighlightService::HideHighlight() {
    if (!presenter_.IsReady()) {
        return ErrorResult(QStringLiteral("演示层尚未就绪"));
    }
    presenter_.Clear();
    QVariantMap result;
    result[QStringLiteral("ok")] = true;
    result[QStringLiteral("message")] = QStringLiteral("已清除高亮");
    return result;
}
