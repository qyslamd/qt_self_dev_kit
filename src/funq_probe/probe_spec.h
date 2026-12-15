#ifndef QWIDGET_NEW_UI_FUNQ_PROBE_PROBE_SPEC_H_
#define QWIDGET_NEW_UI_FUNQ_PROBE_PROBE_SPEC_H_

#include <QProcessEnvironment>
#include <QString>
#include <QStringList>

namespace funq_probe {

// 一次外部探针进程的启动参数；库不关心脚本内容、端口和解释器来源
struct Spec {
    QString program;
    QStringList arguments;
    QProcessEnvironment env;
    int timeout_ms = 180 * 1000;
};

}  // namespace funq_probe

#endif  // QWIDGET_NEW_UI_FUNQ_PROBE_PROBE_SPEC_H_
