#include "tabbar_style.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "shared/design_tokens.h"
#include "shared/tab_palette.h"
#include "shared/theme_style.h"

#include <QBrush>
#include <QColor>
#include <QEasingCurve>
#include <QEvent>
#include <QFontMetrics>
#include <QIcon>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPixmap>
#include <QPointF>
#include <QProxyStyle>
#include <QRadialGradient>
#include <QSize>
#include <QStyleOptionTab>
#include <QTabBar>
#include <QVariant>
#include <QVariantAnimation>
#include <QtMath>
#include <memory>

namespace {

// 标签文字两侧留白
constexpr int kLabelPadding = 12;
// 竖向胶囊的圆角半径（chrome 外观用）
constexpr qreal kCornerRadius = 14.0;

constexpr int kMinTabHeight = 44;
// 横向（North/South）标签的最小尺寸：比默认的贴文字尺寸更接近浏览器标签
constexpr int kMinHorizontalTabWidth = 120;
constexpr int kMinHorizontalTabHeight = 36;
// 横排标签整体离标题栏顶端的距离：留一条底色，标签才有"挂在栏上"的边界感
constexpr int kHorizontalTopInset = 4;

// 当前外观实现；定义在文件末尾（懒初始化要构造具体类）
TabAppearance& SharedAppearance();
// 点击涟漪开关，由 ReloadTabAppearance 从配置刷新
bool g_ripple_enabled = false;

bool IsVertical(const QStyleOptionTab* tab) {
    const auto shape = static_cast<QTabBar::Shape>(tab->shape);
    return shape == QTabBar::RoundedWest || shape == QTabBar::RoundedEast || shape == QTabBar::TriangularWest ||
           shape == QTabBar::TriangularEast;
}

bool IsRightSide(const QStyleOptionTab* tab) {
    const auto shape = static_cast<QTabBar::Shape>(tab->shape);
    return shape == QTabBar::RoundedEast || shape == QTabBar::TriangularEast;
}

// ============================ 胶囊（chrome） ============================
class ChromeTabAppearance : public TabAppearance {
public:
    QPainterPath Shape(const QStyleOptionTab& tab, bool vertical) const override {
        if (vertical) {
            return ChromeVerticalPath(&tab);
        }
        const bool selected = (tab.state & QStyle::State_Selected) != 0;
        return selected ? ChromeSelectedPath(&tab) : ChromeHoveredPath(&tab);
    }

    // 选中标签顶部内缩 2px；左右按所在位置外扩，给相邻标签留出圆角空间
    static QPainterPath ChromeSelectedPath(const QStyleOptionTab* tab) {
        QRectF rect = tab->rect;
        rect.adjust(0, 2, 0, 0);
        const qreal len = rect.height() / 3.0;
        switch (tab->position) {
        case QStyleOptionTab::Beginning:
            rect.adjust(-len / 2.0, 0, len, 0);
            break;
        case QStyleOptionTab::Middle:
            rect.adjust(-len, 0, len, 0);
            break;
        case QStyleOptionTab::End:
            rect.adjust(-len, 0, len / 2.0, 0);
            break;
        case QStyleOptionTab::OnlyOneTab:
            rect.adjust(-len / 2.0, 0, len / 2.0, 0);
            break;
        default:
            break;
        }
        return RoundedTabPath(rect);
    }

    // 悬停不做顶部内缩；外扩量按位置和相邻选中态分别处理，避免轮廓压到选中标签
    static QPainterPath ChromeHoveredPath(const QStyleOptionTab* tab) {
        QRectF rect = tab->rect;
        const qreal len = rect.height() / 3.0;
        switch (tab->position) {
        case QStyleOptionTab::Beginning:
            rect.adjust(-len / 2.0, 0, len, 0);
            break;
        case QStyleOptionTab::Middle:
            rect.adjust(-len, 0, len, 0);
            break;
        case QStyleOptionTab::End:
            // 末位标签平时只向外借半格；左邻被选中时，选中标签的右侧外扩会压过来，
            // 悬停轮廓跟着向左再借半格，两侧圆角才不会互相切掉
            rect.adjust(-len / 2.0, 0, len / 2.0, 0);
            if (tab->selectedPosition == QStyleOptionTab::PreviousIsSelected) {
                rect.adjust(-len / 2.0, 0, 0, 0);
            }
            break;
        default:
            break;
        }
        return RoundedTabPath(rect);
    }

