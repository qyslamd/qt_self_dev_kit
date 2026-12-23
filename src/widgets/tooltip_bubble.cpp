#include "tooltip_bubble.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "theme/design_tokens.h"
#include "theme/theme_style.h"

#include <QApplication>
#include <QCoreApplication>
#include <QCursor>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QHelpEvent>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPropertyAnimation>
#include <QScreen>
#include <QStringList>
#include <QTabBar>
#include <QTextLayout>
#include <QTextOption>
#include <QTimer>
#include <QToolTip>
#include <QVector>
#include <QtMath>

class TooltipBubblePrivate {
public:
    QWidget* anchor_ = nullptr;
    QString text_;
    QStringList lines_;
    QTimer hide_timer_;
    QPropertyAnimation* move_animation_ = nullptr;
    bool tail_at_top_ = false;
    int tail_x_ = 0;
};

namespace {

constexpr int kTailHeight = 14;
// 尾巴根部总宽的一半：比尖端半宽略大，配合贝塞尔做平滑肩部
constexpr int kTailRootHalfWidth = 13;
constexpr int kPaddingX = 14;
constexpr int kPaddingY = 9;
constexpr int kRadius = 10;
constexpr int kAnchorGap = 6;
constexpr int kMaxWidth = 187;
constexpr int kMinBodyWidth = 56;
// 透明窗口四周留给投影的边距，必须大于等于阴影模糊范围
constexpr int kShadowMargin = 16;
constexpr qreal kShadowOffsetY = 2.5;
constexpr int kShadowAlpha = 78;
// 三次方框模糊的半径：近似原先 blurRadius=14 的高斯投影
constexpr int kShadowBlurRadius = 4;

// 离开锚点后先等一小会儿：如果指针落到了另一个带提示的控件上就继续等，
// 等它的 ToolTip 事件来了直接滑过去；落到别处再收起
constexpr int kHideDelayMs = 120;

bool BubbleEnabled() {
    return ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigCustomTooltip), kConfigCustomTooltipDefault);
}

QString TabTooltipText(QTabBar* bar, const QPoint& local_pos) {
    if (bar == nullptr) {
        return QString();
    }
    const int index = bar->tabAt(local_pos);
    return index >= 0 ? bar->tabToolTip(index) : QString();
}

// 按整词边界换行；单个词比一行还宽时允许在任意位置断开，保证不省略文案
QStringList WrapTooltipText(const QString& text, const QFont& font, int max_width) {
    QTextLayout layout(text, font);
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    layout.setTextOption(option);

    QStringList lines;
    layout.beginLayout();
    for (;;) {
        QTextLine line = layout.createLine();
        if (!line.isValid()) {
            break;
        }
        line.setLineWidth(max_width);
        lines.append(text.mid(line.textStart(), line.textLength()).trimmed());
    }
    layout.endLayout();
    if (lines.isEmpty()) {
        lines.append(text.trimmed());
    }
    return lines;
}

struct BubbleColors {
    QColor background;
    QColor border;
    QColor text;
};

BubbleColors CurrentBubbleColors() {
    // 中性底色，不跟强调色走：强调色气泡落在大块强调色上会糊成一片，
    // 单靠反差描边补救不如直接换成深色/浅色底
    if (theme_style::IsDarkTheme()) {
        return {
            QColor(36, 38, 43, 244),
            QColor(255, 255, 255, 28),
            QColor(242, 243, 246),
        };
    }
    return {
        QColor(255, 255, 255, 248),
        QColor(0, 0, 0, 22),
        QColor(30, 32, 36),
    };
}

