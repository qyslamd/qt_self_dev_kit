#include "mainwindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QGuiApplication>
#include <QString>

namespace {

void LoadStyleSheet() {
    QFile style(QStringLiteral(":/style.qss"));
    if (!style.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }
    qApp->setStyleSheet(QString::fromUtf8(style.readAll()));
}

}  // namespace

int main(int argc, char* argv[]) {
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif
    // 原生无边框窗口要求兄弟控件不各自创建原生句柄
    QCoreApplication::setAttribute(Qt::AA_DontCreateNativeWidgetSiblings);

    QApplication app(argc, argv);
    LoadStyleSheet();

    MainWindow window;
    window.show();

    return app.exec();
}
