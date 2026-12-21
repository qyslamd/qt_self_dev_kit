#include "pages/ring/radial_navigator_v1.h"

#include "shared/theme_style.h"

#include <QApplication>
#include <QEvent>
#include <QHoverEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QParallelAnimationGroup>
#include <QToolTip>
#include <QVariantAnimation>
#include <QtMath>
#include <utility>

namespace {

QColor WithAlpha(const QColor& color, int alpha) {
    QColor result = color;
    result.setAlpha(alpha);
    return result;
}

}  // namespace

RadialNavigatorV1::RadialNavigatorV1(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_Hover, true);
    setMinimumSize(300, 300);
    menuOpen_ = true;  // 默认展开
    progress_ = 1.0;   // 按钮直接到位（初始不播放动画）
    initAnimation();
    // Esc / 外部点击收起（应用级事件过滤）
    qApp->installEventFilter(this);
}

RadialNavigatorV1::~RadialNavigatorV1() {
    qApp->removeEventFilter(this);
}

void RadialNavigatorV1::addButton(const QPixmap& icon, const QString& title, std::function<void()> onClicked,
                                  const QString& tooltip, const QColor& background) {
    Button btn;
    btn.icon = icon;
    btn.title = title;
    btn.onClicked = std::move(onClicked);
    btn.tooltip = tooltip;
    btn.backgroundColor = background;
    buttons_.append(btn);
    update();
}

void RadialNavigatorV1::setCurrentIndex(int index) {
    if (index == currentIndex_) {
        return;
    }
    if (currentIndex_ >= 0 && currentIndex_ < buttons_.size()) {
        buttons_[currentIndex_].selected = false;
    }
    currentIndex_ = index;
    if (index >= 0 && index < buttons_.size()) {
        buttons_[index].selected = true;
    }
    update();
}

// ---- 可调属性 ----
bool RadialNavigatorV1::isOpen() const {
    return menuOpen_;
}

void RadialNavigatorV1::setOpen(bool open) {
    if (menuOpen_ == open && anim_group_->state() != QAbstractAnimation::Running) {
        return;
    }
    if (anim_group_->state() == QAbstractAnimation::Running) {
        anim_group_->stop();
    }
    menuOpen_ = open;
    opening_ = open;
    progress_ = open ? 1.0 : 0.0;
    rotateDeg_ = 0.0;
    for (Button& btn : buttons_) {
        btn.hover = false;
    }
    switchHover_ = false;
    update();
}

qreal RadialNavigatorV1::baseRadiusRatio() const {
    return base_radius_ratio_;
}

void RadialNavigatorV1::setBaseRadiusRatio(qreal ratio) {
    ratio = qBound(0.15, ratio, 0.46);
    ratio = qMin(ratio, kMaxOuterExtentRatio - item_size_ratio_ / 2.0);
    if (qFuzzyCompare(base_radius_ratio_, ratio)) {
        return;
    }
    base_radius_ratio_ = ratio;
    update();
}

qreal RadialNavigatorV1::itemSizeRatio() const {
    return item_size_ratio_;
}

void RadialNavigatorV1::setItemSizeRatio(qreal ratio) {
    ratio = qBound(0.08, ratio, 0.30);
    ratio = qMin(ratio, 2.0 * (kMaxOuterExtentRatio - base_radius_ratio_));
    if (qFuzzyCompare(item_size_ratio_, ratio)) {
        return;
    }
    item_size_ratio_ = ratio;
    update();
}

qreal RadialNavigatorV1::startAngle() const {
    return start_angle_;
}

void RadialNavigatorV1::setStartAngle(qreal angle) {
    if (qFuzzyCompare(start_angle_, angle)) {
        return;
    }
    start_angle_ = angle;
    update();
}

int RadialNavigatorV1::animationDuration() const {
    return animation_duration_;
}

void RadialNavigatorV1::setAnimationDuration(int ms) {
    animation_duration_ = qBound(50, ms, 5000);
    if (anim_progress_ != nullptr) {
        anim_progress_->setDuration(animation_duration_);
    }
    if (anim_rotate_ != nullptr) {
        anim_rotate_->setDuration(animation_duration_);
    }
}

int RadialNavigatorV1::staggerMs() const {
    return stagger_ms_;
}

void RadialNavigatorV1::setStaggerMs(int ms) {
    stagger_ms_ = qBound(0, ms, 200);
}

bool RadialNavigatorV1::dismissOnOutsideClick() const {
    return dismiss_on_outside_click_;
}

void RadialNavigatorV1::setDismissOnOutsideClick(bool enabled) {
    dismiss_on_outside_click_ = enabled;
}

