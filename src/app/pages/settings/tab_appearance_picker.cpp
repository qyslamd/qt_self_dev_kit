#include "pages/settings/tab_appearance_picker.h"

#include "core/config/config_defs.h"
#include "shared/theme_style.h"
#include "shell/tabbar_style.h"

#include <QAbstractButton>
#include <QEvent>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QPen>
#include <QSignalBlocker>

namespace {

constexpr int kPreviewWidth = 162;
constexpr int kPreviewHeight = 86;
constexpr int kPreviewSpacing = 8;
constexpr int kPreviewAreaHeight = 38;

class TabAppearancePreviewButton : public QAbstractButton {
public:
    TabAppearancePreviewButton(const QString& setting, const QString& name, QWidget* parent)
        : QAbstractButton(parent), setting_(setting), name_(name) {
        setCheckable(true);
        setAutoExclusive(true);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::StrongFocus);
        setFixedSize(kPreviewWidth, kPreviewHeight);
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

        const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
        const QRectF tile = QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5);
        const bool selected = isChecked();
        const QColor fill = theme.HasMaterial() ? theme.glass_panel : theme.surface_alt;
        QColor border = selected ? theme.accent.accent : theme.border;
        if (!selected && isEnabled() && (underMouse() || hasFocus())) {
            border = theme.accent.hover;
        }
        painter.setPen(QPen(border, selected ? 2.0 : 1.0));
        painter.setBrush(fill);
        painter.drawRoundedRect(tile, 8.0, 8.0);

        const QRect preview(static_cast<int>(tile.left() + 10.0), static_cast<int>(tile.top() + 8.0),
                            static_cast<int>(tile.width() - 20.0), kPreviewAreaHeight);
        PaintTabAppearancePreview(&painter, preview, setting_);

        QFont label_font = font();
        label_font.setPixelSize(12);
        if (selected) {
            label_font.setWeight(QFont::DemiBold);
        }
        painter.setFont(label_font);
        painter.setPen(selected ? theme.accent.accent : theme.ink_muted);
        const QRect label_rect(static_cast<int>(tile.left()), preview.bottom() + 8, static_cast<int>(tile.width()), 20);
        painter.drawText(label_rect, Qt::AlignCenter, name_);
    }

    void enterEvent(QEvent* event) override {
        QAbstractButton::enterEvent(event);
        update();
    }

    void leaveEvent(QEvent* event) override {
        QAbstractButton::leaveEvent(event);
        update();
    }

    void changeEvent(QEvent* event) override {
        QAbstractButton::changeEvent(event);
        switch (event->type()) {
        case QEvent::PaletteChange:
        case QEvent::StyleChange:
        case QEvent::FontChange:
            update();
            break;
        default:
            break;
        }
    }

private:
    QString setting_;
    QString name_;
};

}  // namespace

TabAppearancePicker::TabAppearancePicker(QWidget* parent) : QGroupBox(parent) {
    setObjectName(QStringLiteral("settings-tab-appearance"));
    setTitle(QStringLiteral("标签外观"));
    setAccessibleName(QStringLiteral("标签外观"));

    auto* outer = new QHBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    auto* grid = new QGridLayout();
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(kPreviewSpacing);
    grid->setVerticalSpacing(kPreviewSpacing);

    struct Option {
        QString setting;
        QString name;
    };
    const QVector<Option> options = {
        {QString::fromLatin1(kAppearanceTabChrome), QStringLiteral("胶囊")},
        {QString::fromLatin1(kAppearanceTabPuzzle), QStringLiteral("拼图")},
        {QString::fromLatin1(kAppearanceTabBookmark), QStringLiteral("书签")},
        {QString::fromLatin1(kAppearanceTabFirefox), QStringLiteral("Firefox")},
    };
    for (int i = 0; i < options.size(); ++i) {
        const Option& option = options.at(i);
        auto* button = new TabAppearancePreviewButton(option.setting, option.name, this);
        button->setObjectName(QStringLiteral("settings-tab-appearance-option-%1").arg(i));
        button->setToolTip(option.name);
        button->setAccessibleName(option.name);
        grid->addWidget(button, 0, i);
        connect(button, &QAbstractButton::clicked, this, [this, i]() { SetCurrentIndex(i); });
        buttons_.append(button);
        names_.append(option.name);
        settings_.append(option.setting);
    }
    outer->addLayout(grid);
    outer->addStretch(1);
}

void TabAppearancePicker::SetCurrentIndex(int index) {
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

QString TabAppearancePicker::CurrentText() const {
    if (current_index_ < 0 || current_index_ >= names_.size()) {
        return QString();
    }
    return names_.at(current_index_);
}

QString TabAppearancePicker::SettingAt(int index) const {
    if (index < 0 || index >= settings_.size()) {
        return QString();
    }
    return settings_.at(index);
}

int TabAppearancePicker::IndexOfSetting(const QString& setting) const {
    for (int i = 0; i < settings_.size(); ++i) {
        if (settings_.at(i) == setting) {
            return i;
        }
    }
    return -1;
}
