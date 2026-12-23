#include "pages/settings/accent_color_grid.h"

#include "shared/theme_style.h"

#include <QAbstractButton>
#include <QColor>
#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QVariant>
#include <cmath>

namespace {

constexpr int kColumns = 9;
constexpr int kSwatchWidth = 50;
constexpr int kSwatchHeight = 50;
constexpr qreal kSwatchRadius = 6.0;
constexpr int kSwatchSpacing = 4;
constexpr qreal kSwatchInset = 1.0;

qreal RelativeLuminance(const QColor& color) {
    const auto linear = [](qreal value) {
        return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(color.redF()) + 0.7152 * linear(color.greenF()) + 0.0722 * linear(color.blueF());
}

// 勾选标记叠在色块上：浅色块用深色勾，深色块用白色勾
QColor CheckColor(const QColor& background) {
    return RelativeLuminance(background) > 0.42 ? QColor(0x1F, 0x29, 0x33) : QColor(0xFF, 0xFF, 0xFF);
}

// 自定义按钮左侧的当前颜色小色块
QIcon MakeSwatchIcon(const QColor& color) {
    QPixmap pixmap(16, 16);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(QColor(0, 0, 0, 40), 1.0));
    painter.setBrush(color);
    painter.drawRoundedRect(QRectF(1.5, 1.5, 13.0, 13.0), 4.0, 4.0);
    return QIcon(pixmap);
}

class AccentSwatchButton : public QAbstractButton {
public:
    AccentSwatchButton(const QColor& color, QWidget* parent) : QAbstractButton(parent), color_(color) {
        setCheckable(true);
        setAutoExclusive(true);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::StrongFocus);
        setFixedSize(kSwatchWidth, kSwatchHeight);
        setAttribute(Qt::WA_Hover, true);
    }

protected:
    void paintEvent(QPaintEvent* event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        if (!isEnabled()) {
            painter.setOpacity(0.45);
        }

        const QRectF swatch = QRectF(rect()).adjusted(kSwatchInset, kSwatchInset, -kSwatchInset, -kSwatchInset);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color_);
        painter.drawRoundedRect(swatch, kSwatchRadius, kSwatchRadius);

        const QColor ink = palette().color(QPalette::WindowText);
        if (isChecked()) {
            QColor ring = ink;
            ring.setAlpha(230);
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(ring, 2.0));
            painter.drawRoundedRect(swatch.adjusted(1.0, 1.0, -1.0, -1.0), kSwatchRadius - 1.0, kSwatchRadius - 1.0);

            QPainterPath check;
            const QPointF center = swatch.center();
            check.moveTo(center.x() - 6.0, center.y() + 0.5);
            check.lineTo(center.x() - 2.0, center.y() + 4.5);
            check.lineTo(center.x() + 6.5, center.y() - 4.0);
            painter.setPen(QPen(CheckColor(color_), 2.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.drawPath(check);
        } else if (isEnabled() && (underMouse() || hasFocus())) {
            QColor hover = ink;
            hover.setAlpha(130);
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(hover, 1.5));
            painter.drawRoundedRect(swatch, kSwatchRadius, kSwatchRadius);
        }
    }

    void enterEvent(QEvent* event) override {
        QAbstractButton::enterEvent(event);
        update();
    }

    void leaveEvent(QEvent* event) override {
        QAbstractButton::leaveEvent(event);
        update();
    }

private:
    QColor color_;
};

}  // namespace