// 主体圆角矩形 + 平滑尾巴的一体路径。
// 尾巴根部用三次贝塞尔与主体上/下边水平相切，避免 united(triangle) 产生尖锐折痕。
QPainterPath BuildBubblePath(const QRectF& body, bool tail_at_top, qreal tip_x) {
    const qreal l = body.left();
    const qreal r = body.right();
    const qreal t = body.top();
    const qreal b = body.bottom();
    const qreal rad = qMin<qreal>(kRadius, qMin(body.width(), body.height()) / 2.0);

    const qreal min_tx = l + rad + kTailRootHalfWidth;
    const qreal max_tx = r - rad - kTailRootHalfWidth;
    const qreal tx = (min_tx <= max_tx) ? qBound(min_tx, tip_x, max_tx) : body.center().x();
    const qreal root_l = tx - kTailRootHalfWidth;
    const qreal root_r = tx + kTailRootHalfWidth;
    const qreal th = kTailHeight;
    const qreal tip_offset = th * 0.55;
    // 控制点随尾巴根部宽度缩放，放大尾巴后肩部仍然平滑
    const qreal shoulder = kTailRootHalfWidth * 0.35;
    const qreal tip_curve = kTailRootHalfWidth * 0.22;

    QPainterPath path;

    if (tail_at_top) {
        const qreal tip_y = t - th;

        path.moveTo(l + rad, t);
        path.lineTo(root_l, t);
        // 左根到尖端：起点切线水平，向上凹收尖
        path.cubicTo(root_l + shoulder, t, tx - tip_curve, t - tip_offset, tx, tip_y);
        // 尖端到右根：对称返回，终点切线水平
        path.cubicTo(tx + tip_curve, t - tip_offset, root_r - shoulder, t, root_r, t);
        path.lineTo(r - rad, t);
        path.arcTo(QRectF(r - 2 * rad, t, 2 * rad, 2 * rad), 90, -90);
        path.lineTo(r, b - rad);
        path.arcTo(QRectF(r - 2 * rad, b - 2 * rad, 2 * rad, 2 * rad), 0, -90);
        path.lineTo(l + rad, b);
        path.arcTo(QRectF(l, b - 2 * rad, 2 * rad, 2 * rad), -90, -90);
        path.lineTo(l, t + rad);
        path.arcTo(QRectF(l, t, 2 * rad, 2 * rad), 180, -90);
        path.closeSubpath();
    } else {
        const qreal tip_y = b + th;

        path.moveTo(l + rad, t);
        path.lineTo(r - rad, t);
        path.arcTo(QRectF(r - 2 * rad, t, 2 * rad, 2 * rad), 90, -90);
        path.lineTo(r, b - rad);
        path.arcTo(QRectF(r - 2 * rad, b - 2 * rad, 2 * rad, 2 * rad), 0, -90);

        // 底边从右向左走，在 root_r 处向下出尾巴
        path.lineTo(root_r, b);
        path.cubicTo(root_r - shoulder, b, tx + tip_curve, b + tip_offset, tx, tip_y);
        path.cubicTo(tx - tip_curve, b + tip_offset, root_l + shoulder, b, root_l, b);

        path.lineTo(l + rad, b);
        path.arcTo(QRectF(l, b - 2 * rad, 2 * rad, 2 * rad), -90, -90);
        path.lineTo(l, t + rad);
        path.arcTo(QRectF(l, t, 2 * rad, 2 * rad), 180, -90);
        path.closeSubpath();
    }

    return path;
}

