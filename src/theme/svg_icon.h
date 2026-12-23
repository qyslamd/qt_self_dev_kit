#ifndef QWIDGET_NEW_UI_SHARED_SVG_ICON_H_
#define QWIDGET_NEW_UI_SHARED_SVG_ICON_H_

#include "qt_self_dev_kit_export.h"

#include <QColor>
#include <QIcon>
#include <QSize>
#include <QString>

// 用 QSvgRenderer 把 SVG 资源渲染成位图：按设备缩放比缓存，可单色染色，
// 并读取当前主题在两张图之间切换。渲染器只吃调用方给的路径和颜色，
// 不在这里读写全局配置，方便控件在任意主题下复用。
QT_SELF_DEV_KIT_API QIcon MakeSvgIcon(const QString& resource_path, const QColor& tint = QColor());
QT_SELF_DEV_KIT_API QIcon MakeThemedSvgIcon(const QString& light_path, const QString& dark_path,
                                            const QColor& tint = QColor());

// 直接按逻辑尺寸与 DPR 出位图；tint 无效时保留 SVG 原色
QT_SELF_DEV_KIT_API QPixmap RenderSvgIcon(const QString& resource_path, const QSize& logical_size,
                                          qreal device_pixel_ratio, const QColor& tint = QColor());

#endif  // QWIDGET_NEW_UI_SHARED_SVG_ICON_H_