AccentColorGrid::AccentColorGrid(QWidget* parent) : QGroupBox(parent) {
    setObjectName(QStringLiteral("settings-accent"));
    setTitle(QStringLiteral("主题色"));
    setAccessibleName(QStringLiteral("主题色"));

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(10);

    auto* swatches = new QHBoxLayout();
    swatches->setContentsMargins(0, 0, 0, 0);
    swatches->setSpacing(0);

    auto* grid = new QGridLayout();
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(kSwatchSpacing);
    grid->setVerticalSpacing(kSwatchSpacing);

    const QVector<theme_style::AccentPreset>& presets = theme_style::AccentPresets();
    for (int i = 0; i < presets.size(); ++i) {
        const theme_style::AccentPreset& preset = presets.at(i);
        auto* button = new AccentSwatchButton(QColor(preset.hex), this);
        button->setObjectName(QStringLiteral("settings-accent-swatch-%1").arg(i));
        button->setToolTip(QStringLiteral("%1 %2").arg(preset.name, preset.hex));
        button->setAccessibleName(preset.name);
        grid->addWidget(button, i / kColumns, i % kColumns);
        connect(button, &QAbstractButton::clicked, this, [this, i]() { SetCurrentIndex(i); });
        buttons_.append(button);
        names_.append(preset.name);
        hexes_.append(preset.hex);
    }
    swatches->addLayout(grid);
    swatches->addStretch(1);
    outer->addLayout(swatches);

    auto* custom_button = new QPushButton(this);
    custom_button->setObjectName(QStringLiteral("settings-accent-custom"));
    custom_button->setProperty("role", QStringLiteral("secondary"));
    custom_button->setText(QStringLiteral("自定义颜色..."));
    custom_button->setToolTip(QStringLiteral("打开颜色选择器，输入任意 RGB 颜色作为主题色"));
    custom_button->setAccessibleName(QStringLiteral("自定义主题色"));
    custom_button->setCheckable(true);
    custom_button->setCursor(Qt::PointingHandCursor);
    custom_button->setIconSize(QSize(16, 16));
    connect(custom_button, &QAbstractButton::clicked, this, [this]() {
        // 点击只负责请求弹窗：选中态始终跟着当前颜色走，取消对话框不能改变它
        custom_button_->setChecked(current_index_ < 0);
        emit CustomColorRequested();
    });
    custom_button_ = custom_button;

    auto* custom_row = new QHBoxLayout();
    custom_row->setContentsMargins(0, 0, 0, 0);
    custom_row->addWidget(custom_button);
    custom_row->addStretch(1);
    outer->addLayout(custom_row);
}

void AccentColorGrid::SetCurrentIndex(int index) {
    if (index < 0 || index >= buttons_.size()) {
        return;
    }
    SetCurrentHex(hexes_.at(index));
}

void AccentColorGrid::SetCurrentHex(const QString& hex) {
    QColor color(hex.trimmed());
    if (!color.isValid()) {
        return;
    }
    const QString normalized = color.name().toLower();
    const int index = IndexOfHex(normalized);
    const bool index_changed = index != current_index_;
    const bool hex_changed = normalized != current_hex_;
    current_index_ = index;
    current_hex_ = normalized;
    for (int i = 0; i < buttons_.size(); ++i) {
        const QSignalBlocker blocker(buttons_.at(i));
        buttons_.at(i)->setChecked(i == index);
    }
    UpdateCustomButton();
    if (index_changed) {
        emit CurrentIndexChanged(index);
    }
    if (hex_changed) {
        emit CurrentHexChanged(normalized);
    }
}

void AccentColorGrid::UpdateCustomButton() {
    if (custom_button_ == nullptr) {
        return;
    }
    const bool custom = current_index_ < 0 && !current_hex_.isEmpty();
    const QSignalBlocker blocker(custom_button_);
    custom_button_->setChecked(custom);
    if (!current_hex_.isEmpty()) {
        custom_button_->setIcon(MakeSwatchIcon(QColor(current_hex_)));
        custom_button_->setToolTip(QStringLiteral("当前主题色 %1；点击打开颜色选择器").arg(current_hex_));
    }
}

QString AccentColorGrid::CurrentText() const {
    if (current_index_ >= 0 && current_index_ < names_.size()) {
        return names_.at(current_index_);
    }
    if (!current_hex_.isEmpty()) {
        return QStringLiteral("自定义");
    }
    return QString();
}

QString AccentColorGrid::HexAt(int index) const {
    if (index < 0 || index >= hexes_.size()) {
        return QString();
    }
    return hexes_.at(index);
}

int AccentColorGrid::IndexOfHex(const QString& hex) const {
    for (int i = 0; i < hexes_.size(); ++i) {
        if (hexes_.at(i).compare(hex, Qt::CaseInsensitive) == 0) {
            return i;
        }
    }
    return -1;
}
