#include "pages/ring/multi_ring_menu.h"

#include "shared/theme_style.h"

#include <QAbstractAnimation>
#include <QEvent>
#include <QFontMetrics>
#include <QHelpEvent>
#include <QHoverEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QParallelAnimationGroup>
#include <QResizeEvent>
#include <QToolTip>
#include <QVariantAnimation>
#include <QtMath>
#include <cmath>

namespace {

constexpr qreal kOuterMargin = 10.0;
constexpr qreal kCenterRatio = 0.17;
constexpr qreal kControlInnerRatio = 0.21;
constexpr qreal kControlOuterRatio = 0.40;
constexpr qreal kMiddleInnerRatio = 0.46;
constexpr qreal kMiddleOuterRatio = 0.70;
constexpr qreal kOuterInnerRatio = 0.76;
constexpr qreal kOuterOuterRatio = 1.00;
constexpr qreal kControlStartAngle = 45.0;
constexpr qreal kMiddleStartAngle = 30.0;
constexpr qreal kOuterStartAngle = 0.0;
constexpr int kControlCount = 4;
constexpr int kMiddleCount = 6;
constexpr int kOuterCount = 8;
constexpr int kMaxButtons = kMiddleCount + kOuterCount;
constexpr int kAnimationMs = 420;
constexpr qreal kHoverGrow = 2.0;
constexpr qreal kHoverAngle = 1.5;

constexpr MultiRingMenu::ControlButton kControlOrder[kControlCount] = {
    MultiRingMenu::ControlButton::RotateLeft,
    MultiRingMenu::ControlButton::Settings,
    MultiRingMenu::ControlButton::RotateRight,
    MultiRingMenu::ControlButton::Close,
};

QColor WithAlpha(const QColor& color, int alpha) {
    QColor result = color;
    result.setAlpha(alpha);
    return result;
}

QPointF PolarPoint(const QPointF& center, qreal radius, qreal angle_deg) {
    const qreal rad = qDegreesToRadians(angle_deg);
    return QPointF(center.x() + radius * std::cos(rad), center.y() - radius * std::sin(rad));
}

QPainterPath CirclePath(const QPointF& center, qreal radius) {
    QPainterPath path;
    if (radius > 0.5) {
        path.addEllipse(center, radius, radius);
    }
    return path;
}

QPainterPath RingPath(const QPointF& center, qreal outer_radius, qreal inner_radius) {
    QPainterPath path;
    path.setFillRule(Qt::OddEvenFill);
    if (outer_radius > 0.5) {
        path.addEllipse(center, outer_radius, outer_radius);
    }
    if (inner_radius > 0.5) {
        path.addEllipse(center, inner_radius, inner_radius);
    }
    return path;
}

QPainterPath SectorPath(const QPointF& center, qreal inner_radius, qreal outer_radius, qreal start_deg,
                        qreal span_deg) {
    if (outer_radius <= 0.5 || span_deg <= 0.0) {
        return QPainterPath();
    }
    inner_radius = qBound(0.0, inner_radius, outer_radius - 0.5);
    const QRectF outer_rect(center.x() - outer_radius, center.y() - outer_radius, outer_radius * 2.0,
                            outer_radius * 2.0);
    QPainterPath path(PolarPoint(center, outer_radius, start_deg));
    path.arcTo(outer_rect, start_deg, span_deg);
    if (inner_radius <= 0.5) {
        path.lineTo(center);
    } else {
        const QRectF inner_rect(center.x() - inner_radius, center.y() - inner_radius, inner_radius * 2.0,
                                inner_radius * 2.0);
        path.lineTo(PolarPoint(center, inner_radius, start_deg + span_deg));
        path.arcTo(inner_rect, start_deg + span_deg, -span_deg);
    }
    path.closeSubpath();
    return path;
}

void DrawArcArrow(QPainter& painter, const QPointF& center, qreal arc_radius, qreal start_deg, qreal sweep_deg) {
    const QRectF rect(center.x() - arc_radius, center.y() - arc_radius, arc_radius * 2.0, arc_radius * 2.0);
    QPainterPath path;
    path.arcMoveTo(rect, start_deg);
    path.arcTo(rect, start_deg, sweep_deg);
    painter.drawPath(path);

    const qreal end_deg = start_deg + sweep_deg;
    const QPointF tip = PolarPoint(center, arc_radius, end_deg);
    const qreal rad = qDegreesToRadians(end_deg);
    const qreal sign = sweep_deg >= 0.0 ? 1.0 : -1.0;
    const QPointF direction(-std::sin(rad) * sign, -std::cos(rad) * sign);
    const qreal head = arc_radius * 0.45;
    const QPointF back = tip - direction * head;
    const QPointF normal(-direction.y(), direction.x());
    painter.drawLine(tip, back + normal * (head * 0.55));
    painter.drawLine(tip, back - normal * (head * 0.55));
}

void DrawControlGlyph(QPainter& painter, MultiRingMenu::ControlButton button, const QPointF& center, qreal thickness,
                      const QColor& color) {
    painter.save();
    painter.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    const qreal extent = thickness * 0.30;

    switch (button) {
    case MultiRingMenu::ControlButton::Close: {
        const qreal half = extent * 0.75;
        painter.drawLine(center + QPointF(-half, -half), center + QPointF(half, half));
        painter.drawLine(center + QPointF(-half, half), center + QPointF(half, -half));
        break;
    }
    case MultiRingMenu::ControlButton::Settings: {
        const qreal half = extent;
        const qreal row_offsets[3] = {-extent * 0.62, 0.0, extent * 0.62};
        const qreal knob_offsets[3] = {-extent * 0.35, extent * 0.30, -extent * 0.05};
        for (int i = 0; i < 3; ++i) {
            const qreal y = center.y() + row_offsets[i];
            painter.drawLine(QPointF(center.x() - half, y), QPointF(center.x() + half, y));
            painter.setBrush(color);
            painter.drawEllipse(QPointF(center.x() + knob_offsets[i], y), 1.8, 1.8);
            painter.setBrush(Qt::NoBrush);
        }
        break;
    }
    case MultiRingMenu::ControlButton::RotateLeft:
        DrawArcArrow(painter, center, extent * 0.85, 45.0, 250.0);
        break;
    case MultiRingMenu::ControlButton::RotateRight:
        DrawArcArrow(painter, center, extent * 0.85, 135.0, -250.0);
        break;
    }
    painter.restore();
}

}  // namespace

