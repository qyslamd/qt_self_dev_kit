#include "pages/settings/accent_color_grid.h"

#include "shared/theme_style.h"

#include <QAbstractButton>
#include <QColor>
#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QSignalBlocker>
#include <cmath>

namespace {

constexpr int kColumns = 9;
constexpr int kSwatchWidth = 36;
constexpr int kSwatchHeight = 32;
constexpr qreal kSwatchRadius = 5.0;
constexpr int kSwatchSpacing = 6;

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

        const QRectF swatch = QRectF(rect()).adjusted(2.0, 2.0, -2.0, -2.0);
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
            check.moveTo(center.x() - 4.5, center.y() + 0.5);
            check.lineTo(center.x() - 1.5, center.y() + 3.5);
            check.lineTo(center.x() + 4.5, center.y() - 3.0);
            painter.setPen(QPen(CheckColor(color_), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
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
    setTitle(QStringLiteral("强调色"));
    setAccessibleName(QStringLiteral("强调色"));

    auto* outer = new QHBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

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
    outer->addLayout(grid);
    outer->addStretch(1);
}

void AccentColorGrid::SetCurrentIndex(int index) {
    if (index < 0 || index >= buttons_.size()) {
        return;
    }
    const bool changed = index != current_index_;
    current_index_ = index;
    for (int i = 0; i < buttons_.size(); ++i) {
        const QSignalBlocker blocker(buttons_.at(i));
        buttons_.at(i)->setChecked(i == index);
    }
    if (changed) {
        emit CurrentIndexChanged(index);
    }
}

QString AccentColorGrid::CurrentText() const {
    if (current_index_ < 0 || current_index_ >= names_.size()) {
        return QString();
    }
    return names_.at(current_index_);
}

QString AccentColorGrid::CurrentHex() const {
    return HexAt(current_index_);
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
