#include "tooltip_bubble.h"

#include "config/config_defs.h"
#include "config/config_manager.h"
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
};

namespace {

constexpr int kPaddingX = design_tokens::kSpaceSm;
constexpr int kPaddingY = design_tokens::kSpaceXs;
constexpr int kRadius = design_tokens::kRadiusXs;
constexpr int kAnchorGap = design_tokens::kSpaceSm;
constexpr int kMaxWidth = 280;
constexpr int kMinBodyWidth = 24;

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
    QColor text;
};

BubbleColors CurrentBubbleColors() {
    // MD3 plain tooltip：inverse-surface 容器 + inverse-on-surface 文字，无尾巴无阴影
    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    return {md3.inverse_surface, md3.inverse_on_surface};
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
    const int win_width = qMax(kMinBodyWidth, text_width + 2 * kPaddingX);
    const int win_height = d_func()->lines_.size() * line_height + 2 * kPaddingY;

    const QRect anchor_global =
        anchor_rect.isValid() ? anchor_rect : QRect(anchor->mapToGlobal(QPoint(0, 0)), anchor->size());
    QScreen* screen = QGuiApplication::screenAt(anchor_global.center());
    if (screen == nullptr) {
        screen = QGuiApplication::primaryScreen();
    }
    const QRect available = screen != nullptr ? screen->availableGeometry() : QRect(0, 0, 1920, 1080);

    // 默认放在锚点下方 kAnchorGap；下面放不下才翻到上方
    const bool below = anchor_global.bottom() + kAnchorGap + win_height <= available.bottom() - 2;
    const int win_y = below ? anchor_global.bottom() + kAnchorGap
                            : anchor_global.top() - kAnchorGap - win_height;
    const int clamped_y = qBound(available.top() + 2, win_y, available.bottom() - win_height - 2);
    const int centered_x = anchor_global.center().x() - win_width / 2;
    const int win_x = qBound(available.left() + 2, centered_x, available.right() - win_width - 2);

    const bool was_visible = isVisible();
    setFixedSize(win_width, win_height);
    if (was_visible) {
        // 已经显示着又换了锚点：从当前落点滑过去，别瞬移
        d_func()->move_animation_->stop();
        d_func()->move_animation_->setStartValue(pos());
        d_func()->move_animation_->setEndValue(QPoint(win_x, clamped_y));
        d_func()->move_animation_->start();
    } else {
        move(win_x, clamped_y);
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
    const QRectF body_rect = QRectF(rect());

    // MD3 plain tooltip：4px 圆角、inverse-surface 实色容器、无尾巴无阴影
    painter.setPen(Qt::NoPen);
    painter.setBrush(colors.background);
    painter.drawRoundedRect(body_rect, kRadius, kRadius);

    QFont label_font = font();
    label_font.setPixelSize(design_tokens::kFontCaption);
    painter.setFont(label_font);
    painter.setPen(colors.text);

    const QFontMetrics metrics(label_font);
    const int line_height = metrics.lineSpacing();
    qreal line_top = kPaddingY;
    for (const QString& line : d_func()->lines_) {
        const QRectF line_rect(kPaddingX, line_top, width() - 2 * kPaddingX, line_height);
        painter.drawText(line_rect, Qt::AlignCenter, line);
        line_top += line_height;
    }
}