MultiRingMenu::MultiRingMenu(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_Hover, true);
    setMinimumSize(360, 360);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    InitAnimation();
    RebuildGeometry();
}

MultiRingMenu::~MultiRingMenu() = default;

QSize MultiRingMenu::sizeHint() const {
    return QSize(440, 440);
}

// ---- 按钮数据 ----
int MultiRingMenu::AddButton(const QPixmap& icon, const QString& title, const QString& tooltip, const QVariant& data) {
    if (buttons_.size() >= kMaxButtons) {
        return -1;
    }
    Button button;
    button.icon = icon;
    button.title = title;
    button.tooltip = tooltip;
    button.data = data;
    buttons_.append(button);
    RebuildGeometry();
    update();
    return buttons_.size() - 1;
}

int MultiRingMenu::ButtonCount() const {
    return buttons_.size();
}

QString MultiRingMenu::ButtonTitle(int index) const {
    return index >= 0 && index < buttons_.size() ? buttons_[index].title : QString();
}

QVariant MultiRingMenu::ButtonData(int index) const {
    return index >= 0 && index < buttons_.size() ? buttons_[index].data : QVariant();
}

void MultiRingMenu::SetButtonCheckable(int index, bool checkable) {
    if (index < 0 || index >= buttons_.size()) {
        return;
    }
    buttons_[index].checkable = checkable;
    if (!checkable) {
        buttons_[index].checked = false;
    }
    update();
}

bool MultiRingMenu::IsButtonCheckable(int index) const {
    return index >= 0 && index < buttons_.size() && buttons_[index].checkable;
}

