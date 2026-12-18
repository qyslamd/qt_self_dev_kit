#include "pages/ring/radial_navigator.h"

#include <QDebug>
#include <QHelpEvent>
#include <QHoverEvent>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QParallelAnimationGroup>
#include <QToolTip>
#include <QVariantAnimation>
#include <QtMath>
#include <cmath>

static inline qreal degToRad(qreal deg) {
    return deg * M_PI / 180.0;
}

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
    if (qFuzzyCompare(outerRadiusRatio_, ratio))
        return;
    outerRadiusRatio_ = ratio;
    updateButtonPaths();
    update();
}

qreal RadialNavigator::innerRadiusRatio() const {
    return innerRadiusRatio_;
}

void RadialNavigator::setInnerRadiusRatio(qreal ratio) {
    if (qFuzzyCompare(innerRadiusRatio_, ratio))
        return;
    innerRadiusRatio_ = ratio;
    updateButtonPaths();
    update();
}

qreal RadialNavigator::drawingStartAngle() const {
    return drawStartAngle_;
}

void RadialNavigator::setDrawingStartAngle(qreal angle) {
    if (qFuzzyCompare(drawStartAngle_, angle))
        return;
    drawStartAngle_ = angle;
    updateButtonPaths();
    update();
}

bool RadialNavigator::isAnimated() const {
    return animated_;
}

void RadialNavigator::setAnimated(bool animated) {
    animated_ = animated;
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
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    //   drawWindowBackground(&painter);
    drawSwitchButton(&painter);
    drawButtons(&painter);
}

void RadialNavigator::drawWindowBackground(QPainter* painter) {
    QLinearGradient grad(0, 0, width(), height());
    if (menuOpen_) {
        grad.setColorAt(0.0, QColor(0xFFD26F));
        grad.setColorAt(1.0, QColor(0x3677FF));
    } else {
        grad.setColorAt(0.0, QColor(0xF97794));
        grad.setColorAt(1.0, QColor(0x623AA2));
    }
    painter->fillRect(rect(), grad);
}

void RadialNavigator::drawSwitchButton(QPainter* painter) {
    QPainterPath path = switchButtonArea();
    QColor bgColor = menuOpen_ ? QColor(255, 127, 80) : QColor(254, 64, 129);
    painter->fillPath(path, bgColor);

    // 图标
    QPixmap icon =
        menuOpen_ ? QPixmap(":/resources/icons/svg/collapse.svg") : QPixmap(":/resources/icons/svg/expand.svg");
    QRectF rect = path.boundingRect();
    rect = rect.marginsRemoved(QMarginsF(rect.width() / 4, rect.height() / 4, rect.width() / 4, rect.height() / 4));
    painter->drawPixmap(rect, icon, icon.rect());

    // 悬停效果
    if (switchButtonHover_) {
        painter->fillPath(path, QColor(255, 255, 255, 70));
    }
}

