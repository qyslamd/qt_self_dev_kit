#include "titlebar.h"

#include "config/config_defs.h"
#include "systembutton.h"
#include "theme/theme_style.h"
#include "widgets/md3_segmented_button.h"

#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QToolButton>
#include <QVariant>
#include <QWidget>

class TitleBarPrivate {
public:
    QWidget* host_ = nullptr;
    QHBoxLayout* layout_ = nullptr;
    QHBoxLayout* extra_layout_ = nullptr;
    QLabel* icon_label_ = nullptr;
    QLabel* title_label_ = nullptr;
    Md3SegmentedButton* layout_switch_ = nullptr;
    QToolButton* pin_button_ = nullptr;
    QToolButton* min_button_ = nullptr;
    QToolButton* max_button_ = nullptr;
    QToolButton* close_button_ = nullptr;
};

namespace {

constexpr int kBarHeight = 36;
constexpr int kButtonWidth = 46;
// 标签条与系统按钮之间留出的空白：标签再多也要能按住标题栏拖窗口
constexpr int kTabDragGap = 40;

int LayoutIndexFromPosition(const QString& position) {
    if (position == QLatin1String(kAppearanceTabPositionLeft)) {
        return 1;
    }
    if (position == QLatin1String(kAppearanceTabPositionRight)) {
        return 2;
    }
    return 0;
}

QString LayoutPositionFromIndex(int index) {
    switch (index) {
    case 1:
        return QString::fromLatin1(kAppearanceTabPositionLeft);
    case 2:
        return QString::fromLatin1(kAppearanceTabPositionRight);
    default:
        return QString::fromLatin1(kAppearanceTabPositionTop);
    }
}

// 白色线稿按给定颜色重染：标题栏底色是主色，图标要跟标题文字同色
QPixmap TintedPixmap(const QString& path, const QColor& color, int size) {
    const QPixmap source = QIcon(path).pixmap(size, size);
    if (source.isNull()) {
        return source;
    }
    QPixmap result(source.size());
    result.fill(Qt::transparent);
    QPainter painter(&result);
    painter.drawPixmap(0, 0, source);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(result.rect(), color);
    return result;
}

void ConfigureSystemButtonIcons(QToolButton* button_ptr, const QColor& color) {
    if (button_ptr == nullptr) {
        return;
    }
    auto* button = static_cast<SystemButton*>(button_ptr);
    const QString object_name = button->objectName();
    int icon_size = 12;
    QString normal;
    QString checked;
    if (object_name == QLatin1String("pin-button")) {
        icon_size = 15;
        normal = QStringLiteral("pin");
        checked = QStringLiteral("pin-fill");
    } else if (object_name == QLatin1String("min-button")) {
        normal = QStringLiteral("minimize");
    } else if (object_name == QLatin1String("max-button")) {
        normal = QStringLiteral("maximize");
        checked = QStringLiteral("restore");
    } else if (object_name == QLatin1String("close-button")) {
        normal = QStringLiteral("close");
    }
    button->setIconSize(QSize(icon_size, icon_size));
    if (!normal.isEmpty()) {
        button->SetIconNormal(QIcon(TintedPixmap(QStringLiteral(":/window-bar/%1.svg").arg(normal), color, icon_size)));
    }
    if (!checked.isEmpty()) {
        button->SetIconChecked(
            QIcon(TintedPixmap(QStringLiteral(":/window-bar/%1.svg").arg(checked), color, icon_size)));
    }
}

}  // namespace
QToolButton* TitleBar::pin_button() const {
    return d_func()->pin_button_;
}
QToolButton* TitleBar::min_button() const {
    return d_func()->min_button_;
}
QToolButton* TitleBar::max_button() const {
    return d_func()->max_button_;
}
QToolButton* TitleBar::close_button() const {
    return d_func()->close_button_;
}

