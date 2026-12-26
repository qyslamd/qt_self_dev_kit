#include "widgets/md3_combobox.h"

#include "theme/svg_icon.h"
#include "theme/theme_style.h"

#include <QAbstractItemView>
#include <QEvent>
#include <QFocusEvent>
#include <QFontMetrics>
#include <QIcon>
#include <QListView>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStyledItemDelegate>
#include <QVariantAnimation>

namespace {

constexpr int kFieldHeight = design_tokens::kControlHeight;
constexpr int kFieldFontPx = design_tokens::kFontBodyLarge;
constexpr int kPaddingLeft = design_tokens::field::kPaddingLeft;
constexpr int kPaddingRight = design_tokens::field::kPaddingRight;
constexpr int kArrowBox = 24;
constexpr int kArrowGap = design_tokens::kSpaceSm;
constexpr int kLeadingIconSize = design_tokens::kIconSizeSm;
constexpr int kMenuFontPx = design_tokens::kFontBodyLarge;
constexpr int kMenuItemHeight = design_tokens::menu::kItemHeight;
constexpr int kMenuItemPaddingH = design_tokens::menu::kItemPaddingH;
constexpr int kMenuItemInset = design_tokens::menu::kItemInset;
constexpr int kMenuItemIconSize = design_tokens::kIconSizeMd;
constexpr int kMenuItemCheckSize = design_tokens::kIconSizeSm;
constexpr int kStateDurationMs = design_tokens::kDurationFast;
constexpr int kArrowDurationMs = design_tokens::kDurationNormal;

QFont FieldFont(const QFont& base) {
    QFont font = base;
    font.setPixelSize(kFieldFontPx);
    return font;
}

QFont MenuFont(const QFont& base) {
    QFont font = base;
    font.setPixelSize(kMenuFontPx);
    return font;
}

QColor WithAlpha(QColor color, qreal alpha) {
    color.setAlphaF(alpha);
    return color;
}

qreal DevicePixelRatioOf(const QPainter* painter) {
    return painter != nullptr && painter->device() != nullptr ? painter->device()->devicePixelRatioF() : 1.0;
}

// MD3 菜单项：桌面紧凑行高（32px）、hover/focus 状态层、选中项尾部 check，不再画色块 + 边框
class Md3MenuItemDelegate : public QStyledItemDelegate {
public:
    explicit Md3MenuItemDelegate(QObject* parent) : QStyledItemDelegate(parent) {}

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override {
        const QFont font = MenuFont(option.font);
        const QFontMetrics metrics(font);
        int width = metrics.horizontalAdvance(index.data(Qt::DisplayRole).toString()) + kMenuItemPaddingH * 2 +
                    kMenuItemCheckSize + kArrowGap;
        const QIcon icon = index.data(Qt::DecorationRole).value<QIcon>();
        if (!icon.isNull()) {
            width += kMenuItemIconSize + kArrowGap;
        }
        return QSize(qMax(width, 80), kMenuItemHeight);
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override {
        if (painter == nullptr) {
            return;
        }
        const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
        const bool enabled = (option.state & QStyle::State_Enabled) != 0;
        const bool selected = (option.state & QStyle::State_Selected) != 0;
        const bool hovered = (option.state & QStyle::State_MouseOver) != 0;
        const bool focused = (option.state & QStyle::State_HasFocus) != 0;

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);

        if (enabled && (hovered || focused)) {
            QColor layer = md3.on_surface;
            layer.setAlphaF(focused ? design_tokens::kStateLayerFocus : design_tokens::kStateLayerHover);
            painter->setPen(Qt::NoPen);
            painter->setBrush(layer);
            painter->drawRoundedRect(QRectF(option.rect).adjusted(kMenuItemInset, 2, -kMenuItemInset, -2),
                                     design_tokens::kRadiusXs, design_tokens::kRadiusXs);
        }

        const QFont font = MenuFont(option.font);
        painter->setFont(font);
        const QFontMetrics metrics(font);
        QRect text_rect = option.rect.adjusted(kMenuItemPaddingH, 0, -(kMenuItemPaddingH + kMenuItemCheckSize + kArrowGap), 0);
        int left = text_rect.left();

        const QIcon icon = index.data(Qt::DecorationRole).value<QIcon>();
        if (!icon.isNull()) {
            const QPixmap pixmap = icon.pixmap(QSize(kMenuItemIconSize, kMenuItemIconSize));
            const qreal dpr = pixmap.devicePixelRatio();
            const QSizeF logical(pixmap.width() / dpr, pixmap.height() / dpr);
            const QPointF top_left(left, option.rect.center().y() - logical.height() / 2.0);
            if (!enabled) {
                painter->setOpacity(design_tokens::kDisabledContentOpacity);
            }
            painter->drawPixmap(top_left, pixmap);
            painter->setOpacity(1.0);
            left += kMenuItemIconSize + kArrowGap;
        }
        text_rect.setLeft(left);

        QColor text_color = selected ? md3.primary : md3.on_surface;
        if (!enabled) {
            text_color = WithAlpha(md3.on_surface, design_tokens::kDisabledContentOpacity);
        }
        painter->setPen(text_color);
        const QString text = metrics.elidedText(index.data(Qt::DisplayRole).toString(), Qt::ElideRight,
                                                qMax(0, text_rect.width()));
        painter->drawText(text_rect, Qt::AlignLeft | Qt::AlignVCenter, text);

        if (selected) {
            QColor check_color = enabled ? md3.primary : WithAlpha(md3.on_surface, design_tokens::kDisabledContentOpacity);
            const QPixmap check =
                RenderSvgIcon(QStringLiteral(":/resources/icons/svg/check.svg"),
                              QSize(kMenuItemCheckSize, kMenuItemCheckSize), DevicePixelRatioOf(painter), check_color);
            if (!check.isNull()) {
                const qreal dpr = check.devicePixelRatio();
                const QSizeF logical(check.width() / dpr, check.height() / dpr);
                const QPointF top_left(option.rect.right() - kMenuItemPaddingH - logical.width(),
                                       option.rect.center().y() - logical.height() / 2.0);
                painter->drawPixmap(top_left, check);
            }
        }
        painter->restore();
    }
};

}  // namespace

