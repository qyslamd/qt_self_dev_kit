#ifndef QWIDGET_NEW_UI_TABBAR_STYLE_H_
#define QWIDGET_NEW_UI_TABBAR_STYLE_H_

class QObject;
class QStyle;

// 造一个 QTabBar 专用样式，移植自 qlitemd 的 DocumentTabBarStyle：
// 圆角标签、选中/悬停底色、分隔线、文字渐隐。
// parent 传 tab bar 本身；QWidget::setStyle 不接管所有权，靠 parent 回收。
QStyle* CreateTabBarStyle(QObject* parent = nullptr);

#endif  // QWIDGET_NEW_UI_TABBAR_STYLE_H_