    // 四角圆弧路径；选中与悬停的矩形不同，路径本身共用
    static QPainterPath RoundedTabPath(const QRectF& rect) {
        const qreal x = rect.x();
        const qreal y = rect.y();
        const qreal w = rect.width();
        const qreal h = rect.height();
        const qreal len = h / 3.0;

        QPainterPath path;
        const QRectF bottom_left(x, y + h - len, len, len);
        path.moveTo(bottom_left.x() + bottom_left.width() / 2.0, y + h);
        path.arcTo(bottom_left, 270.0, 90.0);
        path.lineTo(path.currentPosition().x(), y + len / 2.0);

        const QRectF top_left(x + len, y, len, len);
        path.arcTo(top_left, 180.0, -90.0);
        path.lineTo(x + w - len - len / 2.0, y);

        const QRectF top_right(x + w - 2.0 * len, y, len, len);
        path.arcTo(top_right, 90.0, -90.0);
        path.lineTo(path.currentPosition().x(), y + h - len / 2.0);

        const QRectF bottom_right(path.currentPosition().x(), y + h - len, len, len);
        path.arcTo(bottom_right, 180.0, 90.0);
        return path;
    }

    // 竖排胶囊：左端凸圆角；右端贴内容区处是两个向外扩的凹弧，底色向上下漫出，
    // 形成「从内容区伸出来的标签」。第一项上方没有空间，改为顶满
    static QPainterPath ChromeVerticalPath(const QStyleOptionTab* tab) {
        const bool first = tab->position == QStyleOptionTab::Beginning || tab->position == QStyleOptionTab::OnlyOneTab;
        const bool at_right = IsRightSide(tab);
        const QRectF tab_rect = tab->rect;
        const QRectF rect = tab_rect.adjusted(4, first ? 0 : 3, 0, -3);
        const qreal radius = kCornerRadius;
        const qreal fillet = 12.0;
        const qreal k = 0.45 * fillet;
        // 左侧停靠时右侧向内容区漫出；右侧停靠水平镜像，左侧向内容区漫出
        const qreal mirror_axis = tab_rect.center().x() * 2.0;
        const auto x = [at_right, mirror_axis](qreal value) { return at_right ? mirror_axis - value : value; };

        QPainterPath path;
        path.moveTo(x(rect.left() + radius), rect.top());
        if (first) {
            path.lineTo(x(rect.right()), rect.top());
        } else {
            path.lineTo(x(rect.right() - fillet), rect.top());
            path.cubicTo(x(rect.right() - k), rect.top(), x(rect.right()), rect.top() - k, x(rect.right()),
                         rect.top() - fillet);
        }
        path.lineTo(x(rect.right()), rect.bottom() + fillet);
        path.cubicTo(x(rect.right()), rect.bottom() + k, x(rect.right() - k), rect.bottom(), x(rect.right() - fillet),
                     rect.bottom());
        path.lineTo(x(rect.left() + radius), rect.bottom());
        path.quadTo(x(rect.left()), rect.bottom(), x(rect.left()), rect.bottom() - radius);
        path.lineTo(x(rect.left()), rect.top() + radius);
        path.quadTo(x(rect.left()), rect.top(), x(rect.left() + radius), rect.top());
        path.closeSubpath();
        return path;
    }
};

// ============================ 拼图（puzzle） ============================

// 圆角块 + 出边凸起 + 入边凹口。凸起与凹口的圆心都落在相邻两块的共用
// 边界上（本块右/下边 +0.5，下一块左/上边 -0.5，二者是同一条线），
// 所以一块的凸起正好填满下一块的凹口，不需要额外对齐
QPainterPath PuzzlePath(const QStyleOptionTab* tab, bool vertical) {
    constexpr qreal kInset = 1.0;
    constexpr qreal kRadius = 3.0;
    // 横排标签只有 36 高，凸起保持克制；竖排标签 44 高、又宽，凸起可以更明显
    constexpr qreal kKnobRadius = 5.0;
    constexpr qreal kKnobRadiusVertical = 9.0;
    const qreal knob_radius = vertical ? kKnobRadiusVertical : kKnobRadius;

    const QRectF rect = tab->rect;
    const QRectF body = rect.adjusted(kInset, kInset, -kInset, -kInset);
    const bool has_prev = tab->position != QStyleOptionTab::Beginning && tab->position != QStyleOptionTab::OnlyOneTab;
    const bool has_next = tab->position != QStyleOptionTab::End && tab->position != QStyleOptionTab::OnlyOneTab;

    QPainterPath path;
    path.addRoundedRect(body, kRadius, kRadius);

    const QPointF knob_center =
        vertical ? QPointF(body.center().x(), rect.bottom() + 0.5) : QPointF(rect.right() + 0.5, body.center().y());
    const QPointF notch_center =
        vertical ? QPointF(body.center().x(), rect.top() - 0.5) : QPointF(rect.left() - 0.5, body.center().y());

    if (has_next) {
        QPainterPath knob;
        knob.addEllipse(knob_center, knob_radius, knob_radius);
        path = path.united(knob);
    }
    if (has_prev) {
        QPainterPath hole;
        hole.addEllipse(notch_center, knob_radius, knob_radius);
        path = path.subtracted(hole);
    }
    return path;
}

// Firefox 风：整块圆角 + 四周留白，看起来像一排独立的按钮，而不是连成一条
class FirefoxTabAppearance : public TabAppearance {
public:
    QPainterPath Shape(const QStyleOptionTab& tab, bool vertical) const override {
        constexpr qreal kGap = 8.0;
        constexpr qreal kRadius = 6.0;
        QRectF rect = tab.rect;
        if (vertical) {
            rect.adjust(4, kGap / 2.0, -4, -kGap / 2.0);
        } else {
            rect.adjust(kGap / 2.0, 2, -kGap / 2.0, -2);
        }
        QPainterPath path;
        path.addRoundedRect(rect, kRadius, kRadius);
        return path;
    }

