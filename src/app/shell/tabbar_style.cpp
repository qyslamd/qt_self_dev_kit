#include "tabbar_style.h"

#include "shared/style_sheet.h"

#include <QBrush>
#include <QColor>
#include <QFontMetrics>
#include <QIcon>
#include <QLineF>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPixmap>
#include <QProxyStyle>
#include <QSize>
#include <QStyleOptionTab>
#include <QTabBar>

namespace {

// 标签文字两侧留白
constexpr int kLabelPadding = 12;
// 竖向标签的圆角半径（选中项是贴到内容区的胶囊）
constexpr qreal kCornerRadius = 14.0;
// 竖向标签的最小尺寸：默认尺寸由文字决定，短标题会挤成一条
constexpr int kMinTabWidth = 190;
constexpr int kMinTabHeight = 44;
// 横向（North/South）标签的最小尺寸：比默认的贴文字尺寸更接近浏览器标签
constexpr int kMinHorizontalTabWidth = 96;
constexpr int kMinHorizontalTabHeight = 36;

bool IsVertical(const QStyleOptionTab* tab) {
    const auto shape = static_cast<QTabBar::Shape>(tab->shape);
    return shape == QTabBar::RoundedWest || shape == QTabBar::RoundedEast || shape == QTabBar::TriangularWest ||
           shape == QTabBar::TriangularEast;
}

// 四角圆弧路径；选中与悬停的矩形不同，路径本身共用
QPainterPath RoundedTabPath(const QRectF& rect) {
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

// 选中标签：顶部内缩 2px，按位置向左右外扩（横向标签用）
QPainterPath SelectedTabPath(const QStyleOptionTab* tab) {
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

// 悬停标签：不做顶部内缩，外扩量与选中不同（横向标签用）
QPainterPath HoveredTabPath(const QStyleOptionTab* tab) {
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

// qlitemd 的 DocumentTabBarStyle：四角圆弧 + 选中/悬停底色 + 未选中分隔线
class TabBarStyle : public QProxyStyle {
public:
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
        if (IsVertical(tab)) {
            DrawVerticalShape(tab, painter);
        } else {
            DrawShape(tab, painter);
        }
    }

    QSize sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size,
                           const QWidget* widget) const override {
        QSize result = QProxyStyle::sizeFromContents(type, option, size, widget);
        const auto* tab = qstyleoption_cast<const QStyleOptionTab*>(option);
        if (type == CT_TabBarTab && tab != nullptr) {
            if (IsVertical(tab)) {
                // 收起成窄栏时标签宽度跟条宽走，展开后回到偏好宽度
                const int bar_width = widget != nullptr ? widget->width() : 0;
                if (bar_width > 0 && bar_width < kMinTabWidth) {
                    result.setWidth(bar_width);
                } else {
                    result.setWidth(qMax(result.width(), kMinTabWidth));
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
        // 横向时首个/唯一标签的选中形状向左只借 len/2，内容右移一点才和中间标签对齐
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
            QPointF top_left;
            if (compact) {
                top_left = QPointF(tab->rect.center().x() - pixmap.width() / 2.0,
                                   tab->rect.center().y() - pixmap.height() / 2.0);
            } else {
                top_left = QPointF(left, tab->rect.center().y() - pixmap.height() / 2.0);
                left += pixmap.width() + 6;
            }
            painter->drawPixmap(top_left, pixmap);
        }
        if (compact) {
            painter->restore();
            return;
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

    // 横向标签：沿用 qlitemd 的 Chrome 风格圆弧
    void DrawShape(const QStyleOptionTab* tab, QPainter* painter) const {
        const bool selected = (tab->state & QStyle::State_Selected) != 0;
        const bool hovered = (tab->state & QStyle::State_MouseOver) != 0;
        const QPalette palette = tab->palette;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        if (selected) {
            painter->fillPath(SelectedTabPath(tab), palette.color(QPalette::Base));
        } else if (hovered) {
            painter->fillPath(HoveredTabPath(tab), palette.color(QPalette::AlternateBase));
        } else {
            const QRectF rect = tab->rect;
            const qreal len = rect.height() / 3.0;
            if (tab->selectedPosition != QStyleOptionTab::NextIsSelected) {
                const qreal inset = len * 5.0 / 6.0;
                painter->setPen(QPen(palette.color(QPalette::Mid), 0.5));
                painter->drawLine(QLineF(rect.right() - len / 3.0, rect.top() + inset, rect.right() - len / 3.0,
                                         rect.bottom() - inset));
            }
        }
        painter->restore();
    }

    // 竖向标签（West/East）：qlitemd 的圆弧按横向算，这里换成等价的圆角块，
    // 分隔线改画底边，视觉语言保持一致
    void DrawVerticalShape(const QStyleOptionTab* tab, QPainter* painter) const {
        const bool selected = (tab->state & QStyle::State_Selected) != 0;
        const bool hovered = (tab->state & QStyle::State_MouseOver) != 0;
        const QPalette palette = tab->palette;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        if (selected || hovered) {
            // 左端凸圆角；右端贴内容区处是两个向外扩的凹弧，白色向上下漫出，
            // 形成「从内容区伸出来的标签」的形状。第一项上方没有空间，改为顶满：
            // 上沿直接做到右边缘，不画顶部外扩弧
            const bool first =
                tab->position == QStyleOptionTab::Beginning || tab->position == QStyleOptionTab::OnlyOneTab;
            const QRectF rect = QRectF(tab->rect).adjusted(4, first ? 0 : 3, 0, -3);
            const qreal radius = kCornerRadius;
            const qreal fillet = 12.0;
            const qreal k = 0.45 * fillet;
            QPainterPath path;
            path.moveTo(rect.left() + radius, rect.top());
            if (first) {
                path.lineTo(rect.right(), rect.top());
            } else {
                path.lineTo(rect.right() - fillet, rect.top());
                path.cubicTo(rect.right() - k, rect.top(), rect.right(), rect.top() - k, rect.right(),
                             rect.top() - fillet);
            }
            path.lineTo(rect.right(), rect.bottom() + fillet);
            path.cubicTo(rect.right(), rect.bottom() + k, rect.right() - k, rect.bottom(), rect.right() - fillet,
                         rect.bottom());
            path.lineTo(rect.left() + radius, rect.bottom());
            path.quadTo(rect.left(), rect.bottom(), rect.left(), rect.bottom() - radius);
            path.lineTo(rect.left(), rect.top() + radius);
            path.quadTo(rect.left(), rect.top(), rect.left() + radius, rect.top());
            path.closeSubpath();
            painter->fillPath(path, palette.color(selected ? QPalette::Base : QPalette::AlternateBase));
        } else if (tab->selectedPosition != QStyleOptionTab::NextIsSelected) {
            painter->setPen(QPen(palette.color(QPalette::Mid), 0.5));
            painter->drawLine(QLineF(tab->rect.left() + kLabelPadding, tab->rect.bottom(),
                                     tab->rect.right() - kLabelPadding, tab->rect.bottom()));
        }
        painter->restore();
    }
};

}  // namespace

QStyle* CreateTabBarStyle(QObject* parent) {
    auto* style = new TabBarStyle();
    if (parent != nullptr) {
        style->setParent(parent);
    }
    return style;
}

void ApplyTabBarPalette(QTabBar* bar) {
    if (bar == nullptr) {
        return;
    }
    const bool dark = IsDarkTheme();

    // 顶部与左侧共用一套主色配色：条底主色、未选白字、选中态用内容色胶囊
    const AccentPalette accent = CurrentAccentPalette();
    QPalette palette = bar->palette();
    palette.setColor(QPalette::Window, accent.accent);
    palette.setColor(QPalette::Base, dark ? QColor(0x1e, 0x1e, 0x1e) : QColor(0xff, 0xff, 0xff));
    palette.setColor(QPalette::AlternateBase, accent.hover);
    palette.setColor(QPalette::Mid, accent.pressed);
    palette.setColor(QPalette::Text, accent.text);
    palette.setColor(QPalette::HighlightedText, accent.accent);
    bar->setPalette(palette);
    bar->setDrawBase(false);
    bar->setAutoFillBackground(true);
}
