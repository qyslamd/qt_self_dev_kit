#include "about_banner.h"

#include <QPainter>
#include <QPalette>
#include <QShowEvent>

namespace {

constexpr int kBannerHeight = 140;
constexpr int kTickMs = 1000 / 15;

// 四档覆盖度：空、阴影点、细点、实心
constexpr qreal kDiameter[4] = {0.0, 0.30, 0.58, 0.90};

QColor MixColor(const QColor& from, const QColor& to, qreal t) {
    return QColor::fromRgbF(from.redF() + (to.redF() - from.redF()) * t,
                            from.greenF() + (to.greenF() - from.greenF()) * t,
                            from.blueF() + (to.blueF() - from.blueF()) * t);
}

}  // namespace

AboutBanner::AboutBanner(const QString& text, QWidget* parent) : QWidget(parent), text_(text), scene_(text) {
    setObjectName(QStringLiteral("about-banner"));
    setFixedHeight(kBannerHeight);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    // 15fps 够用：扫光本来就是慢速横向移动
    tick_.setInterval(kTickMs);
    connect(&tick_, &QTimer::timeout, this, [this]() {
        scene_.Update(clock_.elapsed() / 1000.0);
        update();
    });

    ApplyPalette();
    scene_.Update(0.0);
    clock_.start();
}

void AboutBanner::SetText(const QString& text) {
    if (text_ == text) {
        return;
    }
    text_ = text;
    scene_ = BigText(text);
    scene_.Update(clock_.elapsed() / 1000.0);
    update();
}

QSize AboutBanner::sizeHint() const {
    return QSize(scene_.Width() * 18, kBannerHeight);
}

void AboutBanner::ApplyPalette() {
    const QPalette pal = palette();
    const QColor ink = pal.color(QPalette::WindowText);
    const QColor accent = pal.color(QPalette::Highlight);
    colors_[BigText::kShadow] = pal.color(QPalette::Mid);
    colors_[BigText::kInk] = ink;
    colors_[BigText::kInkTrail] = MixColor(accent, ink, 0.55);
    colors_[BigText::kSweep] = accent;
}

void AboutBanner::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    ApplyPalette();

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);

    const int cols = scene_.Width();
    const int rows = scene_.Height();
    const qreal cell = qMin(static_cast<qreal>(width()) / cols, static_cast<qreal>(height()) / rows);
    if (cell <= 0.0) {
        return;
    }
    const qreal ox = (width() - cell * cols) * 0.5;
    const qreal oy = (height() - cell * rows) * 0.5;

    const std::vector<uint8_t>& step = scene_.Step();
    const std::vector<uint8_t>& color = scene_.Colors();
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            const size_t k = static_cast<size_t>(r) * cols + c;
            if (step[k] == 0) {
                continue;
            }
            const qreal radius = kDiameter[step[k]] * cell * 0.5;
            painter.setBrush(colors_[color[k]]);
            painter.drawEllipse(QPointF(ox + (c + 0.5) * cell, oy + (r + 0.5) * cell), radius, radius);
        }
    }
}

void AboutBanner::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    tick_.start();
}

void AboutBanner::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    tick_.stop();
}
