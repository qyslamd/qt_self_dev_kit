#include "toast.h"

#include "shared/design_tokens.h"
#include "shared/theme_style.h"

#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>

namespace {

constexpr int kBottomMargin = 28;
constexpr int kPaddingX = 20;
constexpr int kHeight = 38;
constexpr int kMaxWidth = 520;
constexpr int kFadeInMs = design_tokens::kDurationFadeIn;
constexpr int kFadeOutMs = design_tokens::kDurationFadeOut;

struct ToastColors {
    QColor background;
    QColor foreground;
};

ToastColors KindColors(ToastKind kind) {
    const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
    switch (kind) {
    case ToastKind::kSuccess:
        return {md3.success_container, md3.on_success_container};
    case ToastKind::kWarning:
        return {md3.warning_container, md3.on_warning_container};
    case ToastKind::kError:
        return {md3.error_container, md3.on_error_container};
    case ToastKind::kInfo:
    default:
        return {md3.primary_container, md3.on_primary_container};
    }
}

}  // namespace

// 宿主窗口上的临时提示浮层：底部居中、淡入淡出、自动消失。
// 同一个宿主只保留一个实例，重复调用更新文案并重新计时。
class ToastOverlay : public QWidget {
    Q_OBJECT
    // 只读文案：funq 之类的外部工具用它断言提示内容
    Q_PROPERTY(QString text READ Text)
public:
    explicit ToastOverlay(QWidget* host);

    QString Text() const { return text_; }

    void Show(const QString& text, ToastKind kind, int duration_ms);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void Reposition();
    void StartFadeIn();
    void StartFadeOut();

    QWidget* host_ = nullptr;
    QTimer* hide_timer_ = nullptr;
    QVariantAnimation* fade_ = nullptr;
    QString text_;
    ToastKind kind_ = ToastKind::kInfo;
    qreal opacity_ = 0.0;
};

ToastOverlay::ToastOverlay(QWidget* host) : QWidget(host), host_(host) {
    setObjectName(QStringLiteral("toast-overlay"));
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_TranslucentBackground);
    hide();

    hide_timer_ = new QTimer(this);
    hide_timer_->setSingleShot(true);
    connect(hide_timer_, &QTimer::timeout, this, [this]() { StartFadeOut(); });

    fade_ = new QVariantAnimation(this);
    connect(fade_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        opacity_ = value.toReal();
        update();
    });
    connect(fade_, &QVariantAnimation::finished, this, [this]() {
        if (opacity_ <= 0.01) {
            hide();
        }
    });

    host_->installEventFilter(this);
}

void ToastOverlay::Show(const QString& text, ToastKind kind, int duration_ms) {
    text_ = text;
    kind_ = kind;

    QFont text_font = font();
    text_font.setPointSizeF(10.5);
    setFont(text_font);
    const QFontMetrics metrics(text_font);
    resize(qMin(kMaxWidth, metrics.horizontalAdvance(text_) + kPaddingX * 2), kHeight);
    Reposition();

    const bool was_visible = opacity_ > 0.01;
    show();
    raise();
    hide_timer_->start(duration_ms);
    if (!was_visible) {
        StartFadeIn();
    }
    update();
}

bool ToastOverlay::eventFilter(QObject* watched, QEvent* event) {
    if (watched == host_ && event->type() == QEvent::Resize) {
        Reposition();
    }
    return QWidget::eventFilter(watched, event);
}

void ToastOverlay::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setOpacity(opacity_);

    const ToastColors colors = KindColors(kind_);
    painter.setPen(Qt::NoPen);
    painter.setBrush(colors.background);
    painter.drawRoundedRect(QRectF(rect()), height() / 2.0, height() / 2.0);

    painter.setPen(colors.foreground);
    painter.setFont(font());
    painter.drawText(rect().adjusted(kPaddingX, 0, -kPaddingX, 0), Qt::AlignCenter, text_);
}

void ToastOverlay::Reposition() {
    if (host_ == nullptr) {
        return;
    }
    const int x = (host_->width() - width()) / 2;
    const int y = host_->height() - height() - kBottomMargin;
    move(qMax(0, x), qMax(0, y));
}

void ToastOverlay::StartFadeIn() {
    fade_->stop();
    fade_->setDuration(kFadeInMs);
    fade_->setStartValue(opacity_);
    fade_->setEndValue(1.0);
    fade_->start();
}

void ToastOverlay::StartFadeOut() {
    fade_->stop();
    fade_->setDuration(kFadeOutMs);
    fade_->setStartValue(opacity_);
    fade_->setEndValue(0.0);
    fade_->start();
}

void ShowToast(QWidget* host, const QString& text, ToastKind kind, int duration_ms) {
    if (host == nullptr) {
        return;
    }
    auto* toast = host->findChild<ToastOverlay*>(QStringLiteral("toast-overlay"));
    if (toast == nullptr) {
        toast = new ToastOverlay(host);
    }
    toast->Show(text, kind, duration_ms);
}

#include "toast.moc"
