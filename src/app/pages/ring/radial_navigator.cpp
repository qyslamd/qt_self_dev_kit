#include "pages/ring/radial_navigator.h"

#include "shared/theme_style.h"

#include <QEvent>
#include <QHelpEvent>
#include <QHoverEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QParallelAnimationGroup>
#include <QToolTip>
#include <QVariantAnimation>
#include <QtMath>
#include <cmath>

namespace {

qreal degToRad(qreal deg) {
    return deg * M_PI / 180.0;
}

QColor WithAlpha(const QColor& color, int alpha) {
    QColor result = color;
    result.setAlpha(alpha);
    return result;
}

// 沿用经典控件自带的 expand/collapse 图标，按强调色上的文字色染色
QPixmap TintedPixmap(const QPixmap& source, const QColor& color) {
    if (source.isNull()) {
        return source;
    }
    QPixmap result(source.size());
    result.fill(Qt::transparent);
    QPainter painter(&result);
    painter.drawPixmap(0, 0, source);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(result.rect(), color);
    return result;
}

QColor ReadableTextColor(const QColor& background) {
    const int luma = qRound(0.299 * background.red() + 0.587 * background.green() + 0.114 * background.blue());
    return luma >= 160 ? QColor(0x20, 0x21, 0x24) : QColor(0xFF, 0xFF, 0xFF);
}

}  // namespace

RadialNavigator::RadialNavigator(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_Hover, true);
    setMinimumSize(300, 300);
    initAnimation();
}

RadialNavigator::~RadialNavigator() = default;

// ---- 按钮管理 ----
void RadialNavigator::addButton(const QPixmap& icon, const QString& title, const QString& tooltip,
                                const QColor& background) {
    insertButton(buttons_.size(), icon, title, tooltip, background);
}

void RadialNavigator::insertButton(int index, const QPixmap& icon, const QString& title, const QString& tooltip,
                                   const QColor& background) {
    Button btn;
    btn.icon = icon;
    btn.title = title;
    btn.tooltip = tooltip;
    btn.backgroundColor = background;
    btn.hover = false;
    btn.selected = false;
    btn.data = QVariant(QString("button_%1").arg(index));

    if (index < 0 || index > buttons_.size())
        index = buttons_.size();
    buttons_.insert(index, btn);
    updateButtonPaths();
    update();
}

// ---- 属性 ----
qreal RadialNavigator::outerRadiusRatio() const {
    return outerRadiusRatio_;
}

void RadialNavigator::setOuterRadiusRatio(qreal ratio) {
    ratio = qBound(0.30, ratio, 1.0);
    if (ratio <= innerRadiusRatio_ + 0.02) {
        innerRadiusRatio_ = qMax(0.05, ratio - 0.05);
    }
    if (qFuzzyCompare(outerRadiusRatio_, ratio) && animGroup_->state() != QAbstractAnimation::Running) {
        syncAnimatedValues();
        return;
    }
    outerRadiusRatio_ = ratio;
    syncAnimatedValues();
    updateButtonPaths();
    update();
}

qreal RadialNavigator::innerRadiusRatio() const {
    return innerRadiusRatio_;
}

void RadialNavigator::setInnerRadiusRatio(qreal ratio) {
    ratio = qBound(0.05, ratio, 0.95);
    if (ratio > outerRadiusRatio_ - 0.05) {
        ratio = qMax(0.05, outerRadiusRatio_ - 0.05);
    }
    if (qFuzzyCompare(innerRadiusRatio_, ratio) && animGroup_->state() != QAbstractAnimation::Running) {
        syncAnimatedValues();
        return;
    }
    innerRadiusRatio_ = ratio;
    syncAnimatedValues();
    updateButtonPaths();
    update();
}

qreal RadialNavigator::drawingStartAngle() const {
    return drawStartAngle_;
}

void RadialNavigator::setDrawingStartAngle(qreal angle) {
    if (qFuzzyCompare(drawStartAngle_, angle) && animGroup_->state() != QAbstractAnimation::Running) {
        syncAnimatedValues();
        return;
    }
    drawStartAngle_ = angle;
    syncAnimatedValues();
    updateButtonPaths();
    update();
}

qreal RadialNavigator::switchRadiusRatio() const {
    return switchRadiusRatio_;
}

