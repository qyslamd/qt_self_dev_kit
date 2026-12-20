#include "tooltip_bubble.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "shared/design_tokens.h"

#include <QApplication>
#include <QCoreApplication>
#include <QCursor>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QHelpEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QTabBar>
#include <QToolTip>

namespace {

constexpr int kTailHeight = 6;
constexpr int kTailHalfWidth = 6;
constexpr int kPaddingX = 10;
constexpr int kPaddingY = 5;
constexpr int kRadius = 8;
constexpr int kAnchorGap = 4;
constexpr int kMaxWidth = 320;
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

}  // namespace

TooltipBubble::TooltipBubble() : QWidget(nullptr) {
    setObjectName(QStringLiteral("tooltip-bubble"));
    setWindowFlags(Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_AlwaysStackOnTop);
    hide_timer_.setSingleShot(true);
    hide_timer_.setInterval(kHideDelayMs);
    connect(&hide_timer_, &QTimer::timeout, this, [this]() {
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
            hide_timer_.start();
            return;
        }
        HideBubble();
    });

    move_animation_ = new QPropertyAnimation(this, "pos", this);
    move_animation_->setDuration(180);
    move_animation_->setEasingCurve(QEasingCurve::OutCubic);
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
            hide_timer_.start();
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
    hide_timer_.stop();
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
    result[QStringLiteral("text")] = isVisible() ? text_ : QString();
    return result;
}

void TooltipBubble::ShowFor(QWidget* anchor, const QString& text, const QRect& anchor_rect) {
    if (anchor == nullptr) {
        return;
    }
    text_ = text;
    anchor_ = anchor;

    QFont label_font = font();
    label_font.setPixelSize(design_tokens::kFontCaption);
    const QFontMetrics metrics(label_font);

    const int text_width = qMin(metrics.horizontalAdvance(text), kMaxWidth);
    const int body_width = text_width + 2 * kPaddingX;
    const int body_height = metrics.height() + 2 * kPaddingY;
    const int total_height = body_height + kTailHeight;

    const QRect anchor_global =
        anchor_rect.isValid() ? anchor_rect : QRect(anchor->mapToGlobal(QPoint(0, 0)), anchor->size());
    QScreen* screen = QGuiApplication::screenAt(anchor_global.center());
    if (screen == nullptr) {
        screen = QGuiApplication::primaryScreen();
    }
    const QRect available = screen != nullptr ? screen->availableGeometry() : QRect(0, 0, 1920, 1080);

    // 优先放下方；下面塞不下才翻到上方（读者的视线在锚点下方更自然）
    const bool below = anchor_global.bottom() + kAnchorGap + total_height <= available.bottom();
    tail_at_top_ = below;
    int y = below ? anchor_global.bottom() + kAnchorGap : anchor_global.top() - total_height - kAnchorGap;
    y = qBound(available.top() + 2, y, available.bottom() - total_height - 2);
    int x = anchor_global.center().x() - body_width / 2;
    x = qBound(available.left() + 2, x, available.right() - body_width - 2);

    // 尾巴尖对着锚点中心，但不能跑出圆角区
    tail_x_ = qBound(kRadius + kTailHalfWidth, anchor_global.center().x() - x, body_width - kRadius - kTailHalfWidth);

    const bool was_visible = isVisible();
    setFixedSize(body_width, total_height);
    if (was_visible) {
        // 已经显示着又换了锚点：从当前落点滑过去，别瞬移
        move_animation_->stop();
        move_animation_->setStartValue(pos());
        move_animation_->setEndValue(QPoint(x, y));
        move_animation_->start();
    } else {
        move(x, y);
        show();
        raise();
    }
    update();
}

void TooltipBubble::HideBubble() {
    hide_timer_.stop();
    anchor_ = nullptr;
    hide();
}

void TooltipBubble::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);

    const QColor background = palette().color(QPalette::Highlight);
    // 描边和文字同色：底色就是强调色，落在大块强调色上会糊成一片，
    // 这圈反差色把气泡的轮廓勾出来。HighlightedText 本来就是按底色明暗挑的
    const QColor ink = palette().color(QPalette::HighlightedText);

    // 主体 + 尾巴并成一个轮廓，避免两块颜色拼接处出现接缝。
    // 整体内缩半个描边宽：1 像素的笔按轮廓居中画，不内缩会被窗口边缘切掉一半
    constexpr qreal kStroke = 1.0;
    constexpr qreal kInset = kStroke / 2.0;
    const QRectF body =
        tail_at_top_ ? QRectF(kInset, kTailHeight + kInset, width() - 2 * kInset, height() - kTailHeight - 2 * kInset)
                     : QRectF(kInset, kInset, width() - 2 * kInset, height() - kTailHeight - 2 * kInset);
    QPainterPath path;
    path.addRoundedRect(body, kRadius, kRadius);

    QPainterPath tail;
    if (tail_at_top_) {
        tail.moveTo(tail_x_ - kTailHalfWidth, kTailHeight + kInset);
        tail.lineTo(tail_x_, kInset);
        tail.lineTo(tail_x_ + kTailHalfWidth, kTailHeight + kInset);
    } else {
        tail.moveTo(tail_x_ - kTailHalfWidth, height() - kTailHeight - kInset);
        tail.lineTo(tail_x_, height() - kInset);
        tail.lineTo(tail_x_ + kTailHalfWidth, height() - kTailHeight - kInset);
    }
    tail.closeSubpath();
    path = path.united(tail);

    painter.setPen(QPen(ink, kStroke));
    painter.setBrush(background);
    painter.drawPath(path);

    QFont label_font = font();
    label_font.setPixelSize(design_tokens::kFontCaption);
    painter.setFont(label_font);
    painter.setPen(ink);
    painter.drawText(body.adjusted(kPaddingX, kPaddingY, -kPaddingX, -kPaddingY),
                     Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine, text_);
}
