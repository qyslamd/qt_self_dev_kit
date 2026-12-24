#include "widgets/md3_color_dialog.h"

#include "widgets/md3_button.h"
#include "widgets/md3_line_edit.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>
#include <functional>

// 色相/饱和度二维面板：X 轴色相，Y 轴饱和度，明度由下方滑条控制
class Md3HueSaturationPanel : public QWidget {
public:
    explicit Md3HueSaturationPanel(QWidget* parent = nullptr) : QWidget(parent) {
        setObjectName(QStringLiteral("md3-color-hs-panel"));
        setMinimumHeight(210);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setCursor(Qt::CrossCursor);
    }

    void SetHsv(qreal hue, qreal saturation, qreal value) {
        hue_ = qBound(0.0, hue, 1.0);
        saturation_ = qBound(0.0, saturation, 1.0);
        value_ = qBound(0.0, value, 1.0);
        update();
    }

    std::function<void(qreal hue, qreal saturation)> on_changed;

protected:
    void paintEvent(QPaintEvent* event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QRectF area = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        const qreal radius = 12.0;
        QPainterPath clip;
        clip.addRoundedRect(area, radius, radius);
        painter.setClipPath(clip);

        // 底色：当前明度下的全饱和度色相渐变（红到红绕一圈）
        QLinearGradient hue_gradient(area.topLeft(), area.topRight());
        for (int i = 0; i <= 6; ++i) {
            const qreal position = i / 6.0;
            const qreal hue = (i == 6) ? 0.0 : position;
            hue_gradient.setColorAt(position, QColor::fromHsvF(hue, 1.0, value_));
        }
        painter.fillRect(area, hue_gradient);

        // 饱和度：顶部 0 饱和（同明度灰），底部完全饱和
        const QColor gray = QColor::fromHsvF(0.0, 0.0, value_);
        QColor transparent_gray = gray;
        transparent_gray.setAlpha(0);
        QLinearGradient saturation_gradient(area.topLeft(), area.bottomLeft());
        saturation_gradient.setColorAt(0.0, gray);
        saturation_gradient.setColorAt(1.0, transparent_gray);
        painter.fillRect(area, saturation_gradient);
        painter.setClipping(false);

        // 外描边
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(palette().color(QPalette::Mid), 1.0));
        painter.drawRoundedRect(area, radius, radius);

        // 取色点：深色描边打底，白色圆环叠在上面，任何底色都能看清
        const QPointF marker(area.left() + hue_ * area.width(), area.top() + saturation_ * area.height());
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(0, 0, 0, 110), 4.0));
        painter.drawEllipse(marker, 7.0, 7.0);
        painter.setPen(QPen(Qt::white, 2.0));
        painter.drawEllipse(marker, 7.0, 7.0);
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            dragging_ = true;
            UpdateFromPosition(event->pos());
            event->accept();
            return;
        }
        QWidget::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        if (dragging_ && (event->buttons() & Qt::LeftButton) != 0) {
            UpdateFromPosition(event->pos());
            event->accept();
            return;
        }
        QWidget::mouseMoveEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            dragging_ = false;
            event->accept();
            return;
        }
        QWidget::mouseReleaseEvent(event);
    }

private:
    void UpdateFromPosition(const QPoint& position) {
        const QRectF area = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        const qreal x = area.width() > 0.0 ? (position.x() - area.left()) / area.width() : 0.0;
        const qreal y = area.height() > 0.0 ? (position.y() - area.top()) / area.height() : 0.0;
        hue_ = qBound(0.0, x, 1.0);
        saturation_ = qBound(0.0, y, 1.0);
        update();
        if (on_changed) {
            on_changed(hue_, saturation_);
        }
    }

    qreal hue_ = 0.0;
    qreal saturation_ = 1.0;
    qreal value_ = 1.0;
    bool dragging_ = false;
};

// 明度滑条：黑到当前色相/饱和度的纯色渐变
class Md3ValueSlider : public QWidget {
public:
    explicit Md3ValueSlider(QWidget* parent = nullptr) : QWidget(parent) {
        setObjectName(QStringLiteral("md3-color-value-slider"));
        setFixedHeight(28);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setCursor(Qt::PointingHandCursor);
    }