void RadialNavigator::setSwitchRadiusRatio(qreal ratio) {
    ratio = qBound(0.06, ratio, 0.25);
    if (qFuzzyCompare(switchRadiusRatio_, ratio)) {
        return;
    }
    switchRadiusRatio_ = ratio;
    update();
}

int RadialNavigator::animationDuration() const {
    return animationDuration_;
}

void RadialNavigator::setAnimationDuration(int ms) {
    animationDuration_ = qBound(100, ms, 5000);
    if (animOuter_ != nullptr) {
        animOuter_->setDuration(animationDuration_);
    }
    if (animInner_ != nullptr) {
        animInner_->setDuration(animationDuration_);
    }
    if (animRotate_ != nullptr) {
        animRotate_->setDuration(animationDuration_);
    }
}

bool RadialNavigator::isAnimated() const {
    return animated_;
}

void RadialNavigator::setAnimated(bool animated) {
    if (animated_ == animated) {
        return;
    }
    animated_ = animated;
    if (!animated_ && animGroup_->state() == QAbstractAnimation::Running) {
        animGroup_->stop();
    }
    syncAnimatedValues();
    updateButtonPaths();
    update();
}

bool RadialNavigator::isOpen() const {
    return menuOpen_;
}

void RadialNavigator::setOpen(bool open) {
    if (menuOpen_ == open && animGroup_->state() != QAbstractAnimation::Running) {
        return;
    }
    if (animGroup_->state() == QAbstractAnimation::Running) {
        animGroup_->stop();
    }
    menuOpen_ = open;
    syncAnimatedValues();
    updateButtonPaths();
    update();
}

void RadialNavigator::setCurrentIndex(int index) {
    if (index == currentIndex_)
        return;
    // 清除旧的高亮
    if (currentIndex_ >= 0 && currentIndex_ < buttons_.size())
        buttons_[currentIndex_].selected = false;

    currentIndex_ = index;
    if (index >= 0 && index < buttons_.size())
        buttons_[index].selected = true;
    update();
}

// ---- 事件处理 ----
bool RadialNavigator::event(QEvent* event) {
    switch (event->type()) {
    case QEvent::HoverEnter:
    case QEvent::HoverMove: {
        auto* he = static_cast<QHoverEvent*>(event);
        QPoint pos = he->pos();
        // 更新悬停状态
        for (auto& btn : buttons_) {
            btn.hover = btn.cachedPaintPath.contains(pos);
        }
        switchButtonHover_ = switchButtonArea().contains(pos);
        update();
        return true;  // 已处理
    }
    case QEvent::HoverLeave: {
        for (auto& btn : buttons_) {
            btn.hover = false;
        }
        switchButtonHover_ = false;
        update();
        return true;
    }
    case QEvent::ToolTip: {
        auto* he = static_cast<QHelpEvent*>(event);
        QPoint pos = he->pos();
        QString tip;
        for (int i = 0; i < buttons_.size(); ++i) {
            if (buttons_[i].cachedPaintPath.contains(pos)) {
                tip = buttons_[i].tooltip;
                break;
            }
        }
        if (switchButtonArea().contains(pos))
            tip = menuOpen_ ? tr("点击收起") : tr("点击展开");
        if (!tip.isEmpty())
            QToolTip::showText(he->globalPos(), tip, this);
        return true;
    }
    default:
        break;
    }
    return QWidget::event(event);
}

void RadialNavigator::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        dragStartGlobalPos_ = event->globalPos();
        dragStartWindowPos_ = pos();
        isDragging_ = false;  // 初始不认为拖动
    }
    QWidget::mousePressEvent(event);
}

void RadialNavigator::mouseMoveEvent(QMouseEvent* event) {
    if (event->buttons() & Qt::LeftButton) {
        QPoint delta = event->globalPos() - dragStartGlobalPos_;
        if (delta.manhattanLength() > 5) {
            isDragging_ = true;  // 位移足够，确认为拖动
            move(dragStartWindowPos_ + delta);
        }
        // 若位移不足，isDragging_ 保持 false
    }
    QWidget::mouseMoveEvent(event);
}

void RadialNavigator::changeEvent(QEvent* event) {
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange ||
        event->type() == QEvent::ApplicationPaletteChange) {
        update();
    }
    QWidget::changeEvent(event);
}

