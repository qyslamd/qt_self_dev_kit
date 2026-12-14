#include "theme_switch_button.h"

#include <QEvent>
#include <QFocusEvent>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace {

// 1em = 16px：轨道 48x24；四周再留一点给投影和 focus 外圈
constexpr qreal kEm = 16.0;
constexpr qreal kPadding = 4.0;
constexpr int kDurationMs = 300;

// 参数照 CSS 的写法：色相 0..360，饱和度和亮度是百分比 0..100
QColor Hsl(qreal h, qreal s, qreal l, qreal a = 1.0) {
    return QColor::fromHslF(h / 360.0, s / 100.0, l / 100.0, a);
}

QColor MixColor(const QColor& from, const QColor& to, qreal t) {
    const qreal keep = qBound(0.0, t, 1.0);
    return QColor::fromRgbF(from.redF() * (1.0 - keep) + to.redF() * keep,
                            from.greenF() * (1.0 - keep) + to.greenF() * keep,
                            from.blueF() * (1.0 - keep) + to.blueF() * keep);
}

QEasingCurve Bezier(qreal x1, qreal y1, qreal x2, qreal y2) {
    QEasingCurve curve(QEasingCurve::BezierSpline);
    curve.addCubicBezierSegment(QPointF(x1, y1), QPointF(x2, y2), QPointF(1.0, 1.0));
    return curve;
}

qreal Curve(const QEasingCurve& curve, qreal t) {
    return curve.valueForProgress(qBound(0.0, t, 1.0));
}

// 带延迟的过渡：delay 是占总时长的比例（CSS 里 .15s / .3s = 0.5）
qreal Delayed(qreal elapsed, qreal delay) {
    return qBound(0.0, (elapsed - delay) / (1.0 - delay), 1.0);
}

// CSS linear-gradient(angle)：0deg 朝上，顺时针
QLinearGradient GradientForAngle(const QRectF& rect, qreal angle_deg) {
    const qreal rad = qDegreesToRadians(angle_deg);
    const QPointF direction(qSin(rad), -qCos(rad));
    const QPointF center = rect.center();
    const qreal length = qAbs(rect.width() * direction.x()) + qAbs(rect.height() * direction.y());
    return QLinearGradient(center - direction * (length / 2.0), center + direction * (length / 2.0));
}

const QEasingCurve& TimingCurve() {
    static const QEasingCurve curve = Bezier(0.76, 0.05, 0.24, 0.95);
    return curve;
}

const QEasingCurve& InCurve() {
    static const QEasingCurve curve = Bezier(0.76, 0.05, 0.86, 0.06);
    return curve;
}

const QEasingCurve& OutCurve() {
    static const QEasingCurve curve = Bezier(0.05, 0.76, 0.06, 0.86);
    return curve;
}

