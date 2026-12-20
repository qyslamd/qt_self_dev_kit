#ifndef QWIDGET_NEW_UI_SHELL_TABBAR_STYLE_H_
#define QWIDGET_NEW_UI_SHELL_TABBAR_STYLE_H_

#include <QLineF>
#include <QPainterPath>
#include <memory>

class QObject;
class QStyle;
class QStyleOptionTab;
class QTabBar;

// 标签外观接口：只决定形状与分隔线，填充色一律取自标签条自己的 palette。
// 加一种外观＝派生一个类，再在 MakeTabAppearance 里多一个分支，绘制代码不动。
class TabAppearance {
public:
    virtual ~TabAppearance() = default;

    // 选中/悬停时要填充的轮廓；vertical 表示标签条竖排
    virtual QPainterPath Shape(const QStyleOptionTab& tab, bool vertical) const = 0;

    // 未选中标签之间的分隔线；返回空线表示这一块不画
    virtual QLineF Separator(const QStyleOptionTab& tab, bool vertical) const;
};

// 按配置（appearance/tab_appearance / appearance/tab_ripple）重新生成当前外观
// 与点击涟漪开关；换配置后调一次，再让标签条重绘。外观实现是进程内共享的一份，
// 因为同一时刻只有一条标签条
void ReloadTabAppearance();

// 点击涟漪开关当前值；标签条重绘与鼠标事件都按它决定是否出效果
bool TabRippleEnabled();

// 给标签条造一个专用样式；parent 传标签条本身，QWidget::setStyle 不接管所有权。
// 不传外观则用配置里的那套（主标签条走这条）
QStyle* CreateTabBarStyle(QObject* parent = nullptr);
// 指定外观：样式接管 appearance 的所有权。页内的小标签条用它
QStyle* CreateTabBarStyle(TabAppearance* appearance, QObject* parent = nullptr);
// Firefox 外观：整块圆角、四周留白，像一排独立按钮（页内垂直标签条用）
TabAppearance* CreateFirefoxTabAppearance();

// 给标签条套上主色 palette（背景/选中/悬停/分隔/文字），并去掉基线。
// 装了自定义样式后 QSS 管不到标签条，颜色只能走 palette。
// 顶部与左侧两种位置共用同一套配色，切位置时只变形状不变底色。
// backdrop=true 时条底透明、文字改中性色、选中胶囊半透明，配合窗口毛玻璃
void ApplyTabBarPalette(QTabBar* bar, bool backdrop = false);

#endif  // QWIDGET_NEW_UI_SHELL_TABBAR_STYLE_H_