    void SetHsv(qreal hue, qreal saturation, qreal value) {
        hue_ = qBound(0.0, hue, 1.0);
        saturation_ = qBound(0.0, saturation, 1.0);
        value_ = qBound(0.0, value, 1.0);
        update();
    }

    std::function<void(qreal value)> on_changed;

protected:
    void paintEvent(QPaintEvent* event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QRectF track = TrackRect();
        const qreal track_radius = track.height() / 2.0;
        QLinearGradient gradient(track.topLeft(), track.topRight());
        gradient.setColorAt(0.0, QColor(0, 0, 0));
        gradient.setColorAt(1.0, QColor::fromHsvF(hue_, saturation_, 1.0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(gradient);
        painter.drawRoundedRect(track, track_radius, track_radius);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(palette().color(QPalette::Mid), 1.0));
        painter.drawRoundedRect(track, track_radius, track_radius);

        const QPointF handle(track.left() + value_ * track.width(), track.center().y());
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, 50));
        painter.drawEllipse(handle + QPointF(0.0, 1.5), 8.5, 8.5);
        painter.setBrush(palette().color(QPalette::Window));
        painter.setPen(QPen(palette().color(QPalette::Dark), 1.5));
        painter.drawEllipse(handle, 8.0, 8.0);
        painter.setBrush(QColor::fromHsvF(hue_, saturation_, value_));
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(handle, 4.0, 4.0);
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            dragging_ = true;
            UpdateFromPosition(event->pos());
            event->accept();
            return;
        }
        QWidget::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        if (dragging_ && (event->buttons() & Qt::LeftButton) != 0) {
            UpdateFromPosition(event->pos());
            event->accept();
            return;
        }
        QWidget::mouseMoveEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            dragging_ = false;
            event->accept();
            return;
        }
        QWidget::mouseReleaseEvent(event);
    }

private:
    QRectF TrackRect() const { return QRectF(8.0, height() / 2.0 - 5.0, width() - 16.0, 10.0); }

    void UpdateFromPosition(const QPoint& position) {
        const QRectF track = TrackRect();
        const qreal value = track.width() > 0.0 ? (position.x() - track.left()) / track.width() : 0.0;
        value_ = qBound(0.0, value, 1.0);
        update();
        if (on_changed) {
            on_changed(value_);
        }
    }

    qreal hue_ = 0.0;
    qreal saturation_ = 1.0;
    qreal value_ = 1.0;
    bool dragging_ = false;
};

// 单色预览块：用于当前/新建颜色对比
class Md3ColorSwatch : public QWidget {
public:
    explicit Md3ColorSwatch(const QColor& color, QWidget* parent = nullptr) : QWidget(parent), color_(color) {
        setFixedHeight(44);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void SetColor(const QColor& color) {
        color_ = color;
        update();
    }

protected:
    void paintEvent(QPaintEvent* event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QRectF area = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        painter.setBrush(color_);
        painter.setPen(QPen(palette().color(QPalette::Mid), 1.0));
        painter.drawRoundedRect(area, 8.0, 8.0);
    }

private:
    QColor color_;
};

Md3ColorDialog::Md3ColorDialog(const QColor& initial_color, QWidget* parent) : QDialog(parent) {
    initial_color_ = initial_color.isValid() ? QColor(initial_color.red(), initial_color.green(), initial_color.blue())
                                             : QColor(0x00, 0x78, 0xD4);
    current_color_ = initial_color_;
    hue_ = initial_color_.hsvHueF();
    if (hue_ < 0.0) {
        hue_ = 0.0;
    }
    saturation_ = initial_color_.hsvSaturationF();
    value_ = initial_color_.valueF();

    setObjectName(QStringLiteral("md3-color-dialog"));
    setAttribute(Qt::WA_StyledBackground, true);
    setWindowTitle(QStringLiteral("选择主题色"));
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setModal(true);
    setMinimumWidth(440);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("选择主题色"), this);
    title->setObjectName(QStringLiteral("md3-color-title"));
    layout->addWidget(title);