    // 独立成块的外观不画分隔线：一条横线会把"一排按钮"又串回列表
    QLineF Separator(const QStyleOptionTab& tab, bool vertical) const override {
        Q_UNUSED(tab);
        Q_UNUSED(vertical);
        return QLineF();
    }
};

class PuzzleTabAppearance : public TabAppearance {
public:
    QPainterPath Shape(const QStyleOptionTab& tab, bool vertical) const override { return PuzzlePath(&tab, vertical); }
};

// ================================ 样式 ================================

class TabBarStyle : public QProxyStyle {
public:
    explicit TabBarStyle(QObject* parent) : QProxyStyle(nullptr) {
        if (parent != nullptr) {
            setParent(parent);
        }
        bar_ = qobject_cast<QTabBar*>(parent);
        if (bar_ != nullptr) {
            bar_->installEventFilter(this);
            connect(bar_, &QTabBar::tabBarClicked, this, [this](int index) { StartRipple(index); });
        }
    }
    TabBarStyle(TabAppearance* appearance, QObject* parent) : TabBarStyle(parent) { appearance_.reset(appearance); }

    bool eventFilter(QObject* watched, QEvent* event) override {
        if (watched == bar_ && event->type() == QEvent::MouseButtonPress) {
            const auto* mouse = static_cast<const QMouseEvent*>(event);
            if (mouse->button() == Qt::LeftButton) {
                ripple_press_pos_ = mouse->pos();
                ripple_press_valid_ = true;
            }
        }
        return QProxyStyle::eventFilter(watched, event);
    }

    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                     const QWidget* widget) const override {
        const auto* tab = qstyleoption_cast<const QStyleOptionTab*>(option);
        if (tab == nullptr) {
            QProxyStyle::drawControl(element, option, painter, widget);
            return;
        }
        if (element == CE_TabBarTabLabel) {
            DrawLabel(tab, painter, widget);
            return;
        }
        if (element != CE_TabBarTabShape) {
            QProxyStyle::drawControl(element, option, painter, widget);
            return;
        }
        DrawTabShape(tab, painter);
    }

