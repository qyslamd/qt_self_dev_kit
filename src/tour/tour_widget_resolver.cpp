#include "tour_widget_resolver.h"

#include <QApplication>
#include <QList>
#include <QString>
#include <QStringList>
#include <QWidget>

namespace {

QString RawObjectName(QObject* object) {
    QString name = object->objectName();
    if (name.isEmpty() && object->metaObject() != nullptr) {
        name = QString::fromLatin1(object->metaObject()->className());
    }
    return name;
}

QString NameInPath(QObject* object) {
    QString name = RawObjectName(object);

    const QObject* parent = object->parent();
    if (parent != nullptr) {
        int index = 0;
        for (QObject* sibling : parent->children()) {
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

    // "::" 是路径分隔符，名字里若含它就转义掉（与 funq 一致）
    name.replace(QStringLiteral("::"), QStringLiteral(":_:"));
    return name;
}

}  // namespace

TourWidgetResolver::TourWidgetResolver(QWidget* host) : host_(host) {}

QWidget* TourWidgetResolver::Resolve(const TourHighlightTarget& target) const {
    switch (target.kind) {
    case TourTargetKind::kPath:
        return ResolvePath(target.value);
    case TourTargetKind::kName:
        return ResolveName(target.value);
    }
    return nullptr;
}

QWidget* TourWidgetResolver::ResolvePath(const QString& path) const {
    const QStringList parts = path.split(QStringLiteral("::"));
    if (parts.isEmpty()) {
        return nullptr;
    }

    QObject* found = nullptr;
    const QWidgetList tops = QApplication::topLevelWidgets();
    for (QWidget* widget : tops) {
        if (widget != nullptr && NameInPath(widget) == parts.at(0)) {
            found = widget;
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
    return qobject_cast<QWidget*>(found);
}

QWidget* TourWidgetResolver::ResolveName(const QString& name) const {
    if (name.isEmpty()) {
        return nullptr;
    }
    if (host_ != nullptr) {
        if (QWidget* found = host_->findChild<QWidget*>(name)) {
            return found;
        }
    }
    const QWidgetList tops = QApplication::topLevelWidgets();
    for (QWidget* widget : tops) {
        if (widget == nullptr) {
            continue;
        }
        if (widget->objectName() == name) {
            return widget;
        }
        if (QWidget* found = widget->findChild<QWidget*>(name)) {
            return found;
        }
    }
    return nullptr;
}