    auto* hint =
        new QLabel(QStringLiteral("拖动面板选择色相与饱和度，再用滑条调整明度；也可以直接输入 Hex 或 RGB。"), this);
    hint->setProperty("role", QStringLiteral("caption"));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    hs_panel_ = new Md3HueSaturationPanel(this);
    hs_panel_->on_changed = [this](qreal hue, qreal saturation) {
        hue_ = hue;
        saturation_ = saturation;
        current_color_ =
            QColor::fromHsvF(qBound(0.0, hue_, 1.0), qBound(0.0, saturation_, 1.0), qBound(0.0, value_, 1.0)).toRgb();
        UpdateWidgets(true);
    };
    layout->addWidget(hs_panel_, 1);

    value_slider_ = new Md3ValueSlider(this);
    value_slider_->on_changed = [this](qreal value) {
        value_ = value;
        current_color_ =
            QColor::fromHsvF(qBound(0.0, hue_, 1.0), qBound(0.0, saturation_, 1.0), qBound(0.0, value_, 1.0)).toRgb();
        UpdateWidgets(true);
    };
    layout->addWidget(value_slider_);

    auto* preview_row = new QHBoxLayout();
    preview_row->setSpacing(12);
    auto* old_column = new QVBoxLayout();
    old_column->setSpacing(4);
    auto* old_label = new QLabel(QStringLiteral("当前"), this);
    old_label->setProperty("role", QStringLiteral("caption"));
    old_swatch_ = new Md3ColorSwatch(initial_color_, this);
    old_column->addWidget(old_label);
    old_column->addWidget(old_swatch_);
    auto* new_column = new QVBoxLayout();
    new_column->setSpacing(4);
    auto* new_label = new QLabel(QStringLiteral("新建"), this);
    new_label->setProperty("role", QStringLiteral("caption"));
    new_swatch_ = new Md3ColorSwatch(initial_color_, this);
    new_column->addWidget(new_label);
    new_column->addWidget(new_swatch_);
    preview_row->addLayout(old_column, 1);
    preview_row->addLayout(new_column, 1);
    layout->addLayout(preview_row);

    auto* hex_row = new QHBoxLayout();
    hex_row->setSpacing(8);
    auto* hex_label = new QLabel(QStringLiteral("Hex"), this);
    hex_label->setObjectName(QStringLiteral("md3-color-field-label"));
    hex_edit_ = new Md3LineEdit(this);
    hex_edit_->setObjectName(QStringLiteral("md3-color-hex"));
    hex_edit_->setMaxLength(7);
    hex_edit_->setPlaceholderText(QStringLiteral("#RRGGBB"));
    hex_row->addWidget(hex_label);
    hex_row->addWidget(hex_edit_, 1);
    layout->addLayout(hex_row);