// ---- 事件 ----
bool RadialNavigatorV1::event(QEvent* event) {
    switch (event->type()) {
    case QEvent::HoverEnter:
    case QEvent::HoverMove:
        updateHover(static_cast<QHoverEvent*>(event)->pos());
        return true;
    case QEvent::HoverLeave:
        for (Button& btn : buttons_) {
            btn.hover = false;
        }
        switchHover_ = false;
        update();
        return true;
    case QEvent::ToolTip: {
        auto* he = static_cast<QHelpEvent*>(event);
        const bool buttons_visible = menuOpen_ || anim_group_->state() == QAbstractAnimation::Running;
        int index = buttons_visible ? buttonAt(he->pos()) : -1;
        QString tip;
        if (index >= 0) {
            tip = buttons_[index].tooltip;
        } else if (switchHover_) {
            tip = menuOpen_ ? QStringLiteral("收起") : QStringLiteral("展开");
        }
        if (!tip.isEmpty()) {
            QToolTip::showText(he->globalPos(), tip, this);
        }
        return true;
    }
    default:
        break;
    }
    return QWidget::event(event);
}

bool RadialNavigatorV1::eventFilter(QObject* obj, QEvent* event) {
    // 导航隐藏（top_bar 开关关闭）时不响应 Esc / 外部点击收起，
    // 避免隐藏期间把菜单收起（重新显示时保持原展开/收起状态）
    if (!isVisible()) {
        return QWidget::eventFilter(obj, event);
    }
    if (event->type() == QEvent::KeyPress) {
        auto* key = static_cast<QKeyEvent*>(event);
        // 模态对话框打开时 Esc 交给对话框，不收起导航
        if (key->key() == Qt::Key_Escape && menuOpen_ && QApplication::activeModalWidget() == nullptr) {
            toggleMenu();
            return true;
        }
    } else if (event->type() == QEvent::MouseButtonPress) {
        auto* mouse = static_cast<QMouseEvent*>(event);
        QRect global_rect(mapToGlobal(QPoint(0, 0)), size());
        // 点击导航几何之外且菜单展开 → 收起
        if (dismiss_on_outside_click_ && menuOpen_ && !global_rect.contains(mouse->globalPos()) &&
            anim_group_->state() != QAbstractAnimation::Running) {
            toggleMenu();
        }
    }
    return QWidget::eventFilter(obj, event);
}

void RadialNavigatorV1::changeEvent(QEvent* event) {
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange ||
        event->type() == QEvent::ApplicationPaletteChange) {
        update();
    }
    QWidget::changeEvent(event);
}

void RadialNavigatorV1::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    const QPoint pos = event->pos();

    // 中央开关
    const QPointF center(width() / 2.0, height() / 2.0);
    const qreal switch_r = itemSize() / 2.0;
    if (QLineF(QPointF(pos), center).length() <= switch_r) {
        toggleMenu();
        event->accept();
        return;
    }

    // 圆形按钮
    if (menuOpen_ && anim_group_->state() != QAbstractAnimation::Running) {
        int index = buttonAt(pos);
        if (index >= 0) {
            setCurrentIndex(index);
            if (buttons_[index].onClicked) {
                buttons_[index].onClicked();
            }
            event->accept();
            return;
        }
    }
    QWidget::mouseReleaseEvent(event);
}

// ---- 绘制 ----
void RadialNavigatorV1::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    // 收起态不绘制圆盘与按钮（仅留中央开关）
    if (menuOpen_ || anim_group_->state() == QAbstractAnimation::Running) {
        drawBackdrop(&painter);
        for (int i = 0; i < buttons_.size(); ++i) {
            drawButton(&painter, i);
        }
    }

    drawSwitch(&painter);
}

void RadialNavigatorV1::drawBackdrop(QPainter* painter) {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const QPointF center(width() / 2.0, height() / 2.0);
    // 圆盘半径留 6px 边距，避免顶到 widget 边界导致显示不完整
    const qreal radius = qMin(width(), height()) / 2.0 - 6.0;
    drawGlow(painter, center, radius + 4.0, QColor(0, 0, 0, theme.dark ? 80 : 30));
    QColor backdrop = theme.card;
    if (theme.HasMaterial()) {
        backdrop = theme.glass_panel;
    } else {
        backdrop.setAlpha(theme.dark ? 210 : 220);
    }
    painter->setPen(QPen(WithAlpha(theme.border, 200), 1));
    painter->setBrush(backdrop);
    painter->drawEllipse(center, radius, radius);
}