    QSize sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size,
                           const QWidget* widget) const override {
        QSize result = QProxyStyle::sizeFromContents(type, option, size, widget);
        const auto* tab = qstyleoption_cast<const QStyleOptionTab*>(option);
        if (type == CT_TabBarTab && tab != nullptr) {
            if (IsVertical(tab)) {
                // 收起成窄栏时标签宽度跟条宽走，展开后回到偏好宽度
                const int bar_width = widget != nullptr ? widget->width() : 0;
                if (bar_width > 0 && bar_width < design_tokens::kMinTabWidth) {
                    result.setWidth(bar_width);
                } else {
                    result.setWidth(qMax(result.width(), design_tokens::kMinTabWidth));
                }
                // 底座按"图标叠在文字上方"加了一段竖直空间，但本仓竖排是图标、
                // 文字一行排开，只用一行文字高度 + 上下留白；这样图标有无都不
                // 影响行高，kMinTabHeight 才是真正的下限
                const int one_line_height = tab->fontMetrics.height() + 2 * kLabelPadding;
                result.setHeight(qMax(kMinTabHeight, one_line_height));
            } else {
                result.setWidth(qMax(result.width(), kMinHorizontalTabWidth));
                result.setHeight(qMax(result.height(), kMinHorizontalTabHeight));
            }
        }
        return result;
    }

