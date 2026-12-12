#include "tour_bridge.h"

#include "tour_geometry.h"
#include "tour_overlay.h"

#include <QApplication>
#include <QGuiApplication>
#include <QList>
#include <QScreen>
#include <QStringList>
#include <QWidget>

namespace {

constexpr int kMaskMinWidth = 760;
constexpr int kMaskMinHeight = 520;

// 路径规则照 funq：objectName（空则类名），同名兄弟按顺序加 "-序号"，
// 各段用 "::" 拼。这里重写一份，避免把 funq 客户端（CeCILL）的源码卷进来。
QString RawObjectName(QObject* object) {
    QString name = object->objectName();
    if (name.isEmpty() && object->metaObject() != nullptr) {
        name = QString::fromLatin1(object->metaObject()->className());
    }
    return name;
}

QString NameInPath(QObject* object) {
    QString name = RawObjectName(object);
    if (object->parent() != nullptr) {
        int index = 0;
        for (QObject* sibling : object->parent()->children()) {
            if (sibling == object) {
                break;
            }
            if (RawObjectName(sibling) == name) {
                ++index;
            }
        }
        if (index > 0) {
            name = QStringLiteral("%1-%2").arg(name).arg(index);
        }
    }
    name.replace(QStringLiteral("::"), QStringLiteral(":_:"));
    return name;
}

QObject* FindObjectByPath(const QString& path) {
    const QStringList parts = path.split(QStringLiteral("::"));
    if (parts.isEmpty()) {
        return nullptr;
    }

    QObject* found = nullptr;
    for (QWidget* top : QApplication::topLevelWidgets()) {
        if (top != nullptr && NameInPath(top) == parts.at(0)) {
            found = top;
            break;
        }
    }
    for (int i = 1; found != nullptr && i < parts.size(); ++i) {
        QObject* next = nullptr;
        for (QObject* child : found->children()) {
            if (child != nullptr && NameInPath(child) == parts.at(i)) {
                next = child;
                break;
            }
        }
        found = next;
    }
    return found;
}

}  // namespace

TourBridge::TourBridge(QWidget* host) : QWidget(host), host_(host) {
    setObjectName(QStringLiteral("guide-bridge"));
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    resize(0, 0);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    show();
}

TourBridge::~TourBridge() {
    delete overlay_;
}

TourOverlay* TourBridge::EnsureOverlay() {
    if (overlay_ == nullptr && host_ != nullptr) {
        overlay_ = new TourOverlay(host_);
        overlay_->setObjectName(QStringLiteral("guide-bridge-overlay"));
        connect(overlay_, &TourOverlay::CloseRequested, this, [this]() {
            if (overlay_ != nullptr) {
                overlay_->Clear();
                overlay_->hide();
            }
        });
    }
    return overlay_;
}

QVariant TourBridge::showHighlight(const QVariant& params) {
    QVariantMap result;
    if (host_ == nullptr || !host_->isVisible()) {
        result[QStringLiteral("ok")] = false;
        result[QStringLiteral("message")] = QStringLiteral("主窗口尚未显示");
        return result;
    }

    const QVariantMap args = params.toMap();
    const QString path = args.value(QStringLiteral("path")).toString();
    const QString name = args.value(QStringLiteral("name")).toString();

    QWidget* target = nullptr;
    if (!name.isEmpty()) {
        target = host_->findChild<QWidget*>(name);
    } else {
        target = qobject_cast<QWidget*>(FindObjectByPath(path));
    }
    if (target == nullptr) {
        result[QStringLiteral("ok")] = false;
        result[QStringLiteral("message")] = QStringLiteral("找不到目标控件: %1").arg(name.isEmpty() ? path : name);
        return result;
    }
    if (!target->isVisible() || target->size().isEmpty()) {
        result[QStringLiteral("ok")] = false;
        result[QStringLiteral("message")] = QStringLiteral("目标不可见或尺寸为空，无法高亮");
        return result;
    }

    TourOverlay* overlay = EnsureOverlay();
    if (overlay == nullptr) {
        result[QStringLiteral("ok")] = false;
        result[QStringLiteral("message")] = QStringLiteral("遮罩创建失败");
        return result;
    }

    const QRect host_global(host_->mapToGlobal(QPoint(0, 0)), host_->size());
    QRect screen_rect;
    if (host_->screen() != nullptr) {
        screen_rect = host_->screen()->availableGeometry();
    }
    const QRect mask = PlaceMask(host_global, QSize(kMaskMinWidth, kMaskMinHeight), screen_rect);
    overlay->setGeometry(mask);
    overlay->show();
    overlay->raise();

    const QRect target_global(target->mapToGlobal(QPoint(0, 0)), target->size());
    overlay->SetAnchors({target_global.translated(-mask.topLeft())});
    overlay->SetContent(args.value(QStringLiteral("title")).toString(), args.value(QStringLiteral("text")).toString(),
                        0, 1, false, false);
    overlay->SetPassive(true);

    // 矩形拆成整数键返回：QVariant 里直接塞 QRect 时 funq 的 JSON 编码会失败，
    // 表现是客户端收不到响应（服务端直接关连接）
    QVariantMap rect;
    rect[QStringLiteral("x")] = target_global.x();
    rect[QStringLiteral("y")] = target_global.y();
    rect[QStringLiteral("width")] = target_global.width();
    rect[QStringLiteral("height")] = target_global.height();
    QVariantMap overlay_rect;
    overlay_rect[QStringLiteral("x")] = mask.x();
    overlay_rect[QStringLiteral("y")] = mask.y();
    overlay_rect[QStringLiteral("width")] = mask.width();
    overlay_rect[QStringLiteral("height")] = mask.height();

    result[QStringLiteral("ok")] = true;
    result[QStringLiteral("message")] = QStringLiteral("ok");
    result[QStringLiteral("rect")] = rect;
    result[QStringLiteral("overlay")] = overlay_rect;
    return result;
}

QVariant TourBridge::hideHighlight(const QVariant& params) {
    Q_UNUSED(params);
    if (overlay_ != nullptr) {
        overlay_->Clear();
        overlay_->hide();
    }
    QVariantMap result;
    result[QStringLiteral("ok")] = true;
    return result;
}
