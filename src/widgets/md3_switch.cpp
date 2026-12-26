#include "widgets/md3_switch.h"

#include "theme/theme_style.h"

#include <QEvent>
#include <QFocusEvent>
#include <QPainter>
#include <QVariantAnimation>

namespace {

// MD3 开关本体 52x32；控件留出 4px 边距给 40px 状态层，避免高/低状态圆被裁掉
constexpr int kTrackWidth = 52;
constexpr int kTrackHeight = 32;
constexpr int kWidgetWidth = 60;
constexpr int kWidgetHeight = design_tokens::kControlHeight;
constexpr int kTrackInsetX = (kWidgetWidth - kTrackWidth) / 2;
constexpr int kTrackInsetY = (kWidgetHeight - kTrackHeight) / 2;
constexpr qreal kTrackRadius = kTrackHeight / 2.0;
constexpr qreal kBorderWidth = 2.0;
constexpr qreal kHandleOffSize = 16.0;
constexpr qreal kHandleOnSize = 24.0;
constexpr qreal kHandleOffCenter = 16.0;  // 相对轨道左缘
constexpr qreal kHandleOnCenter = 36.0;
constexpr qreal kStateLayerSize = static_cast<qreal>(design_tokens::kControlHeight);

QColor MixColor(const QColor& from, const QColor& to, qreal t) {
    const qreal clamped = qBound(0.0, t, 1.0);
    return QColor::fromRgbF(from.redF() + (to.redF() - from.redF()) * clamped,
                            from.greenF() + (to.greenF() - from.greenF()) * clamped,
                            from.blueF() + (to.blueF() - from.blueF()) * clamped,
                            from.alphaF() + (to.alphaF() - from.alphaF()) * clamped);
}

QColor WithAlpha(QColor color, qreal alpha) {
    color.setAlphaF(alpha);
    return color;
}

}  // namespace

Md3Switch::Md3Switch(QWidget* parent) : QAbstractButton(parent) {
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover, true);
    setFixedSize(kWidgetWidth, kWidgetHeight);

    knob_animation_ = new QVariantAnimation(this);
    knob_animation_->setDuration(design_tokens::kDurationSlow);
    knob_animation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(knob_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        knob_position_ = value.toReal();
        update();
    });

    state_animation_ = new QVariantAnimation(this);
    state_animation_->setDuration(design_tokens::kDurationFast);
    state_animation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(state_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        state_opacity_ = value.toReal();
        update();
    });

    connect(this, &QAbstractButton::toggled, this, &Md3Switch::AnimateKnob);
    connect(this, &QAbstractButton::pressed, this, [this]() {
        UpdateStateLayer();
        update();
    });
    connect(this, &QAbstractButton::released, this, [this]() {
        UpdateStateLayer();
        update();
    });
}

Md3Switch::~Md3Switch() = default;

QSize Md3Switch::sizeHint() const {
    return QSize(kWidgetWidth, kWidgetHeight);
}

QSize Md3Switch::minimumSizeHint() const {
    return sizeHint();
}

bool Md3Switch::FocusVisible() const {
    return hasFocus() && isEnabled() && last_focus_reason_ != Qt::MouseFocusReason;
}

void Md3Switch::AnimateKnob(bool checked) {
    // 页面还未显示时按配置初始化直接落位，避免打开页面时看到一次无意义滑动
    if (!isVisible()) {
        knob_animation_->stop();
        knob_position_ = checked ? 1.0 : 0.0;
        update();
        return;
    }
    knob_animation_->stop();
    knob_animation_->setStartValue(knob_position_);
    knob_animation_->setEndValue(checked ? 1.0 : 0.0);
    knob_animation_->start();
}

void Md3Switch::UpdateStateLayer() {
    qreal target = 0.0;
    if (isEnabled()) {
        if (isDown()) {
            target = design_tokens::kStateLayerPressed;
        } else if (FocusVisible()) {
            target = design_tokens::kStateLayerFocus;
        } else if (hovered_) {
            target = design_tokens::kStateLayerHover;
        }
    }
    if (qFuzzyCompare(target + 1.0, state_target_ + 1.0)) {
        return;
    }
    state_target_ = target;
    state_animation_->stop();
    state_animation_->setStartValue(state_opacity_);
    state_animation_->setEndValue(target);
    state_animation_->start();
}