private:
    void DrawLabel(const QStyleOptionTab* tab, QPainter* painter, const QWidget* widget) const {
        painter->save();
        const bool selected = (tab->state & QStyle::State_Selected) != 0;
        const QColor base = tab->palette.color(selected ? QPalette::HighlightedText : QPalette::Text);
        painter->setPen(base);

        // 不依赖 subElementRect：West/East 下它按旋转文字算，宽度对不上
        QRect text_rect = tab->rect.adjusted(kLabelPadding, 0, -kLabelPadding, 0);
        int left = text_rect.left();
        // 横向时首个/唯一标签的选中形状向左只借半格，内容右移一点才和中间标签对齐
        if (!IsVertical(tab) &&
            (tab->position == QStyleOptionTab::Beginning || tab->position == QStyleOptionTab::OnlyOneTab)) {
            left += 6;
        }

        // QStyleOptionTab 不一定带 icon；直接从所属标签条取
        const auto* bar = qobject_cast<const QTabBar*>(widget);
        const int index = bar != nullptr ? bar->tabAt(tab->rect.center()) : -1;
        QIcon icon = tab->icon;
        if (bar != nullptr && index >= 0) {
            icon = bar->tabIcon(index);
        }
        // 收起成窄栏时只画图标，并居中；展开后图标在左、文字在右
        const bool compact = tab->rect.width() < 90;
        if (!icon.isNull()) {
            const QPixmap pixmap = icon.pixmap(QSize(16, 16));
            // 高 DPI 下位图宽高是设备像素，绘制坐标按逻辑像素算，居中与间距都要先除掉缩放比
            const qreal dpr = pixmap.devicePixelRatio();
            const QSizeF icon_size(pixmap.width() / dpr, pixmap.height() / dpr);
            QPointF top_left;
            if (compact) {
                top_left = QPointF(tab->rect.center().x() - icon_size.width() / 2.0,
                                   tab->rect.center().y() - icon_size.height() / 2.0);
            } else {
                top_left = QPointF(left, tab->rect.center().y() - icon_size.height() / 2.0);
                left += qRound(icon_size.width()) + 6;
            }
            painter->drawPixmap(top_left, pixmap);
        }
        if (compact) {
            painter->restore();
            return;
        }

        // 标签右边挂了关闭按钮的话，文字要提前收住，别被叉压住
        const QVariantList close_indices = bar != nullptr ? bar->property("closeTabIndices").toList() : QVariantList();
        if (!close_indices.isEmpty() && close_indices.contains(index)) {
            text_rect.adjust(0, 0, -20, 0);
        }
        text_rect.setLeft(qMin(left, text_rect.right()));
        const QString text = painter->fontMetrics().elidedText(tab->text, Qt::ElideRight, text_rect.width());
        // 文字右端 80% 后渐隐，长标题不会被硬边截断
        QColor faded = base;
        faded.setAlpha(0);
        QLinearGradient gradient(QPointF(text_rect.left(), 0), QPointF(text_rect.right(), 0));
        gradient.setColorAt(0.8, base);
        gradient.setColorAt(1.0, faded);
        painter->setPen(QPen(QBrush(gradient), 0));
        painter->drawText(text_rect, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextShowMnemonic, text);
        painter->restore();
    }

    // 形状与分隔线都交给外观实现；这里只管取色和落笔
    void DrawTabShape(const QStyleOptionTab* tab, QPainter* painter) const {
        const bool selected = (tab->state & QStyle::State_Selected) != 0;
        const bool hovered = (tab->state & QStyle::State_MouseOver) != 0;
        const bool vertical = IsVertical(tab);
        const QPalette palette = tab->palette;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        if (selected || hovered) {
            QStyleOptionTab shape = *tab;
            if (vertical) {
                // TODO: 垂直标签的时候，first 和 onlyonetab 如果顶部绘制圆弧也会被裁切，画不出圆弧
            } else {
                // 横排整体下移一点：顶部露出标题栏底色，和栏之间有条边
                shape.rect.adjust(0, kHorizontalTopInset, 0, 0);
            }
            const QColor fill = palette.color(selected ? QPalette::Base : QPalette::AlternateBase);
            const TabAppearance& look = appearance_ ? *appearance_ : SharedAppearance();
            const QPainterPath path = look.Shape(shape, vertical);
            painter->fillPath(path, fill);
            DrawRipple(tab, painter, path);
        } else {
            const TabAppearance& look = appearance_ ? *appearance_ : SharedAppearance();
            const QLineF line = look.Separator(*tab, vertical);
            if (!line.isNull()) {
                painter->setPen(QPen(palette.color(QPalette::Mid), 0.5));
                painter->drawLine(line);
            }
        }
        painter->restore();
    }

    // 涟漪画在选中块内部，颜色取该标签的前景色，避免在强调色标题栏上撞色
    void DrawRipple(const QStyleOptionTab* tab, QPainter* painter, const QPainterPath& clip) const {
        if (!g_ripple_enabled || ripple_index_ < 0 || ripple_progress_ <= 0.0 || tab->rect != ripple_rect_) {
            return;
        }
        const QColor base =
            tab->palette.color((tab->state & QStyle::State_Selected) != 0 ? QPalette::HighlightedText : QPalette::Text);
        if (!base.isValid() || ripple_max_radius_ <= 0.0) {
            return;
        }
        const qreal radius = ripple_max_radius_ * ripple_progress_;
        const int alpha = qRound(140.0 * (1.0 - ripple_progress_ * ripple_progress_));
        if (radius <= 0.0 || alpha <= 0) {
            return;
        }
        QColor inner = base;
        inner.setAlpha(alpha);
        QColor outer = base;
        outer.setAlpha(qRound(alpha * 0.4));
        QColor edge = base;
        edge.setAlpha(0);
        QRadialGradient gradient(ripple_origin_, radius);
        gradient.setColorAt(0.0, inner);
        gradient.setColorAt(0.72, outer);
        gradient.setColorAt(1.0, edge);
        painter->save();
        painter->setClipPath(clip, Qt::IntersectClip);
        painter->setPen(Qt::NoPen);
        painter->setBrush(gradient);
        painter->drawEllipse(ripple_origin_, radius, radius);
        painter->restore();
    }

    void StartRipple(int index) {
        if (!g_ripple_enabled || bar_ == nullptr || index < 0) {
            return;
        }
        const QRect rect = bar_->tabRect(index);
        if (rect.isEmpty()) {
            return;
        }
        if (ripple_animation_ == nullptr) {
            ripple_animation_ = new QVariantAnimation(this);
            ripple_animation_->setDuration(360);
            ripple_animation_->setStartValue(0.0);
            ripple_animation_->setEndValue(1.0);
            ripple_animation_->setEasingCurve(QEasingCurve::OutCubic);
            connect(ripple_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
                ripple_progress_ = value.toDouble();
                if (bar_ != nullptr) {
                    bar_->update(ripple_rect_);
                }
            });
            connect(ripple_animation_, &QVariantAnimation::finished, this, [this]() {
                ripple_progress_ = 0.0;
                ripple_index_ = -1;
                if (bar_ != nullptr) {
                    bar_->update(ripple_rect_);
                }
            });
        }
        if (bar_ != nullptr) {
            bar_->update(ripple_rect_);
        }
        ripple_animation_->stop();
        ripple_index_ = index;
        ripple_rect_ = rect;
        ripple_origin_ = ripple_press_valid_ && rect.contains(ripple_press_pos_) ? QPointF(ripple_press_pos_)
                                                                                 : QPointF(rect.center());
        ripple_press_valid_ = false;
        const qreal dx = qMax(ripple_origin_.x() - rect.left(), rect.right() + 1.0 - ripple_origin_.x());
        const qreal dy = qMax(ripple_origin_.y() - rect.top(), rect.bottom() + 1.0 - ripple_origin_.y());
        ripple_max_radius_ = std::sqrt(dx * dx + dy * dy);
        ripple_progress_ = 0.0;
        ripple_animation_->start();
        bar_->update(ripple_rect_);
    }
    // 页内标签条自带外观；为空时回落到全局那一套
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