void RadialNavigator::drawButtons(QPainter* painter) {
    // 如果动画运行中或菜单打开，才绘制按钮
    if (animGroup_->state() != QAbstractAnimation::Running && !menuOpen_)
        return;

    const int count = buttons_.size();
    if (count == 0)
        return;

    for (int i = 0; i < count; ++i) {
        const Button& btn = buttons_[i];
        QPainterPath path = btn.cachedPaintPath;

        qreal radian = 2 * M_PI / count;
        qreal startRadian = getDrawingStartRadian();
        qreal innerR = getInnerRadius();
        qreal outerR = getOuterRadius();
        qreal midR = (outerR + innerR) / 2.0;

        // 背景
        QColor bgColor = btn.backgroundColor;
        if (!bgColor.isValid())
            bgColor = QColor(128, 128, 128, 50);
        painter->fillPath(path, bgColor);
        // checked：正常路径 + 主题色边框
        if (btn.selected) {
            painter->strokePath(btn.cachedHoverPath.isEmpty() ? btn.cachedPaintPath : btn.cachedHoverPath,
                                QPen(QColor(0x1a, 0x23, 0x7e), 2));
        }
        // hover：膨胀路径 + 半透明白
        if (btn.hover) {
            painter->fillPath(btn.cachedHoverPath.isEmpty() ? btn.cachedPaintPath : btn.cachedHoverPath,
                              QColor(220, 220, 220, 100));
        }

        // 图标 + 标题：旋转坐标系到扇区中心，相对坐标正立绘制（借鉴 draw_bagua）。
        // rotate 后相对 -y 指向扇区中心方向，图标/文字正立横排，无倒置/阅读顺序问题。
        qreal iconSize = (outerR - innerR) * 0.6;
        if (iconSize < 8)
            iconSize = 8;
        qreal iconR = (innerR + midR) / 2.0;  // 图标向内，给外圈文字腾位
        qreal textR = (midR + outerR) / 2.0;  // 文字向外
        qreal centerDeg = getDrawingStartAngleDeg() + (360.0 / count) * (i + 0.5);

        painter->save();
        painter->translate(width() / 2.0, height() / 2.0);
        painter->rotate(90.0 - centerDeg);

        // 图标（正立）
        QRectF iconRect(-iconSize / 2.0, -iconR - iconSize / 2.0, iconSize, iconSize);
        painter->drawPixmap(iconRect, btn.icon, btn.icon.rect());

        // 标题（正立横排，动画进行中不绘制）
        const QString& text = btn.title;
        if (animGroup_->state() != QAbstractAnimation::Running && !text.isEmpty()) {
            qreal fontPx = (outerR - innerR) * 0.18;
            QFont font = painter->font();
            font.setPixelSize(fontPx);
            font.setBold(true);
            painter->setFont(font);
            painter->setPen(btn.selected ? QColor(0x1a, 0x23, 0x7e) : QColor(Qt::white));
            // 标题过长则缩小字号，使其落在扇区径向宽度内
            QRectF textRect = painter->fontMetrics().boundingRect(text);
            qreal maxW = (outerR - innerR) * 0.9;
            if (textRect.width() > maxW) {
                font.setPixelSize(fontPx * maxW / textRect.width());
                painter->setFont(font);
                textRect = painter->fontMetrics().boundingRect(text);
            }
            textRect.moveCenter(QPointF(0.0, -textR));
            painter->drawText(textRect, Qt::AlignCenter, text);
        }
        painter->restore();

        // 分割线（扇区边界）
        QPointF p1(width() / 2 + outerR * std::cos(radian * i + startRadian),
                   height() / 2 - outerR * std::sin(radian * i + startRadian));
        QPointF p2(width() / 2 + innerR * std::cos(radian * i + startRadian),
                   height() / 2 - innerR * std::sin(radian * i + startRadian));
        painter->save();
        painter->setPen(QPen(QBrush(Qt::white), 1.0));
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
    qreal r = qMin(width(), height()) * SWITCH_RADIUS_RATIO;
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
    animOuter_->setDuration(1000);
    connect(animOuter_, &QVariantAnimation::valueChanged, [this](const QVariant& v) {
        animeOuterRatio_ = v.toDouble();
        updateButtonPaths();
        update();
    });

    animInner_ = new QVariantAnimation(this);
    animInner_->setDuration(1000);
    connect(animInner_, &QVariantAnimation::valueChanged, [this](const QVariant& v) {
        animeInnerRatio_ = v.toDouble();
        updateButtonPaths();
        update();
    });

    animRotate_ = new QVariantAnimation(this);
    animRotate_->setDuration(1000);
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
        updateButtonPaths();
        update();
    });

    // 初始化动画缓存值
    animeOuterRatio_ = outerRadiusRatio_;
    animeInnerRatio_ = innerRadiusRatio_;
    animeStartAngle_ = drawStartAngle_;
}

void RadialNavigator::onSwitchButtonClicked() {
    if (animGroup_->state() == QAbstractAnimation::Running)
        return;

    if (!animated_) {
        menuOpen_ = !menuOpen_;
        updateButtonPaths();
        update();
        return;
    }

    if (menuOpen_) {  // 收起
        animOuter_->setStartValue(outerRadiusRatio_);
        animOuter_->setEndValue(SWITCH_RADIUS_RATIO);
        animInner_->setStartValue(innerRadiusRatio_);
        animInner_->setEndValue(SWITCH_RADIUS_RATIO);
        // 旋转动画：中间反转
        animRotate_->setKeyValueAt(0.0, drawStartAngle_);
        animRotate_->setKeyValueAt(0.5, drawStartAngle_ - 360.0);
        animRotate_->setKeyValueAt(1.0, drawStartAngle_ + 360.0);
    } else {  // 展开
        animOuter_->setStartValue(SWITCH_RADIUS_RATIO);
        animOuter_->setEndValue(outerRadiusRatio_);
        animInner_->setStartValue(SWITCH_RADIUS_RATIO);
        animInner_->setEndValue(innerRadiusRatio_);
        animRotate_->setKeyValueAt(0.0, drawStartAngle_ + 360.0);
        animRotate_->setKeyValueAt(0.5, drawStartAngle_ - 360.0);
        animRotate_->setKeyValueAt(1.0, drawStartAngle_);
    }
    animGroup_->start();
}