void Md3Switch::enterEvent(QEvent* event) {
    QAbstractButton::enterEvent(event);
    if (!hovered_) {
        hovered_ = true;
        UpdateStateLayer();
        update();
    }
}

void Md3Switch::leaveEvent(QEvent* event) {
    QAbstractButton::leaveEvent(event);
    if (hovered_) {
        hovered_ = false;
        UpdateStateLayer();
        update();
    }
}

void Md3Switch::focusInEvent(QFocusEvent* event) {
    last_focus_reason_ = event->reason();
    QAbstractButton::focusInEvent(event);
    UpdateStateLayer();
    update();
}

void Md3Switch::focusOutEvent(QFocusEvent* event) {
    QAbstractButton::focusOutEvent(event);
    UpdateStateLayer();
    update();
}

void Md3Switch::changeEvent(QEvent* event) {
    QAbstractButton::changeEvent(event);
    switch (event->type()) {
    case QEvent::EnabledChange:
        if (!isEnabled()) {
            hovered_ = false;
        }
        UpdateStateLayer();
        update();
        break;
    case QEvent::PaletteChange:
    case QEvent::StyleChange:
    case QEvent::FontChange:
        update();
        break;
    default:
        break;
    }
}

void Md3Switch::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    const bool enabled = isEnabled();
    const bool checked = isChecked();
    const qreal t = qBound(0.0, knob_position_, 1.0);

    QColor off_track = md3.surface_container_highest;
    QColor off_outline = md3.outline;
    QColor off_handle = md3.outline;
    QColor on_track = md3.primary;
    QColor on_outline = md3.primary;
    QColor on_handle = md3.on_primary;
    if (!enabled) {
        off_track = md3.surface_container_highest;
        off_outline = WithAlpha(md3.on_surface, design_tokens::kDisabledContainerOpacity);
        off_handle = WithAlpha(md3.on_surface, design_tokens::kDisabledContentOpacity);
        on_track = WithAlpha(md3.on_surface, design_tokens::kDisabledContainerOpacity);
        on_outline = WithAlpha(md3.on_surface, design_tokens::kDisabledContainerOpacity);
        on_handle = md3.surface;
    }

    const QRectF track(kTrackInsetX, kTrackInsetY, kTrackWidth, kTrackHeight);
    const QColor track_color = MixColor(off_track, on_track, t);
    const QColor outline_color = MixColor(off_outline, on_outline, t);
    const QColor handle_color = MixColor(off_handle, on_handle, t);

    // 轨道
    painter.setPen(Qt::NoPen);
    painter.setBrush(track_color);
    painter.drawRoundedRect(track, kTrackRadius, kTrackRadius);

    // MD3 开关的 outline 只画在轨道边界：开启态 border 与 track 同色，
    // 视觉上就是实心主色胶囊
    const QRectF border_rect = track.adjusted(kBorderWidth / 2.0, kBorderWidth / 2.0, -kBorderWidth / 2.0,
                                              -kBorderWidth / 2.0);
    painter.setPen(QPen(outline_color, kBorderWidth));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(border_rect, kTrackRadius - kBorderWidth / 2.0, kTrackRadius - kBorderWidth / 2.0);

    // 手柄位置与尺寸：关 16px、开 24px，中心点从轨道左侧 16px 移到 36px
    const qreal handle_size = kHandleOffSize + (kHandleOnSize - kHandleOffSize) * t;
    const qreal handle_center_x = track.left() + kHandleOffCenter + (kHandleOnCenter - kHandleOffCenter) * t;
    const QPointF handle_center(handle_center_x, track.center().y());

    // 状态层：40px 圆形，跟手柄一起移动；hover 8% / focus、pressed 10%
    if (enabled && state_opacity_ > 0.001) {
        QColor layer = checked ? md3.on_primary : md3.on_surface;
        layer.setAlphaF(state_opacity_);
        painter.setPen(Qt::NoPen);
        painter.setBrush(layer);
        painter.drawEllipse(handle_center, kStateLayerSize / 2.0, kStateLayerSize / 2.0);
    }

    // 圆形手柄
    painter.setPen(Qt::NoPen);
    painter.setBrush(handle_color);
    painter.drawEllipse(handle_center, handle_size / 2.0, handle_size / 2.0);
}