TitleBar::TitleBar(QWidget* host, QWidget* parent) : QFrame(parent), d_ptr(new TitleBarPrivate) {
    d_func()->host_ = host;
    setObjectName(QStringLiteral("title-bar"));
    setFixedHeight(kBarHeight);

    d_func()->layout_ = new QHBoxLayout(this);
    d_func()->layout_->setContentsMargins(0, 0, 0, 0);
    d_func()->layout_->setSpacing(0);

    // 左上角应用图标：两种标签位置都保留
    d_func()->layout_->addSpacing(10);
    d_func()->icon_label_ = new QLabel(this);
    d_func()->icon_label_->setObjectName(QStringLiteral("title-icon"));
    d_func()->icon_label_->setFixedSize(16, 16);
    d_func()->icon_label_->setPixmap(QIcon(QStringLiteral(":/icons/app_icon_small.svg")).pixmap(16, 16));
    d_func()->icon_label_->setCursor(Qt::PointingHandCursor);
    d_func()->icon_label_->installEventFilter(this);
    d_func()->layout_->addWidget(d_func()->icon_label_);
    d_func()->layout_->addSpacing(8);

    // 左侧布局分段控件：顶部 / 左侧 / 右侧三个图标；侧栏固定按钮在侧栏自己的顶部
    d_func()->layout_switch_ = new Md3SegmentedButton(
        QStringList{QString(), QString(), QString()},
        QStringList{QStringLiteral(":/icons/layout-top.svg"), QStringLiteral(":/icons/layout-left.svg"),
                    QStringLiteral(":/icons/layout-right.svg")},
        this);
    d_func()->layout_switch_->setObjectName(QStringLiteral("layout-button"));
    d_func()->layout_switch_->SetCompact(true);
    d_func()->layout_switch_->setAccessibleName(QStringLiteral("标签位置"));
    d_func()->layout_switch_->setToolTip(QStringLiteral("标签位置：顶部 / 左侧 / 右侧"));
    d_func()->layout_switch_->setFocusPolicy(Qt::NoFocus);
    d_func()->layout_->addWidget(d_func()->layout_switch_);
    d_func()->layout_->addSpacing(6);
    connect(d_func()->layout_switch_, &Md3SegmentedButton::CurrentIndexChanged, this,
            [this](int index) { emit LayoutPositionRequested(LayoutPositionFromIndex(index)); });

    d_func()->title_label_ = new QLabel(this);
    d_func()->title_label_->setObjectName(QStringLiteral("title-label"));
    d_func()->title_label_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    d_func()->title_label_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    d_func()->title_label_->hide();
    d_func()->layout_->addWidget(d_func()->title_label_);

    auto* extra = new QWidget(this);
    extra->setObjectName(QStringLiteral("title-extra"));
    // 扩展区吃掉标题栏剩余宽度：标签条的滚动容器要能跟着窗口变宽
    extra->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    d_func()->extra_layout_ = new QHBoxLayout(extra);
    d_func()->extra_layout_->setContentsMargins(8, 0, 8, 0);
    d_func()->extra_layout_->setSpacing(6);
    d_func()->layout_->addWidget(extra);
    d_func()->layout_->addSpacing(kTabDragGap);

    d_func()->pin_button_ = CreateButton(QStringLiteral("pin-button"));
    d_func()->pin_button_->setCheckable(true);
    d_func()->min_button_ = CreateButton(QStringLiteral("min-button"));
    d_func()->max_button_ = CreateButton(QStringLiteral("max-button"));
    d_func()->max_button_->setCheckable(true);
    d_func()->close_button_ = CreateButton(QStringLiteral("close-button"));

    d_func()->layout_->addWidget(d_func()->pin_button_);
    d_func()->layout_->addWidget(d_func()->min_button_);
    d_func()->layout_->addWidget(d_func()->max_button_);
    d_func()->layout_->addWidget(d_func()->close_button_);

    connect(d_func()->pin_button_, &QAbstractButton::clicked, this, &TitleBar::PinRequested);
    connect(d_func()->min_button_, &QAbstractButton::clicked, this, &TitleBar::MinimizeRequested);
    connect(d_func()->max_button_, &QAbstractButton::clicked, this, &TitleBar::MaximizeRequested);
    connect(d_func()->close_button_, &QAbstractButton::clicked, this, &TitleBar::CloseRequested);

    if (d_func()->host_) {
        d_func()->title_label_->setText(d_func()->host_->windowTitle());
        d_func()->host_->installEventFilter(this);
    }
    RefreshTitleColor();
}