void MultiRingMenu::SetButtonChecked(int index, bool checked) {
    if (index < 0 || index >= buttons_.size() || !buttons_[index].checkable) {
        return;
    }
    buttons_[index].checked = checked;
    update();
}

bool MultiRingMenu::IsButtonChecked(int index) const {
    return index >= 0 && index < buttons_.size() && buttons_[index].checked;
}

// ---- 展开与旋转 ----
bool MultiRingMenu::IsOpen() const {
    return open_;
}

void MultiRingMenu::SetOpen(bool open, bool animated) {
    const bool changed = (open_ != open);
    if (!changed && anim_group_->state() != QAbstractAnimation::Running) {
        return;
    }
    anim_group_->stop();
    open_ = open;
    ClearHover();
    if (!animated) {
        progress_ = open_ ? 1.0 : 0.0;
        spin_deg_ = 0.0;
        RebuildGeometry();
        update();
        if (changed) {
            emit OpenChanged(open_);
        }
        return;
    }
    progress_anim_->setStartValue(progress_);
    progress_anim_->setEndValue(open_ ? 1.0 : 0.0);
    spin_anim_->setStartValue(0.0);
    spin_anim_->setEndValue(open_ ? 360.0 : -360.0);
    anim_group_->start();
    update();
    if (changed) {
        emit OpenChanged(open_);
    }
}

qreal MultiRingMenu::RotationDegrees() const {
    return rotation_deg_;
}

void MultiRingMenu::RotateBy(qreal degrees) {
    qreal next = std::fmod(rotation_deg_ + degrees, 360.0);
    if (next > 180.0) {
        next -= 360.0;
    }
    if (next <= -180.0) {
        next += 360.0;
    }
    rotation_deg_ = next;
    RebuildGeometry();
    update();
}

qreal MultiRingMenu::RotationStep() const {
    return rotation_step_;
}

void MultiRingMenu::SetRotationStep(qreal degrees) {
    if (degrees > 0.0) {
        rotation_step_ = degrees;
    }
}

// ---- 动画与几何 ----
void MultiRingMenu::InitAnimation() {
    anim_group_ = new QParallelAnimationGroup(this);

    progress_anim_ = new QVariantAnimation(this);
    progress_anim_->setDuration(kAnimationMs);
    progress_anim_->setEasingCurve(QEasingCurve::OutCubic);
    connect(progress_anim_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        progress_ = value.toDouble();
        RebuildGeometry();
        update();
    });

    spin_anim_ = new QVariantAnimation(this);
    spin_anim_->setDuration(kAnimationMs);
    spin_anim_->setEasingCurve(QEasingCurve::InOutCubic);
    connect(spin_anim_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        spin_deg_ = value.toDouble();
        RebuildGeometry();
        update();
    });

    anim_group_->addAnimation(progress_anim_);
    anim_group_->addAnimation(spin_anim_);
    connect(anim_group_, &QParallelAnimationGroup::finished, this, [this]() {
        progress_ = open_ ? 1.0 : 0.0;
        spin_deg_ = 0.0;
        RebuildGeometry();
        update();
    });
}

