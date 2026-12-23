#ifndef QT_SELF_DEV_KIT_EXPORT_H_
#define QT_SELF_DEV_KIT_EXPORT_H_

#include <QtCore/qglobal.h>

#if defined(QT_SELF_DEV_KIT_LIBRARY)
#define QT_SELF_DEV_KIT_API Q_DECL_EXPORT
#else
#define QT_SELF_DEV_KIT_API Q_DECL_IMPORT
#endif

#endif  // QT_SELF_DEV_KIT_EXPORT_H_
