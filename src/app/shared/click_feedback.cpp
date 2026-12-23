#include "click_feedback.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"
#include "shared/design_tokens.h"

#include <QApplication>
#include <QEvent>
#include <QEventLoop>
#include <QPainter>
#include <QPen>
#include <QTimer>

namespace {

// 等首帧绘制的兜底时长
constexpr int kFirstFrameTimeoutMs = 250;
constexpr qreal kCircleRadius = 11.0;

ClickFeedback* g_feedback = nullptr;
bool g_enabled = true;

}  // namespace

ClickFeedback* ClickFeedback::Install() {
    if (g_feedback == nullptr) {
        g_feedback = new ClickFeedback();
        g_enabled =
            ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigClickFeedback), kConfigClickFeedbackDefault);
        QObject::connect(&ConfigManager::instance(), &ConfigManager::configChanged, g_feedback, [](const QString& key) {
            if (key == QLatin1String(kConfigClickFeedback)) {
                g_enabled = ConfigManager::instance().get<bool>(QString::fromLatin1(kConfigClickFeedback),
                                                                kConfigClickFeedbackDefault);
                if (!g_enabled && g_feedback != nullptr) {
                    g_feedback->ClearFeedback();
                }
            }
        });
    }
    return g_feedback;
}

void ClickFeedback::Show(QWidget* target, const QPoint& global_pos) {
    if (g_feedback == nullptr || !g_enabled || target == nullptr) {
        return;
    }
    QWidget* host_window = target->window();
    if (host_window == nullptr || host_window == g_feedback || !host_window->isVisible()) {
        return;
    }
    // 宿主窗口未激活（比如用户切到别的程序）时不要浮到别的窗口上面
    if (!host_window->isActiveWindow() || host_window->isMinimized()) {
        return;
    }
    g_feedback->RetargetHost(host_window);
    const QPoint local = global_pos - host_window->frameGeometry().topLeft();
    if (!g_feedback->rect().contains(local)) {
        return;
    }

    QEventLoop loop;
    QTimer hold_timer;
    hold_timer.setSingleShot(true);
    hold_timer.setInterval(design_tokens::kDurationClickFeedback);
    QTimer timeout_timer;
    timeout_timer.setSingleShot(true);
    timeout_timer.setInterval(kFirstFrameTimeoutMs);
    const QMetaObject::Connection frame_conn = QObject::connect(g_feedback, &ClickFeedback::firstFramePainted,
                                                                &hold_timer, [&hold_timer]() { hold_timer.start(); });
    const QMetaObject::Connection finished_conn =
        QObject::connect(g_feedback, &ClickFeedback::feedbackFinished, &loop, &QEventLoop::quit);
    QObject::connect(&hold_timer, &QTimer::timeout, &loop, &QEventLoop::quit);
    QObject::connect(&timeout_timer, &QTimer::timeout, &loop, &QEventLoop::quit);
    timeout_timer.start();

    g_feedback->AddFeedback(local);
    loop.exec();
    QObject::disconnect(frame_conn);
    QObject::disconnect(finished_conn);
    hold_timer.stop();
    timeout_timer.stop();
    g_feedback->ClearFeedback();
}

bool ClickFeedback::IsEnabled() {
    return g_enabled;
}

void ClickFeedback::SetEnabled(bool enabled) {
    g_enabled = enabled;
    if (!g_enabled && g_feedback != nullptr) {
        g_feedback->ClearFeedback();
    }
}

bool ClickFeedback::FeedbackEnabled() const {
    return g_enabled;
}

int ClickFeedback::ActiveCount() const {
    return feedbacks_.size();
}

bool ClickFeedback::PreClickWait() const {
    return true;
}

ClickFeedback::ClickFeedback(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("click-feedback-layer"));
    // 独立无边框浮层：不抢焦点、不接收输入，只负责盖在宿主窗口和对话框上绘制
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_NoSystemBackground);
    setAutoFillBackground(false);
    setFocusPolicy(Qt::NoFocus);
    hide();

    // 预先创建原生窗口，首次点击不再承担建窗与分层样式初始化开销
    winId();

    // 应用级过滤器只观察当前宿主窗口的显隐/移动/销毁，不再从鼠标事件反推点击
    qApp->installEventFilter(this);
}

