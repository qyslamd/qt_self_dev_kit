#ifndef QWIDGET_NEW_UI_APP_FUNQ_DEMO_DEMO_SPEC_H_
#define QWIDGET_NEW_UI_APP_FUNQ_DEMO_DEMO_SPEC_H_

#include <QProcessEnvironment>
#include <QString>
#include <QStringList>

namespace funq_demo {

// 一次一键演示脚本的启动参数；不关心脚本内容、端口和解释器来源
struct Spec {
    QString program;
    QStringList arguments;
    QProcessEnvironment env;
    int timeout_ms = 180 * 1000;
};

}  // namespace funq_demo

#endif  // QWIDGET_NEW_UI_APP_FUNQ_DEMO_DEMO_SPEC_H_
