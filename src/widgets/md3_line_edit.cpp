#include "widgets/md3_line_edit.h"

#include "theme/theme_style.h"

#include <QEvent>
#include <QFocusEvent>
#include <QPainter>
#include <QPalette>
#include <QPainterPath>
#include <QVariantAnimation>

namespace {

constexpr int kFieldHeight = design_tokens::kControlHeight;
constexpr int kPaddingLeft = design_tokens::field::kPaddingLeft;
constexpr int kPaddingRight = design_tokens::field::kPaddingRight;

QColor WithAlpha(QColor color, qreal alpha) {
    color.setAlphaF(alpha);
    return color;
}

}  // namespace

Md3LineEdit::Md3LineEdit(QWidget* parent) : QLineEdit(parent) {
    setAttribute(Qt::WA_Hover, true);
    setAttribute(Qt::WA_StyledBackground, false);
    setFrame(false);
    setMinimumHeight(kFieldHeight);
    setTextMargins(kPaddingLeft, 0, kPaddingRight, 0);
    // 字段由 Md3LineEdit 自绘；这里只让基类 QLineEdit 画文本/光标/选区
    setStyleSheet(QStringLiteral("Md3LineEdit { background: transparent; border: none; padding: 0px; }"));

    state_animation_ = new QVariantAnimation(this);
    state_animation_->setDuration(design_tokens::kDurationFast);
    state_animation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(state_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        state_opacity_ = value.toReal();
        update();
    });
    SyncPalette();
}

Md3LineEdit::Md3LineEdit(const QString& contents, QWidget* parent) : Md3LineEdit(parent) {
    setText(contents);
}

Md3LineEdit::~Md3LineEdit() = default;

QSize Md3LineEdit::sizeHint() const {
    const QSize base = QLineEdit::sizeHint();
    return QSize(qMax(120, base.width()), kFieldHeight);
}

QSize Md3LineEdit::minimumSizeHint() const {
    return QSize(80, kFieldHeight);
}

bool Md3LineEdit::FocusVisible() const {
    return hasFocus() && isEnabled() && last_focus_reason_ != Qt::MouseFocusReason;
}

void Md3LineEdit::SyncPalette() {
    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    QPalette pal = palette();
    const QColor text = isEnabled() ? md3.on_surface : WithAlpha(md3.on_surface, design_tokens::kDisabledContentOpacity);
    const QColor placeholder = WithAlpha(md3.on_surface_variant, isEnabled() ? 0.78 : design_tokens::kDisabledContentOpacity);
    pal.setColor(QPalette::Text, text);
    pal.setColor(QPalette::Highlight, md3.secondary_container);
    pal.setColor(QPalette::HighlightedText, md3.on_secondary_container);
    pal.setColor(QPalette::Base, Qt::transparent);
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
    pal.setColor(QPalette::PlaceholderText, placeholder);
#endif
    if (pal != palette()) {
        setPalette(pal);
    }
}

void Md3LineEdit::UpdateStateLayer() {
    qreal target = 0.0;
    if (isEnabled()) {
        if (hasFocus()) {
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

void Md3LineEdit::PaintField(QPainter& painter) const {
    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    const bool enabled = isEnabled();
    const bool error = property("error").toBool();
    const bool active = enabled && hasFocus();
    const qreal border_width = active ? 2.0 : 1.0;
    const qreal radius = design_tokens::kRadiusMd;
    const QRectF outline_rect = QRectF(rect()).adjusted(border_width / 2.0, border_width / 2.0, -border_width / 2.0,
                                                      -border_width / 2.0);
    const qreal draw_radius = qMax(0.0, radius - (border_width - 1.0) / 2.0);

    if (enabled && state_opacity_ > 0.001) {
        QPainterPath clip_path;
        clip_path.addRoundedRect(QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0), qMax(0.0, radius - 1.0),
                                 qMax(0.0, radius - 1.0));
        painter.save();
        painter.setClipPath(clip_path);
        QColor layer = md3.on_surface;
        layer.setAlphaF(state_opacity_);
        painter.fillRect(rect(), layer);
        painter.restore();
    }

    QColor outline = md3.outline;
    if (!enabled) {
        outline = WithAlpha(md3.on_surface, design_tokens::kDisabledContainerOpacity);
    } else if (error) {
        outline = md3.error;
    } else if (active) {
        outline = md3.primary;
    } else if (hovered_) {
        outline = md3.on_surface;
    }
    painter.setPen(QPen(outline, border_width, Qt::SolidLine, Qt::SquareCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(outline_rect, draw_radius, draw_radius);
}

void Md3LineEdit::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    PaintField(painter);
    painter.end();
    QLineEdit::paintEvent(event);
}

void Md3LineEdit::enterEvent(QEvent* event) {
    QLineEdit::enterEvent(event);
    if (!hovered_) {
        hovered_ = true;
        UpdateStateLayer();
        update();
    }
}

void Md3LineEdit::leaveEvent(QEvent* event) {
    QLineEdit::leaveEvent(event);
    if (hovered_) {
        hovered_ = false;
        UpdateStateLayer();
        update();
    }
}

void Md3LineEdit::focusInEvent(QFocusEvent* event) {
    last_focus_reason_ = event->reason();
    QLineEdit::focusInEvent(event);
    UpdateStateLayer();
    update();
}

void Md3LineEdit::focusOutEvent(QFocusEvent* event) {
    QLineEdit::focusOutEvent(event);
    UpdateStateLayer();
    update();
}

void Md3LineEdit::changeEvent(QEvent* event) {
    QLineEdit::changeEvent(event);
    switch (event->type()) {
    case QEvent::EnabledChange:
        if (!isEnabled()) {
            hovered_ = false;
        }
        SyncPalette();
        UpdateStateLayer();
        update();
        break;
    case QEvent::PaletteChange:
        SyncPalette();
        update();
        break;
    case QEvent::StyleChange:
    case QEvent::FontChange:
    case QEvent::DynamicPropertyChange:
        update();
        break;
    default:
        break;
    }
}