void RadialNavigatorV1::drawButton(QPainter* painter, int index) {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const Button& btn = buttons_[index];
    const QPointF c = buttonCenter(index);
    const qreal r = buttonRadius(index);
    if (r < 1.0) {
        return;
    }

    // 阴影 + 悬停/选中柔光
    drawGlow(painter, c + QPointF(0.0, 2.0), r + 2.0, QColor(0, 0, 0, theme.dark ? 70 : 26));
    if (btn.hover || btn.selected) {
        QColor glow = theme.accent.accent;
        glow.setAlpha(btn.hover ? 70 : 40);
        drawGlow(painter, c, r + 6.0, glow);
    }

    // 主体
    QColor bg = theme.card;
    if (theme.HasMaterial()) {
        bg = theme.glass_panel;
    } else {
        bg.setAlpha(theme.dark ? 225 : 235);
    }
    if (btn.hover) {
        bg = theme.accent.accent;
        bg.setAlpha(theme.dark ? 80 : 36);
    } else if (btn.selected) {
        bg = theme.accent.accent;
        bg.setAlpha(theme.dark ? 105 : 52);
    } else if (btn.backgroundColor.isValid()) {
        bg = btn.backgroundColor;
        bg.setAlpha(200);
    }
    painter->setBrush(bg);
    if (btn.selected) {
        painter->setPen(QPen(theme.accent.accent, 1.5));
    } else if (btn.hover) {
        painter->setPen(QPen(WithAlpha(theme.accent.accent, 170), 1.2));
    } else {
        painter->setPen(QPen(WithAlpha(theme.border, 200), 1.0));
    }
    painter->drawEllipse(c, r, r);

    // 图标（上，与下方文字保持间距）
    const qreal icon_size = r * 0.76;
    const QRectF icon_rect(c.x() - icon_size / 2.0, c.y() - r * 0.45, icon_size, icon_size);
    painter->drawPixmap(icon_rect, btn.icon, btn.icon.rect());

    // 文字（下，自动缩号）
    if (!btn.title.isEmpty()) {
        QFont font = painter->font();
        font.setPixelSize(r * 0.3);
        font.setBold(btn.selected);
        painter->setFont(font);
        painter->setPen((btn.selected || btn.hover) ? theme.accent.accent : theme.ink);
        QRectF text_rect = painter->fontMetrics().boundingRect(btn.title);
        const qreal max_w = r * 1.7;
        if (text_rect.width() > 1.0 && text_rect.width() > max_w) {
            font.setPixelSize(qMax(8.0, r * 0.3 * max_w / text_rect.width()));
            painter->setFont(font);
            text_rect = painter->fontMetrics().boundingRect(btn.title);
        }
        text_rect.moveCenter(QPointF(c.x(), c.y() + r * 0.5));
        painter->drawText(text_rect, Qt::AlignCenter, btn.title);
    }
}