void RadialNavigator::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        QWidget::mouseReleaseEvent(event);
        return;
    }

    if (isDragging_) {
        // 发生了拖动，不触发点击
        isDragging_ = false;
        event->accept();
        return;
    }

    // 未拖动 → 视为点击
    QPoint pos = event->pos();
    if (switchButtonArea().contains(pos)) {
        onSwitchButtonClicked();
        event->accept();
        return;
    }
    if (menuOpen_ && animGroup_->state() != QAbstractAnimation::Running) {
        for (int i = 0; i < buttons_.size(); ++i) {
            if (buttons_[i].cachedPaintPath.contains(pos)) {
                emit buttonClicked(i);
                event->accept();
                return;
            }
        }
    }
    QWidget::mouseReleaseEvent(event);
}

// ---- 绘制 ----
void RadialNavigator::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    drawButtons(&painter);
    drawSwitchButton(&painter);
}

void RadialNavigator::drawSwitchButton(QPainter* painter) {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    QPainterPath path = switchButtonArea();
    QColor bgColor = menuOpen_ ? theme.accent.pressed : theme.accent.accent;
    painter->fillPath(path, bgColor);
    if (switchButtonHover_) {
        painter->fillPath(path, WithAlpha(theme.accent.text, 60));
    }

    const QPixmap source =
        menuOpen_ ? QPixmap(":/resources/icons/svg/collapse.svg") : QPixmap(":/resources/icons/svg/expand.svg");
    const QPixmap icon = TintedPixmap(source, theme.accent.text);
    QRectF rect = path.boundingRect();
    rect = rect.marginsRemoved(QMarginsF(rect.width() / 4, rect.height() / 4, rect.width() / 4, rect.height() / 4));
    painter->drawPixmap(rect, icon, icon.rect());
}

void RadialNavigator::drawButtons(QPainter* painter) {
    // 如果动画运行中或菜单打开，才绘制按钮
    if (animGroup_->state() != QAbstractAnimation::Running && !menuOpen_)
        return;

    const int count = buttons_.size();
    if (count == 0)
        return;

    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    const qreal radian = 2 * M_PI / count;
    const qreal startRadian = getDrawingStartRadian();
    const qreal innerR = getInnerRadius();
    const qreal outerR = getOuterRadius();
    const qreal midR = (outerR + innerR) / 2.0;

    for (int i = 0; i < count; ++i) {
        const Button& btn = buttons_[i];
        QPainterPath path = btn.cachedPaintPath;

        // 背景：调用方给了颜色就用调用方的，否则跟随主题强调色
        QColor bgColor = btn.backgroundColor;
        if (!bgColor.isValid()) {
            bgColor = theme.accent.accent;
            bgColor.setAlpha(theme.dark ? 190 : 170);
        }
        painter->fillPath(path, bgColor);
        const QColor primaryText = btn.backgroundColor.isValid() ? ReadableTextColor(bgColor) : theme.ink;

        if (btn.selected) {
            painter->strokePath(btn.cachedHoverPath.isEmpty() ? btn.cachedPaintPath : btn.cachedHoverPath,
                                QPen(theme.accent.accent, 2));
        }
        if (btn.hover) {
            const QColor overlay =
                btn.backgroundColor.isValid() ? WithAlpha(theme.accent.text, 60) : WithAlpha(theme.accent.soft, 170);
            painter->fillPath(btn.cachedHoverPath.isEmpty() ? btn.cachedPaintPath : btn.cachedHoverPath, overlay);
        }

        // 图标 + 标题：在扇区中心直接横排绘制，不随扇区旋转，避免下半圈文字倒置
        const qreal thickness = outerR - innerR;
        const qreal centerDeg = getDrawingStartAngleDeg() + (360.0 / count) * (i + 0.5);
        const qreal centerRad = degToRad(centerDeg);
        const QPointF anchor(width() / 2.0 + midR * std::cos(centerRad), height() / 2.0 - midR * std::sin(centerRad));
        const QString& text = btn.title;
        const bool hasText = animGroup_->state() != QAbstractAnimation::Running && !text.isEmpty();

        qreal iconSize = thickness * (hasText ? 0.50 : 0.60);
        if (iconSize < 8)
            iconSize = 8;
        const QPointF iconCenter = anchor - QPointF(0.0, hasText ? thickness * 0.18 : 0.0);
        const QRectF iconRect(iconCenter.x() - iconSize / 2.0, iconCenter.y() - iconSize / 2.0, iconSize, iconSize);
        painter->save();
        painter->drawPixmap(iconRect, btn.icon, btn.icon.rect());

        if (hasText) {
            qreal fontPx = thickness * 0.22;
            if (fontPx < 8)
                fontPx = 8;
            QFont font = painter->font();
            font.setPixelSize(qRound(fontPx));
            font.setBold(true);
            painter->setFont(font);
            painter->setPen(primaryText);

            const qreal arcWidth = 2.0 * midR * std::sin(M_PI / count) * 0.82;
            const qreal maxW = qMax(12.0, qMin(thickness * 0.9, arcWidth));
            QRectF textRect = painter->fontMetrics().boundingRect(text);
            if (textRect.width() > maxW) {
                font.setPixelSize(qMax(8, qRound(font.pixelSize() * maxW / textRect.width())));
                painter->setFont(font);
            }
            const QRectF titleRect(anchor.x() - maxW / 2.0, anchor.y() + thickness * 0.12, maxW, thickness * 0.34);
            painter->drawText(titleRect, Qt::AlignCenter, text);
        }
        painter->restore();

        // 分割线（扇区边界）
        QPointF p1(width() / 2 + outerR * std::cos(radian * i + startRadian),
                   height() / 2 - outerR * std::sin(radian * i + startRadian));
        QPointF p2(width() / 2 + innerR * std::cos(radian * i + startRadian),
                   height() / 2 - innerR * std::sin(radian * i + startRadian));
        painter->save();
        const QColor line =
            btn.backgroundColor.isValid() ? WithAlpha(ReadableTextColor(bgColor), 160) : WithAlpha(theme.border, 220);
        painter->setPen(QPen(line, 1.0));
        painter->drawLine(p1, p2);
        painter->restore();
    }
}

