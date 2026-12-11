#ifndef QWIDGET_NEW_UI_TABBAR_STYLE_H_
#define QWIDGET_NEW_UI_TABBAR_STYLE_H_

class QObject;
class QStyle;
class QTabBar;

// 造一个 QTabBar 专用样式，移植自 qlitemd 的 DocumentTabBarStyle：
// 圆角标签、选中/悬停底色、分隔线、文字渐隐。
// parent 传 tab bar 本身；QWidget::setStyle 不接管所有权，靠 parent 回收。
QStyle* CreateTabBarStyle(QObject* parent = nullptr);

// 给标签条套上主题 palette（窗口/选中/悬停/分隔/文字），并去掉基线。
// 装了自定义样式后 QSS 管不到标签条，颜色只能走 palette。
// as_strip=true 用于窗口顶部的标签条（整条有底色）；false 用于左侧导航式标签条
// （底色跟内容区一致，靠选中/悬停的块区分）。
void ApplyTabBarPalette(QTabBar* bar, bool as_strip = true);

#endif  // QWIDGET_NEW_UI_TABBAR_STYLE_H_
