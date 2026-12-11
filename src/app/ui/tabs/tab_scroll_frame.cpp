#include "tab_scroll_frame.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>
#include <QTabBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

namespace {

constexpr int kScrollButtonSize = 22;
constexpr int kVerticalButtonWidth = 32;
// 点一次滚过三四个标签，太少会点得很累
constexpr int kScrollStep = 240;

// 箭头图标：禁用态用同形状的低透明度位图，避免"看起来还能点"
QIcon MakeChevronIcon(const QString& path) {
    QIcon icon;
    icon.addFile(path, QSize(12, 12), QIcon::Normal);
    const QPixmap source = icon.pixmap(12, 12);
    QPixmap dimmed(source.size());
    dimmed.fill(Qt::transparent);
    QPainter painter(&dimmed);
    painter.setOpacity(0.35);
    painter.drawPixmap(0, 0, source);
    icon.addPixmap(dimmed, QIcon::Disabled);
    return icon;
}

QToolButton* MakeScrollButton(const QString& name, const QString& icon_path, QWidget* parent) {
    auto* button = new QToolButton(parent);
    button->setObjectName(name);
    button->setIcon(MakeChevronIcon(icon_path));
    button->setIconSize(QSize(12, 12));
    button->setCursor(Qt::PointingHandCursor);
    button->setFocusPolicy(Qt::NoFocus);
    button->setAutoRaise(true);
    return button;
}

}  // namespace

TabScrollFrame::TabScrollFrame(Qt::Orientation orientation, QWidget* parent)
    : QFrame(parent), orientation_(orientation) {
    view_ = new QWidget(this);
    view_->setObjectName(QStringLiteral("tab-scroll-view"));
    view_->installEventFilter(this);

    if (orientation_ == Qt::Horizontal) {
        prev_ = MakeScrollButton(QStringLiteral("tab-scroll-prev"),
                                 QStringLiteral(":/resources/icons/svg/chevron_left.svg"), this);
        next_ = MakeScrollButton(QStringLiteral("tab-scroll-next"),
                                 QStringLiteral(":/resources/icons/svg/chevron_right.svg"), this);
        prev_->setFixedWidth(kScrollButtonSize);
        next_->setFixedWidth(kScrollButtonSize);
        auto* layout = new QHBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        layout->addWidget(prev_);
        layout->addWidget(view_, 1);
        layout->addWidget(next_);
    } else {
        prev_ = MakeScrollButton(QStringLiteral("tab-scroll-prev"),
                                 QStringLiteral(":/resources/icons/svg/chevron_up.svg"), this);
        next_ = MakeScrollButton(QStringLiteral("tab-scroll-next"),
                                 QStringLiteral(":/resources/icons/svg/chevron_down.svg"), this);
        // 竖排时按钮收成居中的小胶囊；整条宽度的大按钮箭头贴边，很难看
        for (QToolButton* button : {prev_, next_}) {
            button->setFixedSize(kVerticalButtonWidth, kScrollButtonSize);
            button->setProperty("vertical", true);
        }
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 3, 0, 3);
        layout->setSpacing(3);
        layout->addWidget(prev_, 0, Qt::AlignHCenter);
        layout->addWidget(view_, 1);
        layout->addWidget(next_, 0, Qt::AlignHCenter);
    }

    connect(prev_, &QToolButton::clicked, this, [this]() { ScrollBy(-kScrollStep); });
    connect(next_, &QToolButton::clicked, this, [this]() { ScrollBy(kScrollStep); });
}

void TabScrollFrame::SetTabBar(QTabBar* bar) {
    bar_ = bar;
    offset_ = 0;
    if (bar_ == nullptr) {
        return;
    }
    bar_->setParent(view_);
    bar_->move(0, 0);
    bar_->installEventFilter(this);
    // 标签条会被重建：销毁后容器可能还会收到 resize 之类的回调，先断开引用
    connect(bar_, &QObject::destroyed, this, [this]() { bar_ = nullptr; });
    connect(bar_, &QTabBar::currentChanged, this, [this](int index) { EnsureTabVisible(index); });
    UpdateButtons();
    ApplyOffset();
}

QTabBar* TabScrollFrame::TabBar() const {
    return bar_;
}

void TabScrollFrame::Refresh() {
    UpdateButtons();
    ApplyOffset();
}

bool TabScrollFrame::eventFilter(QObject* watched, QEvent* event) {
    if (watched == view_ && event->type() == QEvent::Resize) {
        // 可见区变了：内容尺寸和滚动范围都要重新算
        UpdateButtons();
        ApplyOffset();
    }
    return QFrame::eventFilter(watched, event);
}

int TabScrollFrame::ViewLength() const {
    if (view_ == nullptr) {
        return 0;
    }
    const QSize size = view_->size();
    return orientation_ == Qt::Horizontal ? size.width() : size.height();
}

int TabScrollFrame::ContentLength() const {
    if (bar_ == nullptr) {
        return 0;
    }
    const QSize hint = bar_->sizeHint();
    return orientation_ == Qt::Horizontal ? hint.width() : hint.height();
}

int TabScrollFrame::MaxOffset() const {
    return qMax(0, ContentLength() - ViewLength());
}

void TabScrollFrame::ApplyOffset() {
    if (bar_ == nullptr || view_ == nullptr) {
        return;
    }
    offset_ = qBound(0, offset_, MaxOffset());
    if (orientation_ == Qt::Horizontal) {
        bar_->resize(qMax(ContentLength(), view_->width()), view_->height());
        bar_->move(-offset_, 0);
    } else {
        bar_->resize(view_->width(), qMax(ContentLength(), view_->height()));
        bar_->move(0, -offset_);
    }
    UpdateButtons();
}

void TabScrollFrame::ScrollBy(int delta) {
    offset_ = qBound(0, offset_ + delta, MaxOffset());
    ApplyOffset();
}

void TabScrollFrame::UpdateButtons() {
    if (prev_ == nullptr || next_ == nullptr) {
        return;
    }
    const int max_offset = MaxOffset();
    const bool overflow = max_offset > 0;
    prev_->setVisible(overflow);
    next_->setVisible(overflow);
    prev_->setEnabled(overflow && offset_ > 0);
    next_->setEnabled(overflow && offset_ < max_offset);
}

void TabScrollFrame::EnsureTabVisible(int index) {
    // 窗口还没显示（构造期加标签）时标签矩形尚未定型，别拿它算滚动量
    if (bar_ == nullptr || index < 0 || !bar_->isVisible() || MaxOffset() <= 0) {
        return;
    }
    const QRect rect = bar_->tabRect(index);
    if (!rect.isValid()) {
        return;
    }
    const int start = orientation_ == Qt::Horizontal ? rect.left() : rect.top();
    const int end = orientation_ == Qt::Horizontal ? rect.right() : rect.bottom();
    if (start < offset_) {
        offset_ = start;
    } else if (end > offset_ + ViewLength()) {
        offset_ = end - ViewLength();
    }
    ApplyOffset();
}
