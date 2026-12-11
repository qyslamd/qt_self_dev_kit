#include "common/common.h"

#include <QApplication>
#include <QLabel>
#include <string>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    const std::string version = common::version_string();
    QLabel window(QString::fromStdString("hello from skeleton, version " + version));
    window.setWindowTitle("qwidget_new_ui");
    window.resize(480, 240);
    window.show();

    return app.exec();
}