// 只模糊 alpha 通道：阴影是纯黑，预乘色通道恒为 0，写回 alpha 即可。
// 三次方框模糊（每次先横后纵）近似高斯，逐行逐列滑动求和，避免卷积的开销
void BlurShadowAlpha(QImage* image, int radius) {
    const int w = image->width();
    const int h = image->height();
    if (w <= 0 || h <= 0 || radius <= 0) {
        return;
    }
    QVector<int> a(w * h);
    QVector<int> b(w * h);
    for (int y = 0; y < h; ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(image->constScanLine(y));
        for (int x = 0; x < w; ++x) {
            a[y * w + x] = qAlpha(line[x]);
        }
    }
    const int window = radius * 2 + 1;
    for (int pass = 0; pass < 3; ++pass) {
        for (int y = 0; y < h; ++y) {
            const int row = y * w;
            int sum = 0;
            for (int dx = -radius; dx <= radius; ++dx) {
                sum += a[row + qBound(0, dx, w - 1)];
            }
            for (int x = 0; x < w; ++x) {
                b[row + x] = sum / window;
                sum += a[row + qMin(w - 1, x + radius + 1)] - a[row + qMax(0, x - radius)];
            }
        }
        for (int x = 0; x < w; ++x) {
            int sum = 0;
            for (int dy = -radius; dy <= radius; ++dy) {
                sum += b[qBound(0, dy, h - 1) * w + x];
            }
            for (int y = 0; y < h; ++y) {
                a[y * w + x] = sum / window;
                sum += b[qMin(h - 1, y + radius + 1) * w + x] - b[qMax(0, y - radius) * w + x];
            }
        }
    }
    for (int y = 0; y < h; ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(image->scanLine(y));
        for (int x = 0; x < w; ++x) {
            line[x] = qRgba(0, 0, 0, a[y * w + x]);
        }
    }
}

// 顶层透明窗口不能挂 QGraphicsDropShadowEffect：效果会把脏区扩到窗口外，
// Windows 的 UpdateLayeredWindowIndirect 收到越界矩形会报参数错误。
// 这里自己把轮廓填成 alpha 位图再模糊，作为阴影画在气泡下面
void DrawBubbleShadow(QPainter* painter, const QPainterPath& path, const QSize& logical_size, qreal dpr) {
    const int pixel_width = qMax(1, qCeil(logical_size.width() * dpr));
    const int pixel_height = qMax(1, qCeil(logical_size.height() * dpr));
    QImage shadow(pixel_width, pixel_height, QImage::Format_ARGB32_Premultiplied);
    shadow.fill(Qt::transparent);
    {
        QPainter shadow_painter(&shadow);
        shadow_painter.setRenderHint(QPainter::Antialiasing, true);
        shadow_painter.scale(dpr, dpr);
        shadow_painter.fillPath(path.translated(0, kShadowOffsetY), QColor(0, 0, 0, kShadowAlpha));
    }
    BlurShadowAlpha(&shadow, qMax(1, qRound(kShadowBlurRadius * dpr)));
    painter->drawImage(QRectF(QPointF(0, 0), QSizeF(logical_size)), shadow, QRectF(shadow.rect()));
}

}  // namespace

TooltipBubblePrivate* TooltipBubble::d_func() const {
    return d_ptr.data();
}

QString TooltipBubble::Text() const {
    return d_func()->text_;
}

TooltipBubble::~TooltipBubble() = default;

TooltipBubble::TooltipBubble() : QWidget(nullptr), d_ptr(new TooltipBubblePrivate) {
    setObjectName(QStringLiteral("tooltip-bubble"));
    setWindowFlags(Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_AlwaysStackOnTop);

    d_func()->hide_timer_.setSingleShot(true);
    d_func()->hide_timer_.setInterval(kHideDelayMs);
    connect(&d_func()->hide_timer_, &QTimer::timeout, this, [this]() {
        // 指针停在了另一个带提示的控件上：气泡先留着，等它的 ToolTip 事件
        QWidget* under = QApplication::widgetAt(QCursor::pos());
        QString under_text;
        if (under != nullptr) {
            if (auto* bar = qobject_cast<QTabBar*>(under)) {
                under_text = TabTooltipText(bar, bar->mapFromGlobal(QCursor::pos()));
            }
            if (under_text.isEmpty()) {
                under_text = under->toolTip();
            }
        }
        if (!under_text.isEmpty()) {
            d_func()->hide_timer_.start();
            return;
        }
        HideBubble();
    });

    d_func()->move_animation_ = new QPropertyAnimation(this, "pos", this);
    d_func()->move_animation_->setDuration(180);
    d_func()->move_animation_->setEasingCurve(QEasingCurve::OutCubic);
}

TooltipBubble* TooltipBubble::Instance() {
    static TooltipBubble* bubble = new TooltipBubble();
    return bubble;
}