void MultiRingMenu::RebuildGeometry() {
    button_geometry_.clear();
    control_geometry_.clear();
    ring_paths_.clear();
    switch_path_ = QPainterPath();
    center_ = QPointF();
    radius_ = 0.0;

    const qreal r = qMin(width(), height()) / 2.0 - kOuterMargin;
    if (r <= 1.0) {
        return;
    }
    center_ = QPointF(width() / 2.0, height() / 2.0);
    radius_ = r;
    const qreal center_r = r * kCenterRatio;
    switch_path_ = CirclePath(center_, center_r);
    if (progress_ <= 0.001) {
        return;
    }

    const qreal p = qBound(0.0, progress_, 1.0);
    const auto scaled = [&](qreal ratio) { return center_r + (r * ratio - center_r) * p; };

    ring_paths_.append(RingPath(center_, scaled(kControlOuterRatio), scaled(kControlInnerRatio)));
    ring_paths_.append(RingPath(center_, scaled(kMiddleOuterRatio), scaled(kMiddleInnerRatio)));
    ring_paths_.append(RingPath(center_, scaled(kOuterOuterRatio), scaled(kOuterInnerRatio)));

    const auto make_geometry = [&](qreal inner, qreal outer, qreal start_deg, qreal span_deg) {
        SectorGeometry geom;
        geom.inner_radius = inner;
        geom.outer_radius = outer;
        const qreal mid_angle = start_deg + span_deg / 2.0;
        const qreal mid_radius = (inner + outer) / 2.0;
        geom.anchor = PolarPoint(center_, mid_radius, mid_angle);
        geom.text_width = 2.0 * mid_radius * std::sin(qDegreesToRadians(span_deg) / 2.0) * 0.82;
        geom.paint_path = SectorPath(center_, inner, outer, start_deg, span_deg);
        geom.hover_path = SectorPath(center_, qMax(0.0, inner - kHoverGrow), outer + kHoverGrow,
                                     start_deg - kHoverAngle, span_deg + 2.0 * kHoverAngle);
        return geom;
    };

    control_geometry_.reserve(kControlCount);
    for (int i = 0; i < kControlCount; ++i) {
        const qreal start_deg = kControlStartAngle + 90.0 * i;
        control_geometry_.append(
            make_geometry(scaled(kControlInnerRatio), scaled(kControlOuterRatio), start_deg, 90.0));
    }

    button_geometry_.reserve(buttons_.size());
    const qreal item_rotation = rotation_deg_ + spin_deg_;
    for (int i = 0; i < buttons_.size() && i < kMaxButtons; ++i) {
        if (i < kMiddleCount) {
            const qreal span = 360.0 / kMiddleCount;
            const qreal start_deg = kMiddleStartAngle + item_rotation + i * span;
            button_geometry_.append(
                make_geometry(scaled(kMiddleInnerRatio), scaled(kMiddleOuterRatio), start_deg, span));
        } else {
            const int outer_index = i - kMiddleCount;
            const qreal span = 360.0 / kOuterCount;
            const qreal start_deg = kOuterStartAngle + item_rotation + outer_index * span;
            button_geometry_.append(make_geometry(scaled(kOuterInnerRatio), scaled(kOuterOuterRatio), start_deg, span));
        }
    }
}

// ---- 交互 ----
bool MultiRingMenu::event(QEvent* event) {
    switch (event->type()) {
    case QEvent::HoverEnter:
    case QEvent::HoverMove:
        UpdateHover(static_cast<QHoverEvent*>(event)->pos());
        return true;
    case QEvent::HoverLeave:
        ClearHover();
        return true;
    case QEvent::ToolTip: {
        auto* help_event = static_cast<QHelpEvent*>(event);
        const QString tip = ToolTipAt(help_event->pos());
        if (!tip.isEmpty()) {
            QToolTip::showText(help_event->globalPos(), tip, this);
        }
        return true;
    }
    default:
        break;
    }
    return QWidget::event(event);
}

void MultiRingMenu::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    RebuildGeometry();
}

void MultiRingMenu::changeEvent(QEvent* event) {
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange ||
        event->type() == QEvent::ApplicationPaletteChange) {
        update();
    }
    QWidget::changeEvent(event);
}