// ---- 几何计算 ----
qreal RadialNavigator::getOuterRadius() const {
    qreal r = qMin(width(), height()) / 2.0;
    return animated_ ? r * animeOuterRatio_ : r * outerRadiusRatio_;
}

qreal RadialNavigator::getInnerRadius() const {
    qreal r = qMin(width(), height()) / 2.0;
    return animated_ ? r * animeInnerRatio_ : r * innerRadiusRatio_;
}

qreal RadialNavigator::getDrawingStartAngleDeg() const {
    return animated_ ? animeStartAngle_ : drawStartAngle_;
}

qreal RadialNavigator::getDrawingStartRadian() const {
    return degToRad(getDrawingStartAngleDeg());
}

QPainterPath RadialNavigator::switchButtonArea() const {
    qreal r = qMin(width(), height()) * switchRadiusRatio_;
    qreal d = 2 * r;
    QRectF rect((width() - d) / 2, (height() - d) / 2, d, d);
    QPainterPath path;
    path.addEllipse(rect);
    return path;
}

QPainterPath RadialNavigator::buttonArea(int index, bool hover) const {
    int count = buttons_.size();
    if (count == 0 || index < 0 || index >= count)
        return QPainterPath();

    qreal outerR = getOuterRadius();
    qreal innerR = getInnerRadius();
    qreal angle = 360.0 / count;
    qreal radian = 2 * M_PI / count;
    qreal startRadian = getDrawingStartRadian();
    qreal startDeg = getDrawingStartAngleDeg();

    qreal usedOuter = outerR;
    qreal usedInner = innerR;
    qreal offsetDeg = 0.0;

    if (hover) {
        // 悬停放大：外扩、内缩
        qreal inc = innerR * HOVER_SCALE_FACTOR;
        usedOuter += inc;
        usedInner -= inc;
        offsetDeg = HOVER_OFFSET_DEG;
    }

    QPointF startPos(width() / 2 + usedOuter * std::cos(radian * index + startRadian - degToRad(offsetDeg)),
                     height() / 2 - usedOuter * std::sin(radian * index + startRadian - degToRad(offsetDeg)));

    QRectF outerRect(0, 0, 2 * usedOuter, 2 * usedOuter);
    outerRect.moveCenter(QPointF(width() / 2, height() / 2));
    QRectF innerRect(0, 0, 2 * usedInner, 2 * usedInner);
    innerRect.moveCenter(QPointF(width() / 2, height() / 2));

    QPainterPath path(startPos);
    path.arcTo(outerRect, startDeg + angle * index - offsetDeg, angle + 2 * offsetDeg);
    QPointF endPos(width() / 2 + usedInner * std::cos(radian * (index + 1) + startRadian + degToRad(offsetDeg)),
                   height() / 2 - usedInner * std::sin(radian * (index + 1) + startRadian + degToRad(offsetDeg)));
    path.lineTo(endPos);
    path.arcTo(innerRect, startDeg + angle * (index + 1) + offsetDeg, -angle - 2 * offsetDeg);
    path.closeSubpath();
    return path;
}