Md3ComboBox::Md3ComboBox(QWidget* parent) : QComboBox(parent) {
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover, true);
    // 字段完全自绘，不需要 Qt 按 QSS 再画一层背景
    setAttribute(Qt::WA_StyledBackground, false);

    state_animation_ = new QVariantAnimation(this);
    state_animation_->setDuration(kStateDurationMs);
    state_animation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(state_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        state_opacity_ = value.toReal();
        update();
    });

    arrow_animation_ = new QVariantAnimation(this);
    arrow_animation_->setDuration(kArrowDurationMs);
    arrow_animation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(arrow_animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        arrow_progress_ = value.toReal();
        update();
    });

    // 弹出列表保留 QComboBox 的原生 QComboBoxListView，只替换 item 绘制
    if (QAbstractItemView* list_view = view()) {
        list_view->setItemDelegate(new Md3MenuItemDelegate(list_view));
        if (auto* list = qobject_cast<QListView*>(list_view)) {
            list->setUniformItemSizes(true);
        }
        list_view->setMouseTracking(true);
        list_view->viewport()->setAttribute(Qt::WA_Hover, true);
        QFont font = MenuFont(list_view->font());
        list_view->setFont(font);
    }
}

Md3ComboBox::~Md3ComboBox() = default;

QSize Md3ComboBox::sizeHint() const {
    const QFontMetrics metrics(FieldFont(font()));
    int text_width = 0;
    for (int i = 0; i < count(); ++i) {
        int width = metrics.horizontalAdvance(itemText(i));
        if (!itemIcon(i).isNull()) {
            width += kLeadingIconSize + kArrowGap;
        }
        text_width = qMax(text_width, width);
    }
    const int width = qMax(120, text_width + kPaddingLeft + kArrowGap + kArrowBox + kPaddingRight);
    return QSize(width, kFieldHeight);
}

QSize Md3ComboBox::minimumSizeHint() const {
    return QSize(80, kFieldHeight);
}

void Md3ComboBox::ApplyPopupStyle() {
    // 弹出容器可能延迟创建，每次弹出前再补一次
    QWidget* popup = view() != nullptr ? view()->parentWidget() : nullptr;
    if (popup == nullptr || popup == this) {
        return;
    }
    if ((popup->windowFlags() & Qt::Popup) == 0) {
        return;
    }
    popup->setWindowFlag(Qt::NoDropShadowWindowHint, true);
    popup->setWindowFlag(Qt::FramelessWindowHint, true);
    popup->setAttribute(Qt::WA_TranslucentBackground, true);
}

void Md3ComboBox::showPopup() {
    if (count() <= 0) {
        return;
    }
    ApplyPopupStyle();
    popup_open_ = true;
    UpdateStateLayer();
    UpdateArrow();
    QComboBox::showPopup();
}

void Md3ComboBox::hidePopup() {
    const bool was_open = popup_open_;
    popup_open_ = false;
    pressed_ = false;
    if (was_open) {
        UpdateStateLayer();
        UpdateArrow();
    }
    QComboBox::hidePopup();
}

bool Md3ComboBox::FocusVisible() const {
    return hasFocus() && isEnabled() && last_focus_reason_ != Qt::MouseFocusReason;
}

void Md3ComboBox::SetHovered(bool hovered) {
    if (hovered_ == hovered) {
        return;
    }
    hovered_ = hovered;
    UpdateStateLayer();
    update();
}