void MultiRingMenu::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    if (anim_group_->state() == QAbstractAnimation::Running) {
        event->accept();
        return;
    }

    const QPoint pos = event->pos();
    if (switch_path_.contains(pos)) {
        ToggleOpen();
        event->accept();
        return;
    }
    if (!open_ || progress_ < 0.999) {
        QWidget::mouseReleaseEvent(event);
        return;
    }

    const int control = HitTestControl(pos);
    if (control >= 0) {
        HandleControl(kControlOrder[control]);
        UpdateHover(pos);
        event->accept();
        return;
    }

    const int index = HitTestButton(pos);
    if (index >= 0) {
        emit ButtonClicked(index);
        if (buttons_[index].checkable) {
            buttons_[index].checked = !buttons_[index].checked;
            update();
            emit ButtonToggled(index, buttons_[index].checked);
        }
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void MultiRingMenu::UpdateHover(const QPoint& pos) {
    if (anim_group_->state() == QAbstractAnimation::Running) {
        ClearHover();
        return;
    }
    const bool switch_hover = switch_path_.contains(pos);
    const bool interactive = open_ && progress_ >= 0.999;
    const int control = interactive ? HitTestControl(pos) : -1;
    const int button = interactive ? HitTestButton(pos) : -1;
    if (switch_hover == hover_switch_ && control == hover_control_ && button == hover_button_) {
        return;
    }
    hover_switch_ = switch_hover;
    hover_control_ = control;
    hover_button_ = button;
    if (switch_hover || control >= 0 || button >= 0) {
        setCursor(Qt::PointingHandCursor);
    } else {
        unsetCursor();
    }
    update();
}

void MultiRingMenu::ClearHover() {
    if (!hover_switch_ && hover_control_ < 0 && hover_button_ < 0) {
        return;
    }
    hover_switch_ = false;
    hover_control_ = -1;
    hover_button_ = -1;
    unsetCursor();
    update();
}

void MultiRingMenu::ToggleOpen() {
    SetOpen(!open_, true);
}

void MultiRingMenu::HandleControl(ControlButton button) {
    if (button == ControlButton::RotateLeft) {
        RotateBy(rotation_step_);
    } else if (button == ControlButton::RotateRight) {
        RotateBy(-rotation_step_);
    }
    emit ControlClicked(button);
}

int MultiRingMenu::HitTestControl(const QPoint& pos) const {
    if (progress_ < 0.999) {
        return -1;
    }
    for (int i = 0; i < control_geometry_.size(); ++i) {
        if (control_geometry_[i].paint_path.contains(pos)) {
            return i;
        }
    }
    return -1;
}

int MultiRingMenu::HitTestButton(const QPoint& pos) const {
    if (progress_ < 0.999) {
        return -1;
    }
    for (int i = 0; i < button_geometry_.size(); ++i) {
        if (button_geometry_[i].paint_path.contains(pos)) {
            return i;
        }
    }
    return -1;
}

QString MultiRingMenu::ToolTipAt(const QPoint& pos) const {
    if (switch_path_.contains(pos)) {
        return open_ ? QStringLiteral("收起") : QStringLiteral("展开");
    }
    if (!open_ || progress_ < 0.999) {
        return QString();
    }
    const int control = HitTestControl(pos);
    if (control >= 0) {
        switch (kControlOrder[control]) {
        case ControlButton::Close:
            return QStringLiteral("关闭");
        case ControlButton::Settings:
            return QStringLiteral("设置");
        case ControlButton::RotateLeft:
            return QStringLiteral("向左旋转");
        case ControlButton::RotateRight:
            return QStringLiteral("向右旋转");
        }
    }
    const int button = HitTestButton(pos);
    if (button >= 0) {
        const Button& item = buttons_[button];
        return item.tooltip.isEmpty() ? item.title : item.tooltip;
    }
    return QString();
}

// ---- 绘制 ----
void MultiRingMenu::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();

    if (progress_ > 0.001) {
        DrawTrack(painter, theme);
        DrawButtons(painter, theme);
        DrawControls(painter, theme);
    }
    DrawSwitch(painter, theme);
}

void MultiRingMenu::DrawTrack(QPainter& painter, const theme_style::ThemePalette& theme) const {
    if (ring_paths_.isEmpty()) {
        return;
    }
    QColor fill = theme.surface_alt;
    if (!theme.dark) {
        fill = fill.darker(104);
    }
    painter.save();
    painter.setBrush(theme.HasMaterial() ? theme.glass_panel : WithAlpha(fill, theme.dark ? 205 : 255));
    painter.setPen(QPen(WithAlpha(theme.border, theme.dark ? 170 : 220), 1.0));
    for (const QPainterPath& path : ring_paths_) {
        painter.drawPath(path);
    }
    painter.restore();
}

