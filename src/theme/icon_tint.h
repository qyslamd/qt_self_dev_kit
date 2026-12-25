#ifndef QWIDGET_NEW_UI_SHARED_ICON_TINT_H_
#define QWIDGET_NEW_UI_SHARED_ICON_TINT_H_

#include "qt_self_dev_kit_export.h"

#include <QColor>
#include <QIcon>
#include <QPixmap>
#include <QSize>

// 图标染色公共入口：保留源图 alpha 作为蒙版并填入指定颜色，尺寸与 DPR 不变
QT_SELF_DEV_KIT_API QPixmap TintPixmap(const QPixmap& source, const QColor& tint);

// 按逻辑尺寸与 DPR 从任意 QIcon 取图后染色，供自绘控件使用
QT_SELF_DEV_KIT_API QPixmap TintedIconPixmap(const QIcon& icon, const QColor& tint, const QSize& logical_size,
                                             qreal device_pixel_ratio = 1.0);

#endif  // QWIDGET_NEW_UI_SHARED_ICON_TINT_H_