void TooltipBubble::Install() {
    static bool installed = false;
    if (installed) {
        return;
    }
    installed = true;
    qApp->installEventFilter(Instance());
}

bool TooltipBubble::eventFilter(QObject* watched, QEvent* event) {
    auto* widget = qobject_cast<QWidget*>(watched);
    if (widget == nullptr) {
        return false;
    }

    // 气泡显示期间，用户一动就别继续贴着：离开、点击、滚轮、按键都收起
    if (isVisible()) {
        switch (event->type()) {
        case QEvent::Leave:
            d_func()->hide_timer_.start();
            break;
        case QEvent::MouseButtonPress:
        case QEvent::Wheel:
        case QEvent::KeyPress:
        case QEvent::WindowDeactivate:
            HideBubble();
            break;
        default:
            break;
        }
    }

    if (event->type() != QEvent::ToolTip || !BubbleEnabled()) {
        return false;
    }

    // 文案从 setToolTip() 或 QTabBar 的 tabToolTip() 拿；空文本交回给 Qt 处理
    auto* help = static_cast<QHelpEvent*>(event);
    QString text;
    QRect anchor_rect;
    if (auto* bar = qobject_cast<QTabBar*>(widget)) {
        const int index = bar->tabAt(help->pos());
        if (index >= 0) {
            text = bar->tabToolTip(index);
            if (!text.isEmpty()) {
                const QRect tab_rect = bar->tabRect(index);
                anchor_rect = QRect(bar->mapToGlobal(tab_rect.topLeft()), tab_rect.size());
            }
        }
    } else {
        text = widget->toolTip();
    }
    if (text.isEmpty()) {
        return false;
    }
    d_func()->hide_timer_.stop();
    ShowFor(widget, text, anchor_rect);
    // 吃掉事件：原生 QToolTip 不再弹
    return true;
}

QVariant TooltipBubble::TriggerFor(const QVariant& target_name) {
    const QString name = target_name.toString();
    QWidget* target = nullptr;
    for (QWidget* widget : QApplication::allWidgets()) {
        if (widget->objectName() == name && widget->isVisible()) {
            target = widget;
            break;
        }
    }
    if (target == nullptr) {
        return QVariant();
    }
    const QPoint local = target->rect().center();
    QHelpEvent help(QEvent::ToolTip, local, target->mapToGlobal(local));
    QCoreApplication::sendEvent(target, &help);
    if (!isVisible()) {
        // 配置关掉时事件交给 Qt 默认处理，清掉可能弹出的原生提示
        QToolTip::hideText();
    }
    QVariantMap result;
    result[QStringLiteral("visible")] = isVisible();
    result[QStringLiteral("text")] = isVisible() ? d_func()->text_ : QString();
    return result;
}