void MultiRingMenu::DrawButtons(QPainter& painter, const theme_style::ThemePalette& theme) const {
    if (progress_ <= 0.001 || buttons_.isEmpty() || button_geometry_.isEmpty()) {
        return;
    }

    // 选中态底色
    painter.save();
    painter.setPen(Qt::NoPen);
    painter.setBrush(WithAlpha(theme.accent.accent, theme.dark ? 88 : 58));
    for (int i = 0; i < buttons_.size() && i < button_geometry_.size(); ++i) {
        if (buttons_[i].checked) {
            painter.drawPath(button_geometry_[i].paint_path);
        }
    }

    // 悬停底色画在最上层，避免被相邻扇区盖住
    if (hover_button_ >= 0 && hover_button_ < buttons_.size() && hover_button_ < button_geometry_.size()) {
        const bool checked = buttons_[hover_button_].checked;
        painter.setBrush(WithAlpha(theme.accent.accent, theme.dark ? (checked ? 118 : 72) : (checked ? 92 : 46)));
        painter.drawPath(button_geometry_[hover_button_].hover_path);
    }
    painter.restore();

    // 分隔线
    painter.save();
    painter.setPen(QPen(WithAlpha(theme.border, 200), 1.0));
    const int ring_starts[2] = {0, kMiddleCount};
    const int ring_counts[2] = {kMiddleCount, kOuterCount};
    const qreal ring_starts_deg[2] = {kMiddleStartAngle, kOuterStartAngle};
    const qreal item_rotation = rotation_deg_ + spin_deg_;
    for (int ring = 0; ring < 2; ++ring) {
        const int start_index = ring_starts[ring];
        if (start_index >= button_geometry_.size()) {
            continue;
        }
        const SectorGeometry& sample = button_geometry_[start_index];
        const qreal inner = sample.inner_radius + 1.0;
        const qreal outer = sample.outer_radius - 1.0;
        if (outer <= inner + 0.5) {
            continue;
        }
        const qreal span = 360.0 / ring_counts[ring];
        for (int i = 0; i < ring_counts[ring] && start_index + i < button_geometry_.size(); ++i) {
            const qreal angle = ring_starts_deg[ring] + item_rotation + span * i;
            painter.drawLine(PolarPoint(center_, inner, angle), PolarPoint(center_, outer, angle));
        }
    }
    painter.restore();

    // 选中/悬停描边
    painter.save();
    painter.setBrush(Qt::NoBrush);
    for (int i = 0; i < buttons_.size() && i < button_geometry_.size(); ++i) {
        if (!buttons_[i].checked) {
            continue;
        }
        painter.setPen(QPen(WithAlpha(theme.accent.accent, 200), 1.2));
        painter.drawPath(button_geometry_[i].paint_path);
    }
    if (hover_button_ >= 0 && hover_button_ < button_geometry_.size()) {
        painter.setPen(QPen(WithAlpha(theme.accent.accent, 160), 1.2));
        painter.drawPath(button_geometry_[hover_button_].hover_path);
    }
    painter.restore();

    // 图标与文字
    for (int i = 0; i < buttons_.size() && i < button_geometry_.size(); ++i) {
        const Button& button = buttons_[i];
        const SectorGeometry& geom = button_geometry_[i];
        const qreal thickness = geom.outer_radius - geom.inner_radius;
        if (thickness <= 1.0) {
            continue;
        }
        const bool active = button.checked || i == hover_button_;
        const QColor foreground = active ? theme.accent.accent : theme.ink;

        if (!button.icon.isNull()) {
            const qreal icon_size = qBound(12.0, thickness * 0.56, 28.0);
            const bool has_title = !button.title.isEmpty();
            const QPointF icon_center = geom.anchor - QPointF(0.0, has_title ? thickness * 0.18 : 0.0);
            const QRectF icon_rect(icon_center.x() - icon_size / 2.0, icon_center.y() - icon_size / 2.0, icon_size,
                                   icon_size);
            painter.drawPixmap(icon_rect, button.icon, button.icon.rect());
            if (has_title) {
                QFont font = painter.font();
                font.setPixelSize(qBound(9, qRound(thickness * 0.27), 11));
                font.setWeight(active ? QFont::DemiBold : QFont::Normal);
                painter.setFont(font);
                painter.setPen(foreground);
                const QFontMetrics metrics(font);
                const QString text = metrics.elidedText(button.title, Qt::ElideRight, qMax(1, qRound(geom.text_width)));
                const QRectF text_rect(geom.anchor.x() - geom.text_width / 2.0, geom.anchor.y() + thickness * 0.12,
                                       geom.text_width, thickness * 0.34);
                painter.drawText(text_rect, Qt::AlignHCenter | Qt::AlignVCenter, text);
            }
        } else if (!button.title.isEmpty()) {
            QFont font = painter.font();
            font.setPixelSize(qBound(10, qRound(thickness * 0.30), 12));
            font.setWeight(active ? QFont::DemiBold : QFont::Normal);
            painter.setFont(font);
            painter.setPen(foreground);
            const QFontMetrics metrics(font);
            const QString text = metrics.elidedText(button.title, Qt::ElideRight, qMax(1, qRound(geom.text_width)));
            const QRectF text_rect(geom.anchor.x() - geom.text_width / 2.0, geom.anchor.y() - thickness / 2.0,
                                   geom.text_width, thickness);
            painter.drawText(text_rect, Qt::AlignCenter, text);
        }
    }
}

