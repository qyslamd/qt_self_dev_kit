#ifndef QSDK_GALLERY_APP_ENV_H_
#define QSDK_GALLERY_APP_ENV_H_

#include <QString>
#include <QtGlobal>

// 新的应用程序使用 QSDK_* 环境变量；过渡期兼容旧的 QWIDGET_* 名字
inline QString FunqEnableEnvValue() {
    const QString value = qEnvironmentVariable("QSDK_FUNQ").trimmed();
    return value.isEmpty() ? qEnvironmentVariable("QWIDGET_FUNQ").trimmed() : value;
}

inline int FunqPortEnvValue() {
    const int port = qEnvironmentVariableIntValue("QSDK_FUNQ_PORT");
    return port > 0 ? port : qEnvironmentVariableIntValue("QWIDGET_FUNQ_PORT");
}

inline QString FunqPythonEnvValue() {
    const QString value = qEnvironmentVariable("QSDK_FUNQ_PYTHON").trimmed();
    return value.isEmpty() ? qEnvironmentVariable("QWIDGET_FUNQ_PYTHON").trimmed() : value;
}

#endif  // QSDK_GALLERY_APP_ENV_H_