// 太阳：appear=1 完全显示，0 收起（左移 0.75em、转 -30 度、缩到 .75，光芒收回）
void DrawSun(QPainter& painter, const QPointF& center, qreal appear) {
    if (appear <= 0.001) {
        return;
    }
    const qreal hide = 1.0 - appear;
    painter.save();
    painter.setOpacity(appear);
    painter.translate(center.x() - 0.75 * hide, center.y());
    painter.rotate(-30.0 * hide);
    const qreal scale = 0.75 * (1.0 - 0.25 * hide) / 12.0;
    painter.scale(scale, scale);
    painter.translate(-6.0, -6.0);
    painter.setPen(QPen(Qt::white, 1.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QPointF(6.0, 6.0), 2.0, 2.0);
    // 光芒相当于 CSS 的 stroke-dashoffset：线长 1.5，偏移到 1.5 就整段藏掉
    const qreal ray_length = 1.5 * appear;
    for (int i = 0; i < 8; ++i) {
        painter.save();
        painter.translate(6.0, 6.0);
        painter.rotate(45.0 * i);
        painter.drawLine(QPointF(0.0, 4.0), QPointF(0.0, 4.0 + ray_length));
        painter.restore();
    }
    painter.restore();
}

// 月亮：appear=1 停在 -1.5em、原始大小；0 收起（在 -0.75em、转 30 度、缩到 .75）
void DrawMoon(QPainter& painter, const QPointF& center, qreal appear) {
    if (appear <= 0.001) {
        return;
    }
    painter.save();
    painter.setOpacity(appear);
    painter.translate(center.x() - 0.75 - 0.75 * appear, center.y());
    painter.rotate(30.0 * (1.0 - appear));
    const qreal scale = 0.75 * (0.75 + 0.25 * appear) / 12.0;
    painter.scale(scale, scale);
    painter.translate(-6.0, -6.0);
    painter.translate(6.0, 6.0);
    painter.rotate(-45.0);
    painter.translate(-6.0, -6.0);
    QPainterPath path;
    path.moveTo(9.0, 10.0);
    path.cubicTo(6.791, 10.0, 5.0, 8.209, 5.0, 6.0);
    path.cubicTo(5.0, 3.791, 6.791, 2.0, 9.0, 2.0);
    path.cubicTo(9.304, 2.0, 9.598, 2.041, 9.883, 2.105);
    path.cubicTo(8.888, 1.113, 7.516, 0.5, 6.0, 0.5);
    path.cubicTo(2.962, 0.5, 0.5, 2.962, 0.5, 6.0);
    path.cubicTo(0.5, 9.038, 2.962, 11.5, 6.0, 11.5);
    path.cubicTo(7.516, 11.5, 8.888, 10.887, 9.883, 9.895);
    path.cubicTo(9.598, 9.959, 9.305, 10.0, 9.0, 10.0);
    path.closeSubpath();
    painter.setPen(QPen(Qt::white, 1.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(path);
    painter.restore();
}

}  // namespace

ThemeSwitchButton::ThemeSwitchButton(QWidget* parent) : QAbstractButton(parent) {
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setFixedSize(int(3.0 * kEm + 2.0 * kPadding), int(1.5 * kEm + 2.0 * kPadding));

    animation_.setDuration(kDurationMs);
    // 总进度走线性，各属性在 paintEvent 里各自套 CSS 里的缓动曲线
    animation_.setEasingCurve(QEasingCurve::Linear);
    connect(&animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        progress_ = value.toReal();
        update();
    });
}

void ThemeSwitchButton::SetCheckedWithoutAnimation(bool checked) {
    suppress_animation_ = true;
    setChecked(checked);
    suppress_animation_ = false;
    animation_.stop();
    progress_ = isChecked() ? 1.0 : 0.0;
    update();
}

void ThemeSwitchButton::checkStateSet() {
    QAbstractButton::checkStateSet();
    if (!suppress_animation_) {
        StartAnimation();
    }
}

void ThemeSwitchButton::StartAnimation() {
    const qreal target = isChecked() ? 1.0 : 0.0;
    animation_.stop();
    if (qFuzzyCompare(progress_ + 1.0, target + 1.0)) {
        return;
    }
    animation_.setStartValue(progress_);
    animation_.setEndValue(target);
    animation_.start();
}

void ThemeSwitchButton::changeEvent(QEvent* event) {
    QAbstractButton::changeEvent(event);
    if (event->type() == QEvent::EnabledChange) {
        update();
    }
}

void ThemeSwitchButton::focusInEvent(QFocusEvent* event) {
    QAbstractButton::focusInEvent(event);
    focus_visible_ = event->reason() != Qt::MouseFocusReason;
    update();
}

void ThemeSwitchButton::focusOutEvent(QFocusEvent* event) {
    QAbstractButton::focusOutEvent(event);
    focus_visible_ = false;
    update();
}

void ThemeSwitchButton::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    if (!isEnabled()) {
        painter.setOpacity(0.45);
    }
    painter.translate(kPadding, kPadding);
    painter.scale(kEm, kEm);

    // 以下坐标都以 em 为单位，对应 CSS 里的 em 尺寸
    const QRectF track(0.0, 0.0, 3.0, 1.5);
    const qreal radius = 0.75;
    const qreal eased = Curve(TimingCurve(), progress_);

    // 轨道投影：box-shadow 0.125em 0.125em 0.25em hsla(223,90%,10%,0.2)。
    // QPainter 没有模糊，用几层扩散的半透明圆角矩形近似
    painter.setPen(Qt::NoPen);
    for (int i = 0; i < 4; ++i) {
        const qreal spread = 0.03 + 0.03 * i;
        painter.setBrush(Hsl(223, 90, 10, 0.05));
        painter.drawRoundedRect(track.translated(0.125, 0.125).adjusted(-spread, -spread, spread, spread),
                                radius + spread, radius + spread);
    }

    // focus-visible 外圈：0 0 0 0.125em hsl(223,90%,50%)
    if (focus_visible_) {
        painter.setPen(QPen(Hsl(223, 90, 50), 0.125));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(track.adjusted(-0.0625, -0.0625, 0.0625, 0.0625), radius + 0.0625, radius + 0.0625);
    }

    QPainterPath track_path;
    track_path.addRoundedRect(track, radius, radius);
    painter.setPen(Qt::NoPen);
    painter.setBrush(MixColor(Hsl(210, 90, 70), Hsl(290, 90, 40), eased));
    painter.drawPath(track_path);

    // ::before 渐变遮罩：linear-gradient(120deg, 颜色 20%, 透明 80%)
    painter.save();
    painter.setClipPath(track_path);
    const QColor before = MixColor(Hsl(50, 90, 50), Hsl(220, 90, 40), eased);
    QLinearGradient gradient = GradientForAngle(track, 120.0);
    gradient.setColorAt(0.0, before);
    gradient.setColorAt(0.2, before);
    QColor transparent = before;
    transparent.setAlpha(0);
    gradient.setColorAt(0.8, transparent);
    gradient.setColorAt(1.0, transparent);
    painter.fillRect(track, gradient);
    painter.restore();

    // 图标：切到深色时太阳立刻走（in 曲线）、月亮延迟半程来（out 曲线）；切回浅色反过来
    const qreal elapsed = isChecked() ? progress_ : 1.0 - progress_;
    const qreal sun_appear = isChecked() ? 1.0 - Curve(InCurve(), elapsed) : Curve(OutCurve(), Delayed(elapsed, 0.5));
    const qreal moon_appear = isChecked() ? Curve(OutCurve(), Delayed(elapsed, 0.5)) : 1.0 - Curve(InCurve(), elapsed);
    const QPointF icon_center(3.0 - 0.75, 0.75);
    DrawSun(painter, icon_center, sun_appear);
    DrawMoon(painter, icon_center, moon_appear);

    // ::after 滑块：1.25em 圆，中心从 0.75em 移到 2.25em，白 -> 黑
    const QPointF thumb_center(0.125 + 0.625 + 1.5 * eased, 0.75);
    const qreal thumb_radius = 0.625;
    painter.setPen(Qt::NoPen);
    painter.setBrush(Hsl(223, 90, 10, 0.1));
    painter.drawEllipse(thumb_center + QPointF(0.05, 0.05), thumb_radius, thumb_radius);
    painter.setBrush(MixColor(Qt::white, Qt::black, eased));
    painter.drawEllipse(thumb_center, thumb_radius, thumb_radius);
}
