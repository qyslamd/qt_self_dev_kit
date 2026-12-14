#include "click_ripple.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "shared/design_tokens.h"

#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <cmath>

namespace {

constexpr int kTickMs = 16;
// 900 毫秒：人眼要确认得出这一步点在了哪，400 毫秒一闪就过去了
constexpr qint64 kDurationMs = design_tokens::kDurationRipple;
constexpr qreal kDotRadius = 4.5;
constexpr qreal kRingRadius = 6.0;
constexpr qreal kRingSpread = 34.0;
// 真人点击传播副本的判定窗口：Qt 在同一个分发里把事件往父链送，几十毫秒足够
constexpr qint64 kPropagationWindowMs = 40;

ClickRipple* g_ripple = nullptr;
bool g_enabled = true;

}  // namespace

ClickRipple* ClickRipple::Install(QWidget* host) {
    if (g_ripple == nullptr && host != nullptr) {
        g_ripple = new ClickRipple(host);
        g_enabled =
            ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigClickRipple), kConfigClickRippleDefault);
        QObject::connect(&ConfigManager::instance(), &ConfigManager::configChanged, g_ripple, [](const QString& key) {
            if (key == QLatin1String(kConfigClickRipple)) {
                g_enabled = ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigClickRipple),
                                                                kConfigClickRippleDefault);
            }
        });
    }
    return g_ripple;
}

bool ClickRipple::IsEnabled() {
    return g_enabled;
}

void ClickRipple::SetEnabled(bool enabled) {
    g_enabled = enabled;
}

ClickRipple::ClickRipple(QWidget* host) : QWidget(host) {
    setObjectName(QStringLiteral("click-ripple-layer"));
    // 覆盖整个宿主窗口，只画不接事件：点到哪一层都和没它一样
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_NoSystemBackground);
    setGeometry(host->rect());
    hide();

    clock_.start();
    tick_ = new QTimer(this);
    tick_->setInterval(kTickMs);
    connect(tick_, &QTimer::timeout, this, &ClickRipple::Tick);

    host->installEventFilter(this);
    // 应用级过滤器：funq 的点击是 postEvent 到目标控件的，这里能收到
    qApp->installEventFilter(this);
}

bool ClickRipple::eventFilter(QObject* watched, QEvent* event) {
    if (watched == parentWidget() && event->type() == QEvent::Resize) {
        setGeometry(parentWidget()->rect());
        return false;
    }
    // 事件过滤器收到的是"谁接收这个事件"，不是装在哪；装在 qApp 上就能看到
    // 全应用的事件，这里按类型筛，不看 watched
    if (!g_enabled) {
        return false;
    }
    if (event->type() != QEvent::MouseButtonPress && event->type() != QEvent::MouseButtonDblClick) {
        return false;
    }
    const auto* mouse = static_cast<QMouseEvent*>(event);
    // 真人点击来自窗口系统（spontaneous），只有外部驱动的才算"演示动作"。
    // 但真人点击若没被那个控件接收，Qt 会把同一个事件沿父链再送一遍，这些
    // 副本的 spontaneous 是假——所以还要看"刚刚是否有同位置的真人按下"
    if (event->spontaneous()) {
        last_spontaneous_pos_ = mouse->globalPos();
        spontaneous_clock_.restart();
        return false;
    }
    if (spontaneous_clock_.isValid() && spontaneous_clock_.elapsed() < kPropagationWindowMs &&
        last_spontaneous_pos_ == mouse->globalPos()) {
        return false;
    }
    const QPoint local = parentWidget()->mapFromGlobal(mouse->globalPos());
    // 点在窗口外（别的顶层窗口上）就不画，涟漪层只覆盖本窗口
    if (parentWidget()->rect().contains(local)) {
        AddRipple(local);
    }
    return false;
}

void ClickRipple::AddRipple(const QPoint& local_position) {
    ripples_.append(Ripple{local_position, clock_.elapsed()});
    if (!tick_->isActive()) {
        tick_->start();
    }
    raise();
    show();
}

void ClickRipple::Tick() {
    const qint64 now = clock_.elapsed();
    for (int i = ripples_.size() - 1; i >= 0; --i) {
        if (now - ripples_.at(i).start_ms > kDurationMs) {
            ripples_.removeAt(i);
        }
    }
    if (ripples_.isEmpty()) {
        tick_->stop();
        hide();
        return;
    }
    update();
}

void ClickRipple::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    const qint64 now = clock_.elapsed();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);

    for (const Ripple& ripple : ripples_) {
        const qreal t = qBound(0.0, static_cast<qreal>(now - ripple.start_ms) / kDurationMs, 1.0);
        const QPointF center = ripple.position + QPointF(0.5, 0.5);

        // 中心那一点：前 40% 保持实心，之后才淡出
        QColor dot = design_tokens::AutomationColor();
        dot.setAlphaF(qBound(0.0, (1.0 - t) / 0.6, 1.0) * 0.9);
        painter.setBrush(dot);
        painter.drawEllipse(center, kDotRadius, kDotRadius);

        // 外扩的环：半径随进度长大，透明度一路降到 0
        QColor ring = design_tokens::AutomationColor();
        // 环在前 15% 淡入、后段再淡出，避免一上来就是个亮圈晃眼
        const qreal fade_in = qBound(0.0, t / 0.15, 1.0);
        ring.setAlphaF(fade_in * std::pow(1.0 - t, 1.5) * 0.9);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(ring, 2.0));
        const qreal radius = kRingRadius + kRingSpread * t;
        painter.drawEllipse(center, radius, radius);
    }
}