// 同一时刻只有一条标签条，外观做成进程内共享的一份：
// 换外观只换这份实现，标签条本身不用重建
std::unique_ptr<TabAppearance> g_appearance;

TabAppearance& SharedAppearance() {
    if (g_appearance == nullptr) {
        g_appearance = std::make_unique<ChromeTabAppearance>();
    }
    return *g_appearance;
}

}  // namespace

QLineF TabAppearance::Separator(const QStyleOptionTab& tab, bool vertical) const {
    // 右（下）边是选中项时不画，免得贴到选中块上
    if (tab.selectedPosition == QStyleOptionTab::NextIsSelected) {
        return QLineF();
    }
    const QRectF rect = tab.rect;
    if (!vertical) {
        const qreal len = rect.height() / 3.0;
        const qreal inset = len * 5.0 / 6.0;
        const qreal x = rect.right() - len / 3.0;
        return QLineF(x, rect.top() + inset, x, rect.bottom() - inset);
    }
    return QLineF(rect.left() + kLabelPadding, rect.bottom(), rect.right() - kLabelPadding, rect.bottom());
}

void ReloadTabAppearance() {
    const QString value = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigTabAppearance),
                                                                 QString::fromLatin1(kConfigTabAppearanceDefault));
    if (value == QLatin1String(kAppearanceTabPuzzle)) {
        g_appearance = std::make_unique<PuzzleTabAppearance>();
    } else {
        g_appearance = std::make_unique<ChromeTabAppearance>();
    }
    g_ripple_enabled =
        ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigTabRipple), kConfigTabRippleDefault);
}

bool TabRippleEnabled() {
    return g_ripple_enabled;
}

QStyle* CreateTabBarStyle(QObject* parent) {
    return new TabBarStyle(parent);
}

QStyle* CreateTabBarStyle(TabAppearance* appearance, QObject* parent) {
    return new TabBarStyle(appearance, parent);
}

TabAppearance* CreateFirefoxTabAppearance() {
    return new FirefoxTabAppearance();
}

void ApplyTabBarPalette(QTabBar* bar, bool backdrop) {
    if (bar == nullptr) {
        return;
    }
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const theme_style::AccentPalette& accent = theme.accent;
    QPalette palette = bar->palette();
    if (backdrop) {
        // 毛玻璃下条底透明：选中胶囊直接用强调色，避免深色 surface 贴在深色云母上分不出来
        palette.setColor(QPalette::Window, Qt::transparent);
        palette.setColor(QPalette::Base, accent.accent);
        palette.setColor(QPalette::AlternateBase, theme.dark ? QColor(255, 255, 255, 30) : QColor(0, 0, 0, 18));
        palette.setColor(QPalette::Mid, theme.border);
        palette.setColor(QPalette::Text, theme.ink_muted);
        palette.setColor(QPalette::HighlightedText, accent.text);
        bar->setPalette(palette);
        bar->setDrawBase(false);
        bar->setAutoFillBackground(false);
        return;
    }
    // 顶部与左侧共用一套 chrome 配色：条底用 chrome、未选文字 chrome_text、
    // 选中态用内容色胶囊；手动主题下 chrome 就是 accent
    const bool chrome_is_accent = theme.chrome == accent.accent;
    palette.setColor(QPalette::Window, theme.chrome);
    palette.setColor(QPalette::Base, tab_palette::SelectedFill(theme));
    palette.setColor(QPalette::AlternateBase, chrome_is_accent ? accent.hover : theme.border);
    palette.setColor(QPalette::Mid, chrome_is_accent ? accent.pressed : theme.border);
    palette.setColor(QPalette::Text, theme.chrome_text);
    palette.setColor(QPalette::HighlightedText, accent.accent);
    bar->setPalette(palette);
    bar->setDrawBase(false);
    bar->setAutoFillBackground(true);
}
