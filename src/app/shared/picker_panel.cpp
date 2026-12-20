#include "shared/picker_panel.h"

#include "shared/design_tokens.h"
#include "shared/picker_column.h"
#include "shared/svg_icon.h"
#include "shared/theme_style.h"

#include <QEvent>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QScreen>
#include <QToolButton>
#include <QVBoxLayout>

PickerPanel::PickerPanel(QWidget* parent)
    : QWidget(parent, Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint) {
    InitUi();
    InitSignals();
}

void PickerPanel::InitUi() {
    setObjectName(QStringLiteral("picker-panel"));
    setAttribute(Qt::WA_TranslucentBackground);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(12, 8, 12, 18);
    outer->setSpacing(0);

    frame_ = new QFrame(this);
    frame_->setObjectName(QStringLiteral("picker-panel-frame"));
    auto* shadow = new QGraphicsDropShadowEffect(frame_);
    shadow->setBlurRadius(28);
    shadow->setOffset(0, 6);
    shadow->setColor(QColor(0, 0, 0, 40));
    frame_->setGraphicsEffect(shadow);
    outer->addWidget(frame_);

    auto* frame_layout = new QVBoxLayout(frame_);
    frame_layout->setContentsMargins(6, 6, 6, 6);
    frame_layout->setSpacing(4);

    columns_layout_ = new QHBoxLayout();
    columns_layout_->setContentsMargins(0, 0, 0, 0);
    columns_layout_->setSpacing(0);
    frame_layout->addLayout(columns_layout_);

    auto* separator = new QFrame(frame_);
    separator->setObjectName(QStringLiteral("picker-separator-horizontal"));
    separator->setFixedHeight(1);
    frame_layout->addWidget(separator);

    auto* button_row = new QHBoxLayout();
    button_row->setContentsMargins(2, 2, 2, 2);
    button_row->setSpacing(4);
    button_row->addStretch(1);

    const auto make_button = [this](const QString& object_name) {
        auto* button = new QToolButton(frame_);
        button->setObjectName(object_name);
        button->setCursor(Qt::PointingHandCursor);
        button->setFixedSize(36, 30);
        button->setIconSize(QSize(16, 16));
        button->setAutoRaise(true);
        return button;
    };
    confirm_button_ = make_button(QStringLiteral("picker-confirm-button"));
    reset_button_ = make_button(QStringLiteral("picker-reset-button"));
    cancel_button_ = make_button(QStringLiteral("picker-cancel-button"));
    confirm_button_->setToolTip(QStringLiteral("确定"));
    reset_button_->setToolTip(QStringLiteral("重置"));
    cancel_button_->setToolTip(QStringLiteral("取消"));
    button_row->addWidget(reset_button_);
    button_row->addWidget(cancel_button_);
    button_row->addWidget(confirm_button_);
    frame_layout->addLayout(button_row);

    RefreshButtonIcons();
    reset_button_->setVisible(false);
}

void PickerPanel::InitSignals() {
    connect(confirm_button_, &QToolButton::clicked, this, &PickerPanel::Confirm);
    connect(reset_button_, &QToolButton::clicked, this, &PickerPanel::ResetSelection);
    connect(cancel_button_, &QToolButton::clicked, this, &PickerPanel::Cancel);
}

void PickerPanel::RefreshButtonIcons() {
    const QColor ink = theme_style::CurrentThemePalette().ink;
    confirm_button_->setIcon(MakeSvgIcon(QStringLiteral(":/resources/icons/svg/check.svg"), ink));
    reset_button_->setIcon(MakeSvgIcon(QStringLiteral(":/icons/picker_reset.svg"), ink));
    cancel_button_->setIcon(MakeSvgIcon(QStringLiteral(":/window-bar/close.svg"), ink));
}

void PickerPanel::AddColumn(const QStringList& items, int width) {
    auto* column = new PickerColumn(frame_);
    column->setObjectName(QStringLiteral("picker-column-%1").arg(columns_.size()));
    column->SetVisibleCount(7);
    column->SetItemHeight(32);
    column->SetItems(items);
    column->setFixedWidth(width);

    QWidget* separator = nullptr;
    if (!columns_.isEmpty()) {
        auto* line = new QFrame(frame_);
        line->setObjectName(QStringLiteral("picker-separator-vertical"));
        line->setFixedWidth(1);
        columns_layout_->addWidget(line);
        separator = line;
    }
    columns_layout_->addWidget(column);

    const int index = static_cast<int>(columns_.size());
    columns_.append(ColumnEntry{column, separator});
    connect(column, &PickerColumn::CurrentTextChanged, this,
            [this, index](const QString& text) { emit ColumnValueChanged(index, text); });
}

void PickerPanel::SetColumnItems(int index, const QStringList& items) {
    PickerColumn* column = Column(index);
    if (column == nullptr) {
        return;
    }
    column->SetItems(items);
}

void PickerPanel::SetColumnValue(int index, const QString& value) {
    PickerColumn* column = Column(index);
    if (column != nullptr) {
        column->SetCurrentText(value);
    }
}

QString PickerPanel::ColumnValue(int index) const {
    const PickerColumn* column = Column(index);
    return column != nullptr ? column->CurrentText() : QString();
}

PickerColumn* PickerPanel::Column(int index) const {
    if (index < 0 || index >= columns_.size()) {
        return nullptr;
    }
    return columns_.at(index).column;
}

int PickerPanel::ColumnCount() const {
    return static_cast<int>(columns_.size());
}

QStringList PickerPanel::Values() const {
    QStringList result;
    result.reserve(columns_.size());
    for (const ColumnEntry& entry : columns_) {
        result.append(entry.column != nullptr ? entry.column->CurrentText() : QString());
    }
    return result;
}

bool PickerPanel::IsResetEnabled() const {
    return reset_button_ != nullptr && !reset_button_->isHidden();
}

void PickerPanel::SetResetEnabled(bool enabled) {
    if (reset_button_ != nullptr) {
        reset_button_->setVisible(enabled);
    }
}

void PickerPanel::Exec(const QPoint& global_anchor) {
    adjustSize();
    move(ClampedPosition(global_anchor));
    show();
    raise();
    if (Column(0) != nullptr) {
        Column(0)->setFocus(Qt::PopupFocusReason);
    }
}

void PickerPanel::Confirm() {
    const QStringList values = Values();
    emit Confirmed(values);
    close();
}

void PickerPanel::ResetSelection() {
    emit Resetted();
    close();
}

void PickerPanel::Cancel() {
    close();
}

QPoint PickerPanel::ClampedPosition(const QPoint& anchor) const {
    QScreen* screen = QGuiApplication::screenAt(anchor);
    if (screen == nullptr) {
        screen = QGuiApplication::primaryScreen();
    }
    if (screen == nullptr) {
        return anchor;
    }
    const QRect available = screen->availableGeometry();
    QPoint pos(anchor.x() - width() / 2, anchor.y() + 4);
    if (pos.y() + height() > available.bottom() - 4) {
        pos.setY(anchor.y() - height() - 4);
    }
    pos.setX(qBound(available.left() + 4, pos.x(), available.right() - width() - 4));
    pos.setY(qBound(available.top() + 4, pos.y(), available.bottom() - height() - 4));
    return pos;
}

void PickerPanel::changeEvent(QEvent* event) {
    const QEvent::Type type = event->type();
    if (type == QEvent::PaletteChange || type == QEvent::ApplicationPaletteChange) {
        RefreshButtonIcons();
    }
    QWidget::changeEvent(event);
}
