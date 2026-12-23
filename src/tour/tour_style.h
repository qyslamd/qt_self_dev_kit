#ifndef QWIDGET_NEW_UI_TOUR_TOUR_STYLE_H_
#define QWIDGET_NEW_UI_TOUR_TOUR_STYLE_H_

#include "qt_self_dev_kit_export.h"

#include <QString>
#include <functional>

// 引导样式表的入口，也是库资源的初始化点。
// 样式是应用级共享的：实操模式下气泡会被 reparent 到顶层，挂在页面上的样式
// 盖不到它。宿主应把 styleSheet() 的模板并入自己的应用样式表，再用自己的
// 令牌替换（setTokenReplacer）——这样主题切换时宿主重套样式表即可一起刷新。
class QT_SELF_DEV_KIT_API TourStyle {
public:
    using TokenReplacer = std::function<QString(const QString&)>;

    // 读取库内置的原始 QSS 模板（仍含 @md-* 等令牌）
    static QString styleSheet();

    // 宿主注册自己的令牌替换函数
    static void setTokenReplacer(TokenReplacer replacer);

    // 用当前替换函数处理后的 QSS；没有注册时原样返回
    static QString styledSheet();

    // 可选兜底：未接入宿主样式表系统的项目可调一次，把引导样式追加到
    // 应用级样式表。已接入主题流水线的宿主不需要调用
    static void ensureApplied();
};

#endif  // QWIDGET_NEW_UI_TOUR_TOUR_STYLE_H_