void ClickFeedback::HandleHostEvent(QEvent* event) {
    switch (event->type()) {
    case QEvent::Move:
    case QEvent::Resize:
        SyncHostGeometry();
        if (!feedbacks_.isEmpty() && host_ != nullptr && host_->isVisible() && !host_->isMinimized()) {
            if (!isVisible()) {
                show();
            }
            RaiseOverHost();
        }
        break;
    case QEvent::Show:
        SyncHostGeometry();
        if (!feedbacks_.isEmpty() && host_ != nullptr && !host_->isMinimized()) {
            show();
            RaiseOverHost();
        }
        break;
    case QEvent::WindowStateChange:
        SyncHostGeometry();
        if (host_ == nullptr) {
            break;
        }
        if (host_->isMinimized() || !host_->isVisible()) {
            hide();
        } else if (!feedbacks_.isEmpty()) {
            show();
            RaiseOverHost();
        }
        break;
    case QEvent::Hide:
    case QEvent::Close:
        ClearFeedback();
        break;
    case QEvent::Destroy:
        ClearFeedback();
        host_ = nullptr;
        break;
    case QEvent::WindowActivate:
        if (!feedbacks_.isEmpty()) {
            RaiseOverHost();
        }
        break;
    case QEvent::WindowDeactivate:
        ClearFeedback();
        break;
    default:
        break;
    }
}

bool ClickFeedback::eventFilter(QObject* watched, QEvent* event) {
    if (host_ != nullptr && watched == host_) {
        HandleHostEvent(event);
    }
    return false;
}

void ClickFeedback::RetargetHost(QWidget* window) {
    if (host_ == window) {
        SyncHostGeometry();
        return;
    }
    // 换到另一个顶层窗口（比如对话框）时，旧窗口上的反馈不再有意义
    ClearFeedback();
    host_ = window;
    SyncHostGeometry();
}

void ClickFeedback::SyncHostGeometry() {
    if (host_ == nullptr) {
        return;
    }
    const QRect frame = host_->frameGeometry();
    if (geometry() != frame) {
        setGeometry(frame);
    }
}

void ClickFeedback::RaiseOverHost() {
    if (host_ == nullptr || host_->isHidden() || host_->isMinimized()) {
        return;
    }
    raise();
    // 弹起/点击处理结束后宿主可能再次置顶，下一轮事件循环再抬一次
    QTimer::singleShot(0, this, [this]() {
        if (isVisible() && host_ != nullptr && !host_->isHidden() && !host_->isMinimized()) {
            raise();
        }
    });
}

void ClickFeedback::AddFeedback(const QPoint& local_position) {
    feedbacks_.append(Feedback{local_position, false});
    SyncHostGeometry();
    show();
    // 浮层已可见时 show() 不会触发重绘，必须主动排一次 update()
    update();
    RaiseOverHost();
}

void ClickFeedback::ClearFeedback() {
    const bool had_feedback = !feedbacks_.isEmpty();
    feedbacks_.clear();
    hide();
    if (had_feedback) {
        emit feedbackFinished();
    }
}

void ClickFeedback::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    // X11 下窗口管理器可能只更新了宿主 frameGeometry 而没先投递 Move 事件，
    // 首帧绘制前再对齐一次，避免反馈圆画在窗口旧位置上
    SyncHostGeometry();
    // 外部点击反馈用 MD3 的 tertiary（与 primary 互补的角色），从应用调色板取，
    // 随主题、强调色即时变化，单元测试也不用链入 theme_style。
    const QColor accent = palette().color(QPalette::Highlight);
    const QColor tertiary = palette().color(QPalette::Link);
    const bool dark = palette().color(QPalette::Window).lightness() < 128;
    const QColor color = tertiary.isValid() ? tertiary : accent;
    // 浅色主题用深色描边、深色主题用浅色描边，保证落在同类强调色或相近底上仍有轮廓
    const QColor outline = dark ? QColor(255, 255, 255, 190) : QColor(0, 0, 0, 120);
    bool started_any = false;
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(QPen(outline, 1.5));
        painter.setBrush(color);

        for (Feedback& feedback : feedbacks_) {
            if (!feedback.painted) {
                feedback.painted = true;
                started_any = true;
            }
            const QPointF center = feedback.position + QPointF(0.5, 0.5);
            painter.drawEllipse(center, kCircleRadius - 0.75, kCircleRadius - 0.75);
        }
    }
    if (started_any) {
        emit firstFramePainted();
    }
}
