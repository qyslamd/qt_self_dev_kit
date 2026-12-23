#ifndef QWIDGET_NEW_UI_TOUR_TOUR_HIGHLIGHT_REQUEST_H_
#define QWIDGET_NEW_UI_TOUR_TOUR_HIGHLIGHT_REQUEST_H_

#include "qt_self_dev_kit_export.h"

#include <QList>
#include <QString>
#include <QVariantMap>

// 外部高亮请求的目标写法：完整对象路径（funq 风格）或 objectName
enum class TourTargetKind {
    kPath,
    kName,
};

struct TourHighlightTarget {
    TourTargetKind kind = TourTargetKind::kPath;
    QString value;
};

// 一次外部高亮请求：第一项是锚点，其余是一起框住的额外靶
struct TourHighlightRequest {
    QList<TourHighlightTarget> targets;
    QString title;
    QString text;
    int tab_index = -1;         // >=0 时锚点必须是 QTabBar，高亮第 N 个页签
    int countdown_seconds = 0;  // >0 时在气泡上走一条不推进流程的倒计时
};

// 把 funq 传来的 QVariantMap 解析成请求；失败时返回 false 并填 error
QT_SELF_DEV_KIT_API bool ParseTourHighlightRequest(const QVariantMap& args, TourHighlightRequest* out, QString* error);

#endif  // QWIDGET_NEW_UI_TOUR_TOUR_HIGHLIGHT_REQUEST_H_
