#ifndef QWIDGET_NEW_UI_TABBAR_STYLE_H_
#define QWIDGET_NEW_UI_TABBAR_STYLE_H_

class QObject;
class QStyle;
class QTabBar;

// 造一个 QTabBar 专用样式，移植自 qlitemd 的 DocumentTabBarStyle：
// 圆角标签、选中/悬停底色、分隔线、文字渐隐。
// parent 传 tab bar 本身；QWidget::setStyle 不接管所有权，靠 parent 回收。
QStyle* CreateTabBarStyle(QObject* parent = nullptr);

// 给标签条套上主色 palette（背景/选中/悬停/分隔/文字），并去掉基线。
// 装了自定义样式后 QSS 管不到标签条，颜色只能走 palette。
// 顶部与左侧两种位置共用同一套配色，切位置时只变形状不变底色。
void ApplyTabBarPalette(QTabBar* bar);

#endif  // QWIDGET_NEW_UI_TABBAR_STYLE_H_