    auto make_channel_spin = [this](const QString& name) {
        auto* spin = new QSpinBox(this);
        spin->setObjectName(name);
        spin->setRange(0, 255);
        spin->setFixedWidth(84);
        connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) {
            const QColor color(red_spin_->value(), green_spin_->value(), blue_spin_->value());
            SetColor(color, true);
        });
        return spin;
    };

    auto* rgb_row = new QHBoxLayout();
    rgb_row->setSpacing(8);
    auto* red_label = new QLabel(QStringLiteral("红"), this);
    red_label->setObjectName(QStringLiteral("md3-color-field-label"));
    red_spin_ = make_channel_spin(QStringLiteral("md3-color-red"));
    auto* green_label = new QLabel(QStringLiteral("绿"), this);
    green_label->setObjectName(QStringLiteral("md3-color-field-label"));
    green_spin_ = make_channel_spin(QStringLiteral("md3-color-green"));
    auto* blue_label = new QLabel(QStringLiteral("蓝"), this);
    blue_label->setObjectName(QStringLiteral("md3-color-field-label"));
    blue_spin_ = make_channel_spin(QStringLiteral("md3-color-blue"));
    rgb_row->addWidget(red_label);
    rgb_row->addWidget(red_spin_);
    rgb_row->addStretch(1);
    rgb_row->addWidget(green_label);
    rgb_row->addWidget(green_spin_);
    rgb_row->addStretch(1);
    rgb_row->addWidget(blue_label);
    rgb_row->addWidget(blue_spin_);
    layout->addLayout(rgb_row);

    static const QRegularExpression kHexPattern(QStringLiteral("^#?[0-9A-Fa-f]{6}$"));
    connect(hex_edit_, &QLineEdit::textChanged, this, [this](const QString& text) {
        const QString trimmed = text.trimmed();
        if (!kHexPattern.match(trimmed).hasMatch()) {
            return;
        }
        const QColor color(trimmed.startsWith(QLatin1Char('#')) ? trimmed : QStringLiteral("#") + trimmed);
        if (color.isValid()) {
            SetColor(color, false);
        }
    });
    connect(hex_edit_, &QLineEdit::editingFinished, this, [this]() {
        QString trimmed = hex_edit_->text().trimmed();
        if (kHexPattern.match(trimmed).hasMatch()) {
            const QColor color(trimmed.startsWith(QLatin1Char('#')) ? trimmed : QStringLiteral("#") + trimmed);
            if (color.isValid()) {
                SetColor(color, true);
                return;
            }
        }
        const QSignalBlocker blocker(hex_edit_);
        hex_edit_->setText(CurrentColor().name());
    });

    auto* buttons = new QWidget(this);
    buttons->setObjectName(QStringLiteral("md3-color-buttons"));
    auto* button_row = new QHBoxLayout(buttons);
    button_row->setContentsMargins(0, 4, 0, 0);
    button_row->setSpacing(8);
    auto* cancel = new Md3Button(QStringLiteral("取消"), buttons);
    cancel->setObjectName(QStringLiteral("md3-color-cancel"));
    cancel->SetVariant(Md3Button::Variant::Text);
    auto* ok = new Md3Button(QStringLiteral("确定"), buttons);
    ok->setObjectName(QStringLiteral("md3-color-ok"));
    ok->SetVariant(Md3Button::Variant::Filled);
    button_row->addStretch(1);
    button_row->addWidget(cancel);
    button_row->addWidget(ok);
    connect(ok, &QAbstractButton::clicked, this, &QDialog::accept);
    connect(cancel, &QAbstractButton::clicked, this, &QDialog::reject);
    layout->addWidget(buttons);

    ok->setFocus();
    UpdateWidgets(true);
    resize(480, sizeHint().height());
}

QColor Md3ColorDialog::SelectedColor() const {
    return CurrentColor();
}

bool Md3ColorDialog::PickColor(const QColor& initial_color, QColor* result, QWidget* parent) {
    Md3ColorDialog dialog(initial_color, parent);
    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }
    if (result != nullptr) {
        *result = dialog.SelectedColor();
    }
    return true;
}

QColor Md3ColorDialog::CurrentColor() const {
    return current_color_;
}

void Md3ColorDialog::SetColor(const QColor& color, bool update_hex_edit) {
    if (!color.isValid()) {
        return;
    }
    current_color_ = QColor(color.red(), color.green(), color.blue());
    qreal hue = current_color_.hsvHueF();
    if (hue < 0.0) {
        hue = 0.0;
    }
    hue_ = hue;
    saturation_ = current_color_.hsvSaturationF();
    value_ = current_color_.valueF();
    UpdateWidgets(update_hex_edit);
}

void Md3ColorDialog::UpdateWidgets(bool update_hex_edit) {
    const QColor color = current_color_;
    hs_panel_->SetHsv(hue_, saturation_, value_);
    value_slider_->SetHsv(hue_, saturation_, value_);
    new_swatch_->SetColor(color);
    {
        const QSignalBlocker block_red(red_spin_);
        const QSignalBlocker block_green(green_spin_);
        const QSignalBlocker block_blue(blue_spin_);
        red_spin_->setValue(color.red());
        green_spin_->setValue(color.green());
        blue_spin_->setValue(color.blue());
    }
    if (update_hex_edit) {
        const QSignalBlocker block_hex(hex_edit_);
        hex_edit_->setText(color.name());
    }
}