QWidget* TitleBar::layout_switch() const {
    return d_func()->layout_switch_;
}

void TitleBar::SetLayoutPosition(const QString& position) {
    if (d_func()->layout_switch_ == nullptr) {
        return;
    }
    const QSignalBlocker blocker(d_func()->layout_switch_);
    d_func()->layout_switch_->SetCurrentIndex(LayoutIndexFromPosition(position), false);
}

void TitleBar::SetBackdropActive(bool active) {
    if (property("backdrop").toBool() == active) {
        return;
    }
    setProperty("backdrop", active);
    RefreshTitleColor();
    update();
}

QColor TitleBar::TitleColor() const {
    const theme_style::ThemePalette theme = theme_style::CurrentThemePalette();
    return property("backdrop").toBool() ? theme.ink : theme.chrome_text;
}

TitleBarPrivate* TitleBar::d_func() const {
    return d_ptr.data();
}

TitleBar::~TitleBar() {
    if (d_func()->host_) {
        d_func()->host_->removeEventFilter(this);
    }
}

void TitleBar::AddExtraWidget(QWidget* widget) {
    if (!widget) {
        return;
    }
    d_func()->extra_layout_->addWidget(widget);
}

QWidget* TitleBar::icon_widget() const {
    return d_func()->icon_label_;
}

void TitleBar::SetSystemControlsVisible(bool visible) {
    d_func()->icon_label_->setVisible(visible);
    d_func()->pin_button_->setVisible(visible);
    d_func()->min_button_->setVisible(visible);
    d_func()->max_button_->setVisible(visible);
    d_func()->close_button_->setVisible(visible);
}

void TitleBar::SetTitleVisible(bool visible) {
    if (visible) {
        RefreshTitleColor();
    }
    d_func()->title_label_->setVisible(visible);
}

void TitleBar::RefreshTitleColor() {
    // 底座 label.qss 给所有 QLabel 设了 color，QSS 优先级高于 palette，
    // 只改 palette 会被它盖掉，所以把标题栏文字色写回样式表。
    // 取值来自 MD3 surface-container 对 on-surface，标签条文字同源。
    const QColor color = TitleColor();
    d_func()->title_label_->setStyleSheet(QStringLiteral("color: %1;").arg(color.name()));
    for (QToolButton* button :
         {d_func()->pin_button_, d_func()->min_button_, d_func()->max_button_, d_func()->close_button_}) {
        ConfigureSystemButtonIcons(button, color);
    }
    if (d_func()->layout_switch_ != nullptr) {
        d_func()->layout_switch_->update();
    }
}

QToolButton* TitleBar::CreateButton(const QString& object_name) {
    auto* button = new SystemButton(this);
    button->setObjectName(object_name);
    button->setProperty("system-button", true);
    button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    button->setFixedWidth(kButtonWidth);

    // 图标跟标题栏文字同色：按 chrome_text 染色，换主题或方案不用另配资源
    ConfigureSystemButtonIcons(button, theme_style::CurrentThemePalette().chrome_text);
    return button;
}

bool TitleBar::eventFilter(QObject* obj, QEvent* event) {
    if (obj == d_func()->icon_label_ && event->type() == QEvent::MouseButtonRelease &&
        static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton) {
        Q_EMIT SystemMenuRequested(d_func()->icon_label_->mapToGlobal(d_func()->icon_label_->rect().bottomLeft()));
        return true;
    }
    if (obj == d_func()->host_) {
        switch (event->type()) {
        case QEvent::WindowTitleChange:
            d_func()->title_label_->setText(d_func()->host_->windowTitle());
            break;
        case QEvent::PaletteChange:
            RefreshTitleColor();
            break;
        case QEvent::WindowStateChange:
            d_func()->max_button_->setChecked(d_func()->host_->isMaximized());
            break;
        default:
            break;
        }
    }
    return QFrame::eventFilter(obj, event);
}