void RadialNavigatorV1::drawSwitch(QPainter* painter) {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const QPointF center(width() / 2.0, height() / 2.0);
    const qreal r = itemSize() / 2.0;
    drawGlow(painter, center, r + 4.0, QColor(0, 0, 0, theme.dark ? 70 : 30));
    QColor fill = theme.card;
    if (theme.HasMaterial()) {
        fill = theme.glass_panel;
    } else {
        fill.setAlpha(theme.dark ? 235 : 245);
    }
    painter->setBrush(fill);
    painter->setPen(switchHover_ ? QPen(theme.accent.accent, 1.5) : QPen(WithAlpha(theme.border, 220), 1.0));
    painter->drawEllipse(center, r, r);

    // + / × 图标（收起显示 +，展开显示 ×）
    painter->setPen(
        QPen(switchHover_ ? theme.accent.accent : theme.ink, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    const qreal len = r * 0.45;
    if (menuOpen_) {
        painter->drawLine(center + QPointF(-len, -len), center + QPointF(len, len));
        painter->drawLine(center + QPointF(-len, len), center + QPointF(len, -len));
    } else {
        painter->drawLine(center + QPointF(-len, 0.0), center + QPointF(len, 0.0));
        painter->drawLine(center + QPointF(0.0, -len), center + QPointF(0.0, len));
    }
}

void RadialNavigatorV1::drawGlow(QPainter* painter, const QPointF& center, qreal radius, const QColor& color) {
    // 多层同心圆模拟羽化柔光（Qt 无原生 blur）
    constexpr int kLayers = 5;
    painter->save();
    painter->setPen(Qt::NoPen);
    for (int i = kLayers; i >= 1; --i) {
        QColor layer = color;
        layer.setAlpha(color.alpha() * (kLayers - i + 1) / kLayers);
        painter->setBrush(layer);
        painter->drawEllipse(center, radius * i / kLayers, radius * i / kLayers);
    }
    painter->restore();
}

// ---- 几何 ----
qreal RadialNavigatorV1::baseRadius() const {
    return qMin(width(), height()) * base_radius_ratio_;
}

qreal RadialNavigatorV1::itemSize() const {
    return qMin(width(), height()) * item_size_ratio_;
}

qreal RadialNavigatorV1::buttonProgress(int index) const {
    const int n = buttons_.size();
    if (n == 0) {
        return 0.0;
    }
    // 收起不延迟（HTML :not(.open) delay 0）；展开按索引逐项延迟
    if (!opening_) {
        return progress_;
    }
    const qreal stagger = qreal(stagger_ms_) / animation_duration_;
    const qreal remaining = 1.0 - (n - 1) * stagger;
    if (remaining <= 0.01) {
        return progress_;
    }
    const qreal p = (progress_ - index * stagger) / remaining;
    return qBound(0.0, p, 1.0);
}

QPointF RadialNavigatorV1::buttonCenter(int index) const {
    const int n = buttons_.size();
    const qreal progress = buttonProgress(index);
    const qreal r = progress * baseRadius();
    const qreal angle = qDegreesToRadians(index * 360.0 / n + start_angle_ + rotateDeg_);
    return QPointF(width() / 2.0 + r * std::cos(angle), height() / 2.0 - r * std::sin(angle));
}

qreal RadialNavigatorV1::buttonRadius(int index) const {
    qreal r = itemSize() / 2.0;
    if (buttons_[index].hover) {
        r *= 1.08;
    }
    return r;
}

int RadialNavigatorV1::buttonAt(const QPoint& pos) const {
    for (int i = buttons_.size() - 1; i >= 0; --i) {
        const QPointF c = buttonCenter(i);
        const qreal r = buttonRadius(i);
        const QPointF d = QPointF(pos) - c;
        if (d.x() * d.x() + d.y() * d.y() <= r * r) {
            return i;
        }
    }
    return -1;
}

// ---- 动画与交互 ----
void RadialNavigatorV1::initAnimation() {
    anim_group_ = new QParallelAnimationGroup(this);

    anim_progress_ = new QVariantAnimation(this);
    anim_progress_->setDuration(animation_duration_);
    connect(anim_progress_, &QVariantAnimation::valueChanged, [this](const QVariant& value) {
        progress_ = value.toDouble();
        update();
    });

    anim_rotate_ = new QVariantAnimation(this);
    anim_rotate_->setDuration(animation_duration_);
    connect(anim_rotate_, &QVariantAnimation::valueChanged, [this](const QVariant& value) {
        rotateDeg_ = value.toDouble();
        update();
    });

    anim_group_->addAnimation(anim_progress_);
    anim_group_->addAnimation(anim_rotate_);
    connect(anim_group_, &QParallelAnimationGroup::finished, [this]() {
        menuOpen_ = opening_;
        rotateDeg_ = 0.0;  // 旋转末态归 0（360°≡0，避免下次多转一圈）
        update();
    });
}

void RadialNavigatorV1::toggleMenu() {
    if (anim_group_->state() == QAbstractAnimation::Running) {
        return;
    }
    opening_ = !menuOpen_;
    if (opening_) {
        // 展开：按钮从中心扩散 + 旋转一周，末态归 0
        anim_progress_->setStartValue(progress_);
        anim_progress_->setEndValue(1.0);
        anim_rotate_->setStartValue(rotateDeg_);
        anim_rotate_->setEndValue(360.0);
    } else {
        // 收起：按钮收回中心 + 旋转归位
        anim_progress_->setStartValue(progress_);
        anim_progress_->setEndValue(0.0);
        anim_rotate_->setStartValue(rotateDeg_);
        anim_rotate_->setEndValue(0.0);
    }
    anim_group_->start();
}

void RadialNavigatorV1::updateHover(const QPoint& pos) {
    // 收起态按钮收拢到中心，不参与命中，只做开关 hover
    const bool buttons_visible = menuOpen_ || anim_group_->state() == QAbstractAnimation::Running;
    const int index = buttons_visible ? buttonAt(pos) : -1;
    for (int i = 0; i < buttons_.size(); ++i) {
        buttons_[i].hover = (i == index);
    }
    const QPointF center(width() / 2.0, height() / 2.0);
    const qreal r = itemSize() / 2.0;
    switchHover_ = (QLineF(QPointF(pos), center).length() <= r);
    update();
}
