#include "mainwindow.h"
#include "style/style_sheet.h"

#if defined(APP_FUNQ_EMBED)
#include "funq_embed/funq_embed.h"
#endif

#include <QApplication>
#include <QCoreApplication>
#include <QGuiApplication>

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
    ApplyStyleSheet(app, ResolveThemeId(), QString(), ResolveAccentHex());

#if defined(APP_FUNQ_EMBED)
    // UI 测试入口：只监听回环，默认关闭；测试脚本用 QWIDGET_FUNQ_PORT 指定端口
    if (qEnvironmentVariable("QWIDGET_FUNQ") == QLatin1String("1")) {
        const int funq_port = qEnvironmentVariableIntValue("QWIDGET_FUNQ_PORT");
        funq_embed::Start(funq_port > 0 ? funq_port : 9001);
    }
#endif

    MainWindow window;
    window.show();

    return app.exec();
}
