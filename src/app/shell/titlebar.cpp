#include "titlebar.h"

#include "windowbutton.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMouseEvent>
#include <QSizePolicy>
#include <QVariant>
#include <QWidget>

namespace {

constexpr int kBarHeight = 36;
constexpr int kButtonWidth = 46;
// 标签条与系统按钮之间留出的空白：标签再多也要能按住标题栏拖窗口
constexpr int kTabDragGap = 40;

}  // namespace

TitleBar::TitleBar(QWidget* host, QWidget* parent) : QFrame(parent), host_(host) {
    setObjectName(QStringLiteral("title-bar"));
    setFixedHeight(kBarHeight);

    layout_ = new QHBoxLayout(this);
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(0);

    // 左上角应用图标：两种标签位置都保留
    layout_->addSpacing(10);
    icon_label_ = new QLabel(this);
    icon_label_->setObjectName(QStringLiteral("title-icon"));
    icon_label_->setFixedSize(16, 16);
    icon_label_->setPixmap(QIcon(QStringLiteral(":/icons/app_icon_small.svg")).pixmap(16, 16));
    icon_label_->setCursor(Qt::PointingHandCursor);
    icon_label_->installEventFilter(this);
    layout_->addWidget(icon_label_);
    layout_->addSpacing(6);

    title_label_ = new QLabel(this);
    title_label_->setObjectName(QStringLiteral("title-label"));
    title_label_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    title_label_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    layout_->addWidget(title_label_);

    auto* extra = new QWidget(this);
    extra->setObjectName(QStringLiteral("title-extra"));
    // 扩展区吃掉标题栏剩余宽度：标签条的滚动容器要能跟着窗口变宽
    extra->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    extra_layout_ = new QHBoxLayout(extra);
    extra_layout_->setContentsMargins(8, 0, 8, 0);
    extra_layout_->setSpacing(6);
    layout_->addWidget(extra);
    layout_->addSpacing(kTabDragGap);

    pin_button_ = CreateButton(QStringLiteral("pin-button"));
    pin_button_->setCheckable(true);
    min_button_ = CreateButton(QStringLiteral("min-button"));
    max_button_ = CreateButton(QStringLiteral("max-button"));
    max_button_->setCheckable(true);
    close_button_ = CreateButton(QStringLiteral("close-button"));

    layout_->addWidget(pin_button_);
    layout_->addWidget(min_button_);
    layout_->addWidget(max_button_);
    layout_->addWidget(close_button_);

    connect(pin_button_, &QAbstractButton::clicked, this, &TitleBar::PinRequested);
    connect(min_button_, &QAbstractButton::clicked, this, &TitleBar::MinimizeRequested);
    connect(max_button_, &QAbstractButton::clicked, this, &TitleBar::MaximizeRequested);
    connect(close_button_, &QAbstractButton::clicked, this, &TitleBar::CloseRequested);

    if (host_) {
        title_label_->setText(host_->windowTitle());
        host_->installEventFilter(this);
    }
}

TitleBar::~TitleBar() {
    if (host_) {
        host_->removeEventFilter(this);
    }
}

void TitleBar::AddExtraWidget(QWidget* widget) {
    if (!widget) {
        return;
    }
    extra_layout_->addWidget(widget);
}

QWidget* TitleBar::icon_widget() const {
    return icon_label_;
}

void TitleBar::SetTitleVisible(bool visible) {
    title_label_->setVisible(visible);
}

QWK::WindowButton* TitleBar::CreateButton(const QString& object_name) {
    auto* button = new QWK::WindowButton(this);
    button->setObjectName(object_name);
    button->setProperty("system-button", true);
    button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    button->setFixedWidth(kButtonWidth);
    return button;
}

bool TitleBar::eventFilter(QObject* obj, QEvent* event) {
    if (obj == icon_label_ && event->type() == QEvent::MouseButtonRelease &&
        static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton) {
        Q_EMIT SystemMenuRequested(icon_label_->mapToGlobal(icon_label_->rect().bottomLeft()));
        return true;
    }
    if (obj == host_) {
        switch (event->type()) {
        case QEvent::WindowTitleChange:
            title_label_->setText(host_->windowTitle());
            break;
        case QEvent::WindowStateChange:
            max_button_->setChecked(host_->isMaximized());
            break;
        default:
            break;
        }
    }
    return QFrame::eventFilter(obj, event);
}