void Md3ComboBox::UpdateStateLayer() {
    qreal target = 0.0;
    if (isEnabled()) {
        if (pressed_) {
            target = design_tokens::kStateLayerPressed;
        } else if (FocusVisible() || popup_open_) {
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

void Md3ComboBox::UpdateArrow() {
    const qreal target = popup_open_ ? 1.0 : 0.0;
    if (qFuzzyCompare(target + 1.0, arrow_target_ + 1.0)) {
        return;
    }
    arrow_target_ = target;
    arrow_animation_->stop();
    arrow_animation_->setStartValue(arrow_progress_);
    arrow_animation_->setEndValue(target);
    arrow_animation_->start();
}

void Md3ComboBox::paintEvent(QPaintEvent* event) {
    if (isEditable()) {
        QComboBox::paintEvent(event);
        return;
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    const bool enabled = isEnabled();
    const bool active = enabled && (FocusVisible() || popup_open_);
    const qreal border_width = active ? 2.0 : 1.0;
    const qreal radius = design_tokens::kRadiusMd;
    const QRectF outline_rect = QRectF(rect()).adjusted(border_width / 2.0, border_width / 2.0, -border_width / 2.0,
                                                      -border_width / 2.0);
    const qreal draw_radius = qMax(0.0, radius - (border_width - 1.0) / 2.0);

    // Outlined 字段容器保持透明，hover/focus/pressed 只在容器上叠状态层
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
    } else if (active) {
        outline = md3.primary;
    } else if (hovered_) {
        outline = md3.on_surface;
    }
    painter.setPen(QPen(outline, border_width, Qt::SolidLine, Qt::SquareCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(outline_rect, draw_radius, draw_radius);

    // 当前值
    const QFont text_font = FieldFont(font());
    painter.setFont(text_font);
    const QFontMetrics metrics(text_font);
    int left = kPaddingLeft;
    const QIcon icon = currentIndex() >= 0 ? itemIcon(currentIndex()) : QIcon();
    if (!icon.isNull()) {
        const QPixmap pixmap = icon.pixmap(QSize(kLeadingIconSize, kLeadingIconSize));
        const qreal dpr = pixmap.devicePixelRatio();
        const QSizeF logical(pixmap.width() / dpr, pixmap.height() / dpr);
        const QPointF top_left(left, height() / 2.0 - logical.height() / 2.0);
        if (!enabled) {
            painter.setOpacity(design_tokens::kDisabledContentOpacity);
        }
        painter.drawPixmap(top_left, pixmap);
        painter.setOpacity(1.0);
        left += kLeadingIconSize + kArrowGap;
    }

    QColor text_color = enabled ? md3.on_surface : WithAlpha(md3.on_surface, design_tokens::kDisabledContentOpacity);
    painter.setPen(text_color);
    const int text_right = kPaddingRight + kArrowBox + kArrowGap;
    const QRect text_rect(left, 0, qMax(0, width() - left - text_right), height());
    const QString elided = metrics.elidedText(currentText(), Qt::ElideRight, text_rect.width());
    painter.drawText(text_rect, Qt::AlignLeft | Qt::AlignVCenter, elided);

    // 尾部箭头：MD3 字段内的 trailing icon，打开时旋转 180°
    QColor arrow_color = md3.on_surface_variant;
    if (!enabled) {
        arrow_color = WithAlpha(md3.on_surface_variant, design_tokens::kDisabledContentOpacity);
    } else if (active) {
        arrow_color = md3.primary;
    }
    const QPixmap arrow = RenderSvgIcon(QStringLiteral(":/resources/icons/svg/arrow_down.svg"), QSize(16, 8),
                                        devicePixelRatioF(), arrow_color);
    if (!arrow.isNull()) {
        const qreal box_left = width() - kPaddingRight - kArrowBox;
        const QPointF center(box_left + kArrowBox / 2.0, height() / 2.0);
        painter.save();
        painter.translate(center);
        painter.rotate(180.0 * arrow_progress_);
        const qreal dpr = arrow.devicePixelRatio();
        const QSizeF logical(arrow.width() / dpr, arrow.height() / dpr);
        painter.drawPixmap(QPointF(-logical.width() / 2.0, -logical.height() / 2.0), arrow);
        painter.restore();
    }
}

bool Md3ComboBox::event(QEvent* event) {
    switch (event->type()) {
    case QEvent::HoverEnter:
        if (isEnabled()) {
            SetHovered(true);
        }
        break;
    case QEvent::HoverLeave:
        SetHovered(false);
        break;
    default:
        break;
    }
    return QComboBox::event(event);
}

void Md3ComboBox::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && isEnabled()) {
        pressed_ = true;
        UpdateStateLayer();
        update();
    }
    QComboBox::mousePressEvent(event);
}

void Md3ComboBox::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        pressed_ = false;
        UpdateStateLayer();
        update();
    }
    QComboBox::mouseReleaseEvent(event);
}

void Md3ComboBox::focusInEvent(QFocusEvent* event) {
    last_focus_reason_ = event->reason();
    QComboBox::focusInEvent(event);
    UpdateStateLayer();
    update();
}

void Md3ComboBox::focusOutEvent(QFocusEvent* event) {
    QComboBox::focusOutEvent(event);
    UpdateStateLayer();
    update();
}

void Md3ComboBox::changeEvent(QEvent* event) {
    QComboBox::changeEvent(event);
    switch (event->type()) {
    case QEvent::EnabledChange:
        if (!isEnabled()) {
            hovered_ = false;
            pressed_ = false;
            popup_open_ = false;
        }
        UpdateStateLayer();
        UpdateArrow();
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
