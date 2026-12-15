#include "tour_highlight_request.h"

#include <QDebug>
#include <QStringList>

bool ParseTourHighlightRequest(const QVariantMap& args, TourHighlightRequest* out, QString* error) {
    if (out == nullptr) {
        if (error != nullptr) {
            *error = QStringLiteral("内部错误：请求输出为空");
        }
        return false;
    }

    TourHighlightRequest request;
    request.title = args.value(QStringLiteral("title")).toString();
    request.text = args.value(QStringLiteral("text")).toString();
    request.tab_index = args.value(QStringLiteral("tab"), -1).toInt();
    request.countdown_seconds = args.value(QStringLiteral("countdown"), 0).toInt();

    const QString path = args.value(QStringLiteral("path")).toString();
    const QStringList paths = args.value(QStringLiteral("paths")).toStringList();
    const QString name = args.value(QStringLiteral("name")).toString();

    if (!paths.isEmpty()) {
        if (!path.isEmpty()) {
            qWarning() << "引导桥接：path 与 paths 同时给了，按 paths 处理";
        }
        for (const QString& item : paths) {
            request.targets.append(TourHighlightTarget{TourTargetKind::kPath, item});
        }
    } else if (!path.isEmpty()) {
        request.targets.append(TourHighlightTarget{TourTargetKind::kPath, path});
    } else if (!name.isEmpty()) {
        request.targets.append(TourHighlightTarget{TourTargetKind::kName, name});
    }

    if (request.targets.isEmpty()) {
        if (error != nullptr) {
            *error = QStringLiteral("缺少目标：需要 path、paths 或 name");
        }
        return false;
    }

    *out = request;
    return true;
}