void TooltipBubble::ShowFor(QWidget* anchor, const QString& text, const QRect& anchor_rect) {
    if (anchor == nullptr) {
        return;
    }
    d_func()->text_ = text;
    d_func()->anchor_ = anchor;

    QFont label_font = font();
    label_font.setPixelSize(design_tokens::kFontCaption);
    const QFontMetrics metrics(label_font);

    const int max_text_width = kMaxWidth - 2 * kPaddingX;
    d_func()->lines_ = WrapTooltipText(text, label_font, max_text_width);
    int text_width = 0;
    for (const QString& line : d_func()->lines_) {
        text_width = qMax(text_width, metrics.horizontalAdvance(line));
    }
    text_width = qMin(text_width, max_text_width);

    const int line_height = metrics.lineSpacing();
    const int body_width = qMax(kMinBodyWidth, text_width + 2 * kPaddingX);
    const int body_height = d_func()->lines_.size() * line_height + 2 * kPaddingY;
    const int win_width = body_width + 2 * kShadowMargin;
    const int win_height = body_height + kTailHeight + 2 * kShadowMargin;

    const QRect anchor_global =
        anchor_rect.isValid() ? anchor_rect : QRect(anchor->mapToGlobal(QPoint(0, 0)), anchor->size());
    QScreen* screen = QGuiApplication::screenAt(anchor_global.center());
    if (screen == nullptr) {
        screen = QGuiApplication::primaryScreen();
    }
    const QRect available = screen != nullptr ? screen->availableGeometry() : QRect(0, 0, 1920, 1080);

    // 视觉上尾巴尖离锚点 kAnchorGap；下面放不下才翻到上方
    const int visual_need = kAnchorGap + kTailHeight + body_height;
    const bool below = anchor_global.bottom() + visual_need <= available.bottom() - 2;
    d_func()->tail_at_top_ = below;

    int win_y = 0;
    if (below) {
        // 尾巴尖在窗口 y = kShadowMargin
        win_y = anchor_global.bottom() + kAnchorGap - kShadowMargin;
    } else {
        // 尾巴尖在窗口底部 kShadowMargin 处
        win_y = anchor_global.top() - kAnchorGap - (win_height - kShadowMargin);
    }

    // 约束视觉主体不超出屏幕；阴影可以稍微探出屏幕
    win_y = qBound(available.top() - kShadowMargin + 2, win_y, available.bottom() - (win_height - kShadowMargin) - 2);

    int win_x = anchor_global.center().x() - win_width / 2;
    win_x = qBound(available.left() - kShadowMargin + 2, win_x, available.right() - (win_width - kShadowMargin) - 2);

    // 尾巴尖相对主体左边的位置；限制在圆角与平滑肩部之外
    const int tip_win_x = anchor_global.center().x() - win_x;
    const int tip_body_x = tip_win_x - kShadowMargin;
    const int min_tail_x = kRadius + kTailRootHalfWidth + 1;
    const int max_tail_x = body_width - kRadius - kTailRootHalfWidth - 1;
    d_func()->tail_x_ = qBound(min_tail_x, tip_body_x, qMax(min_tail_x, max_tail_x));

    const bool was_visible = isVisible();
    setFixedSize(win_width, win_height);
    if (was_visible) {
        // 已经显示着又换了锚点：从当前落点滑过去，别瞬移
        d_func()->move_animation_->stop();
        d_func()->move_animation_->setStartValue(pos());
        d_func()->move_animation_->setEndValue(QPoint(win_x, win_y));
        d_func()->move_animation_->start();
    } else {
        move(win_x, win_y);
        show();
        raise();
    }
    update();
}

void TooltipBubble::HideBubble() {
    d_func()->hide_timer_.stop();
    d_func()->move_animation_->stop();
    d_func()->anchor_ = nullptr;
    hide();
}

void TooltipBubble::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    const BubbleColors colors = CurrentBubbleColors();

    const qreal body_top = kShadowMargin + (d_func()->tail_at_top_ ? kTailHeight : 0);
    const QRectF body_rect(kShadowMargin, body_top, width() - 2 * kShadowMargin,
                           height() - 2 * kShadowMargin - kTailHeight);
    const qreal tip_x = kShadowMargin + d_func()->tail_x_;

    const QPainterPath path = BuildBubblePath(body_rect, d_func()->tail_at_top_, tip_x);

    DrawBubbleShadow(&painter, path, size(), devicePixelRatioF());

    // 填充 + 细边框
    painter.setPen(QPen(colors.border, 1.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(colors.background);
    painter.drawPath(path);

    QFont label_font = font();
    label_font.setPixelSize(design_tokens::kFontCaption);
    painter.setFont(label_font);
    painter.setPen(colors.text);

    const QFontMetrics metrics(label_font);
    const int line_height = metrics.lineSpacing();
    qreal line_top = body_rect.top() + kPaddingY;
    for (const QString& line : d_func()->lines_) {
        const QRectF line_rect(body_rect.left() + kPaddingX, line_top, body_rect.width() - 2 * kPaddingX, line_height);
        painter.drawText(line_rect, Qt::AlignCenter, line);
        line_top += line_height;
    }
}
