#ifndef QWIDGET_NEW_UI_SHELL_TABBAR_STYLE_H_
#define QWIDGET_NEW_UI_SHELL_TABBAR_STYLE_H_

#include "qt_self_dev_kit_export.h"

#include <QLineF>
#include <QPainterPath>
#include <QPoint>
#include <QPointF>
#include <QProxyStyle>
#include <QRect>
#include <QSize>
#include <memory>

class QPainter;
class QStyleOptionTab;
class QTabBar;
class QVariantAnimation;

// 标签外观接口：只决定形状与分隔线，填充色一律取自标签条自己的 palette。
// 加一种外观＝派生一个类，再在 CreateTabAppearance 里多一个分支。
class QT_SELF_DEV_KIT_API TabAppearance {
public:
    virtual ~TabAppearance() = default;

    // 选中/悬停时要填充的轮廓；vertical 表示标签条竖排
    virtual QPainterPath Shape(const QStyleOptionTab& tab, bool vertical) const = 0;

    // 未选中标签之间的分隔线；返回空线表示这一块不画
    virtual QLineF Separator(const QStyleOptionTab& tab, bool vertical) const;
};

// 标签条的 QProxyStyle：持有外观实现，负责文字、图标、分隔线、点击涟漪与尺寸。
// 切换外观只替换 appearance_，不重建样式对象。
class QT_SELF_DEV_KIT_API TabBarStyle : public QProxyStyle {
    Q_OBJECT
public:
    explicit TabBarStyle(std::unique_ptr<TabAppearance> appearance, QObject* parent = nullptr);
    ~TabBarStyle() override;

    // 替换外观（接管所有权）；为空时回落到胶囊外观
    void SetAppearance(std::unique_ptr<TabAppearance> appearance);
    const TabAppearance* Appearance() const { return appearance_.get(); }

    bool eventFilter(QObject* watched, QEvent* event) override;
    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                     const QWidget* widget) const override;
    QSize sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size,
                           const QWidget* widget) const override;

private:
    void DrawLabel(const QStyleOptionTab* tab, QPainter* painter, const QWidget* widget) const;
    void DrawTabShape(const QStyleOptionTab* tab, QPainter* painter) const;
    void DrawRipple(const QStyleOptionTab* tab, QPainter* painter, const QPainterPath& clip) const;
    void StartRipple(int index);

    std::unique_ptr<TabAppearance> appearance_;
    QTabBar* bar_ = nullptr;
    QVariantAnimation* ripple_animation_ = nullptr;
    QPoint ripple_press_pos_;
    bool ripple_press_valid_ = false;
    int ripple_index_ = -1;
    QRect ripple_rect_;
    QPointF ripple_origin_;
    qreal ripple_max_radius_ = 0.0;
    qreal ripple_progress_ = 0.0;
};

// 按配置值创建外观实例：chrome / puzzle / bookmark，未知值回落胶囊
QT_SELF_DEV_KIT_API std::unique_ptr<TabAppearance> CreateTabAppearance(const QString& setting);
// 读取 appearance/tab_appearance 创建当前外观
QT_SELF_DEV_KIT_API std::unique_ptr<TabAppearance> CreateTabAppearanceFromConfig();
// Firefox 外观：整块圆角、四周留白，像一排独立按钮（页内垂直标签条用）
QT_SELF_DEV_KIT_API std::unique_ptr<TabAppearance> CreateFirefoxTabAppearance();

// 点击涟漪开关当前值；标签条重绘与鼠标事件都按它决定是否出效果
QT_SELF_DEV_KIT_API bool TabRippleEnabled();

// 给标签条套上主色 palette（背景/选中/悬停/分隔/文字），并去掉基线。
// 装了自定义样式后 QSS 管不到标签条，颜色只能走 palette。
// 顶部与左/右侧位置共用同一套配色，切位置时只变形状不变底色。
// backdrop=true 时条底透明、文字改中性色、选中胶囊半透明，配合窗口毛玻璃
QT_SELF_DEV_KIT_API void ApplyTabBarPalette(QTabBar* bar, bool backdrop = false);

// 用真实外观形状在 rect 内画一组横向标签示例，供设置页预览卡片使用
QT_SELF_DEV_KIT_API void PaintTabAppearancePreview(QPainter* painter, const QRect& rect, const QString& setting);

#endif  // QWIDGET_NEW_UI_SHELL_TABBAR_STYLE_H_
