#include "tour_style.h"

#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QtDebug>

namespace {

const char kStyleSheetPath[] = ":/resources/styles/tour_default.qss";

TourStyle::TokenReplacer& Replacer() {
    static TourStyle::TokenReplacer replacer;
    return replacer;
}

QString ReadStyleSheetText() {
    QFile file(QString::fromLatin1(kStyleSheetPath));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

}  // namespace

// 静态库里的 qrc 符号没人引用就不会被链进来，这里是那个引用。必须在全局
// 作用域：Q_INIT_RESOURCE 展开后调的是 rcc 生成的全局函数
static void InitTourResources() {
    Q_INIT_RESOURCE(tour_res);
}

QString TourStyle::styleSheet() {
    static const bool initialized = (InitTourResources(), true);
    Q_UNUSED(initialized);
    return ReadStyleSheetText();
}

void TourStyle::setTokenReplacer(TokenReplacer replacer) {
    Replacer() = std::move(replacer);
}

QString TourStyle::styledSheet() {
    const QString own = styleSheet();
    if (own.isEmpty()) {
        return QString();
    }
    return Replacer() ? Replacer()(own) : own;
}

void TourStyle::ensureApplied() {
    static bool applied = false;
    if (applied) {
        return;
    }

    QApplication* app = qobject_cast<QApplication*>(QCoreApplication::instance());
    if (app == nullptr) {
        return;  // 不记账，等下一次有机会再试
    }

    const QString styled = styledSheet();
    if (styled.isEmpty()) {
        qWarning() << "引导样式表读取失败，引导界面将无样式：" << kStyleSheetPath;
        return;
    }

    // 追加而非覆盖：宿主可能已经设过自己的样式表
    app->setStyleSheet(app->styleSheet() + QLatin1Char('\n') + styled);
    applied = true;
}