void MultiRingMenu::DrawControls(QPainter& painter, const theme_style::ThemePalette& theme) const {
    if (progress_ <= 0.001 || control_geometry_.isEmpty()) {
        return;
    }

    painter.save();
    painter.setPen(Qt::NoPen);
    if (hover_control_ >= 0 && hover_control_ < control_geometry_.size()) {
        painter.setBrush(WithAlpha(theme.accent.accent, theme.dark ? 96 : 60));
        painter.drawPath(control_geometry_[hover_control_].hover_path);
    }
    painter.restore();

    const SectorGeometry& sample = control_geometry_.first();
    const qreal inner = sample.inner_radius + 1.0;
    const qreal outer = sample.outer_radius - 1.0;
    if (outer > inner + 0.5) {
        painter.save();
        painter.setPen(QPen(WithAlpha(theme.border, 200), 1.0));
        for (int i = 0; i < kControlCount; ++i) {
            const qreal angle = kControlStartAngle + 90.0 * i;
            painter.drawLine(PolarPoint(center_, inner, angle), PolarPoint(center_, outer, angle));
        }
        painter.restore();
    }

    if (hover_control_ >= 0 && hover_control_ < control_geometry_.size()) {
        painter.save();
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(WithAlpha(theme.accent.accent, 160), 1.2));
        painter.drawPath(control_geometry_[hover_control_].hover_path);
        painter.restore();
    }

    for (int i = 0; i < control_geometry_.size() && i < kControlCount; ++i) {
        const SectorGeometry& geom = control_geometry_[i];
        const qreal thickness = geom.outer_radius - geom.inner_radius;
        if (thickness <= 1.0) {
            continue;
        }
        const QColor color = (i == hover_control_) ? theme.accent.accent : theme.ink;
        DrawControlGlyph(painter, kControlOrder[i], geom.anchor, thickness, color);
    }
}

void MultiRingMenu::DrawSwitch(QPainter& painter, const theme_style::ThemePalette& theme) const {
    if (switch_path_.isEmpty()) {
        return;
    }
    const qreal r = switch_path_.boundingRect().width() / 2.0;
    painter.save();
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, theme.dark ? 70 : 28));
    painter.drawEllipse(center_ + QPointF(0.0, 1.5), r + 1.0, r + 1.0);
    painter.setBrush(hover_switch_ ? theme.accent.hover : theme.accent.accent);
    painter.drawPath(switch_path_);

    painter.setPen(QPen(theme.accent.text, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    const qreal len = r * 0.42;
    if (open_) {
        painter.drawLine(center_ + QPointF(-len, -len), center_ + QPointF(len, len));
        painter.drawLine(center_ + QPointF(-len, len), center_ + QPointF(len, -len));
    } else {
        painter.drawLine(center_ + QPointF(-len, 0.0), center_ + QPointF(len, 0.0));
        painter.drawLine(center_ + QPointF(0.0, -len), center_ + QPointF(0.0, len));
    }
    painter.restore();
}