void RadialNavigator::updateButtonPaths() {
    int count = buttons_.size();
    if (count == 0)
        return;
    for (int i = 0; i < count; ++i) {
        buttons_[i].cachedPaintPath = buttonArea(i, false);
        buttons_[i].cachedHoverPath = buttonArea(i, true);
    }
}

// ---- 动画 ----
void RadialNavigator::initAnimation() {
    animGroup_ = new QParallelAnimationGroup(this);

    animOuter_ = new QVariantAnimation(this);
    animOuter_->setDuration(animationDuration_);
    connect(animOuter_, &QVariantAnimation::valueChanged, [this](const QVariant& v) {
        animeOuterRatio_ = v.toDouble();
        updateButtonPaths();
        update();
    });

    animInner_ = new QVariantAnimation(this);
    animInner_->setDuration(animationDuration_);
    connect(animInner_, &QVariantAnimation::valueChanged, [this](const QVariant& v) {
        animeInnerRatio_ = v.toDouble();
        updateButtonPaths();
        update();
    });

    animRotate_ = new QVariantAnimation(this);
    animRotate_->setDuration(animationDuration_);
    connect(animRotate_, &QVariantAnimation::valueChanged, [this](const QVariant& v) {
        animeStartAngle_ = v.toDouble();
        updateButtonPaths();
        update();
    });

    animGroup_->addAnimation(animOuter_);
    animGroup_->addAnimation(animInner_);
    animGroup_->addAnimation(animRotate_);

    connect(animGroup_, &QParallelAnimationGroup::finished, [this]() {
        menuOpen_ = !menuOpen_;
        syncAnimatedValues();
        updateButtonPaths();
        update();
    });

    // 初始化动画缓存值
    syncAnimatedValues();
}

void RadialNavigator::syncAnimatedValues() {
    if (animGroup_ != nullptr && animGroup_->state() == QAbstractAnimation::Running) {
        return;
    }
    animeOuterRatio_ = outerRadiusRatio_;
    animeInnerRatio_ = innerRadiusRatio_;
    animeStartAngle_ = drawStartAngle_;
}

void RadialNavigator::onSwitchButtonClicked() {
    if (animGroup_->state() == QAbstractAnimation::Running)
        return;

    if (!animated_) {
        menuOpen_ = !menuOpen_;
        syncAnimatedValues();
        updateButtonPaths();
        update();
        return;
    }

    if (menuOpen_) {  // 收起
        animOuter_->setStartValue(outerRadiusRatio_);
        animOuter_->setEndValue(switchRadiusRatio_);
        animInner_->setStartValue(innerRadiusRatio_);
        animInner_->setEndValue(switchRadiusRatio_);
        // 旋转动画：中间反转
        animRotate_->setKeyValueAt(0.0, drawStartAngle_);
        animRotate_->setKeyValueAt(0.5, drawStartAngle_ - 360.0);
        animRotate_->setKeyValueAt(1.0, drawStartAngle_ + 360.0);
    } else {  // 展开
        animOuter_->setStartValue(switchRadiusRatio_);
        animOuter_->setEndValue(outerRadiusRatio_);
        animInner_->setStartValue(switchRadiusRatio_);
        animInner_->setEndValue(innerRadiusRatio_);
        animRotate_->setKeyValueAt(0.0, drawStartAngle_ + 360.0);
        animRotate_->setKeyValueAt(0.5, drawStartAngle_ - 360.0);
        animRotate_->setKeyValueAt(1.0, drawStartAngle_);
    }
    animGroup_->start();
}