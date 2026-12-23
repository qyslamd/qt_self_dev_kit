#include "tab_scroll_frame.h"

#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>
#include <QTabBar>
#include <QToolButton>
#include <QWidget>

namespace {

constexpr int kScrollButtonSize = 22;
constexpr int kVerticalButtonWidth = 32;
// 点一次滚过三四个标签，太少会点得很累
constexpr int kScrollStep = 240;

// 箭头图标：可选染色；禁用态用同形状的低透明度位图，避免"看起来还能点"
QIcon MakeChevronIcon(const QString& path, const QColor& tint) {
    QIcon icon;
    icon.addFile(path, QSize(12, 12), QIcon::Normal);
    QPixmap source = icon.pixmap(12, 12);
    if (tint.isValid() && !source.isNull()) {
        QPixmap tinted(source.size());
        tinted.fill(Qt::transparent);
        QPainter tint_painter(&tinted);
        tint_painter.drawPixmap(0, 0, source);
        tint_painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        tint_painter.fillRect(tinted.rect(), tint);
        source = tinted;
    }
    QIcon result;
    result.addPixmap(source, QIcon::Normal);
    QPixmap dimmed(source.size());
    dimmed.fill(Qt::transparent);
    QPainter painter(&dimmed);
    painter.setOpacity(0.35);
    painter.drawPixmap(0, 0, source);
    result.addPixmap(dimmed, QIcon::Disabled);
    return result;
}

QToolButton* MakeScrollButton(const QString& name, const QString& icon_path, QWidget* parent, const QColor& tint) {
    auto* button = new QToolButton(parent);
    button->setObjectName(name);
    button->setIcon(MakeChevronIcon(icon_path, tint));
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

    // 不在容器里用 Q[VH]BoxLayout 摆按钮：窗口被拖窄时它会算错位置，把箭头放到
    // 容器外面去。这里全部手动给几何，窗口多宽都一致
    if (orientation_ == Qt::Horizontal) {
        // 标题栏命中测试只认控件矩形：用一块透明覆盖层标记"真正的标签可见区"，
        // 这样标签右侧的空白仍然让标题栏可拖动
        hit_area_ = new QWidget(view_);
        hit_area_->setObjectName(QStringLiteral("tab-hit-area"));
        hit_area_->setAttribute(Qt::WA_TransparentForMouseEvents);
        prev_icon_path_ = QStringLiteral(":/resources/icons/svg/chevron_left.svg");
        next_icon_path_ = QStringLiteral(":/resources/icons/svg/chevron_right.svg");
        prev_ = MakeScrollButton(QStringLiteral("tab-scroll-prev"), prev_icon_path_, this, QColor());
        next_ = MakeScrollButton(QStringLiteral("tab-scroll-next"), next_icon_path_, this, QColor());
    } else {
        prev_icon_path_ = QStringLiteral(":/resources/icons/svg/chevron_up.svg");
        next_icon_path_ = QStringLiteral(":/resources/icons/svg/chevron_down.svg");
        prev_ = MakeScrollButton(QStringLiteral("tab-scroll-prev"), prev_icon_path_, this, QColor());
        next_ = MakeScrollButton(QStringLiteral("tab-scroll-next"), next_icon_path_, this, QColor());
        // 竖排时按钮收成居中的小胶囊；整条宽度的大按钮箭头贴边，很难看
        for (QToolButton* button : {prev_, next_}) {
            button->setProperty("vertical", true);
        }
    }

    connect(prev_, &QToolButton::clicked, this, [this]() { ScrollBy(-kScrollStep); });
    connect(next_, &QToolButton::clicked, this, [this]() { ScrollBy(kScrollStep); });
}

void TabScrollFrame::resizeEvent(QResizeEvent* event) {
    QFrame::resizeEvent(event);
    ApplyOffset();
}

void TabScrollFrame::SetTabBar(QTabBar* bar) {
    bar_ = bar;
    offset_ = 0;
    if (bar_ == nullptr) {
        return;
    }
    bar_->setParent(view_);
    bar_->move(0, 0);
    // 标签条会被重建：销毁后容器可能还会收到 resize 之类的回调，先断开引用
    connect(bar_, &QObject::destroyed, this, [this]() { bar_ = nullptr; });
    connect(bar_, &QTabBar::currentChanged, this, [this](int index) { EnsureTabVisible(index); });
    UpdateButtons();
    ApplyOffset();
}

QTabBar* TabScrollFrame::TabBar() const {
    return bar_;
}

void TabScrollFrame::SetIconTint(const QColor& color) {
    if (icon_tint_ == color) {
        return;
    }
    icon_tint_ = color;
    UpdateButtonIcons();
}

void TabScrollFrame::UpdateButtonIcons() {
    if (prev_ != nullptr && !prev_icon_path_.isEmpty()) {
        prev_->setIcon(MakeChevronIcon(prev_icon_path_, icon_tint_));
    }
    if (next_ != nullptr && !next_icon_path_.isEmpty()) {
        next_->setIcon(MakeChevronIcon(next_icon_path_, icon_tint_));
    }
}

void TabScrollFrame::Refresh() {
    UpdateButtons();
    ApplyOffset();
}

QWidget* TabScrollFrame::HitTestArea() const {
    return hit_area_;
}

QToolButton* TabScrollFrame::PrevButton() const {
    return prev_;
}

QToolButton* TabScrollFrame::NextButton() const {
    return next_;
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
    if (prev_ == nullptr || next_ == nullptr || view_ == nullptr) {
        return;
    }
    const int content = ContentLength();
    const int width = this->width();
    const int height = this->height();
    const int available = orientation_ == Qt::Horizontal ? width : height;
    const bool overflow = content > available;
    const int edge = overflow ? kScrollButtonSize : 0;

    if (orientation_ == Qt::Horizontal) {
        if (overflow) {
            prev_->setGeometry(0, 0, kScrollButtonSize, height);
            next_->setGeometry(qMax(0, width - kScrollButtonSize), 0, kScrollButtonSize, height);
        }
        view_->setGeometry(edge, 0, qMax(0, width - 2 * edge), height);
    } else {
        if (overflow) {
            const int button_x = qMax(0, (width - kVerticalButtonWidth) / 2);
            prev_->setGeometry(button_x, 0, kVerticalButtonWidth, kScrollButtonSize);
            next_->setGeometry(button_x, qMax(0, height - kScrollButtonSize), kVerticalButtonWidth, kScrollButtonSize);
        }
        view_->setGeometry(0, edge, width, qMax(0, height - 2 * edge));
    }

    UpdateButtons();

    if (bar_ == nullptr) {
        return;
    }
    offset_ = qBound(0, offset_, MaxOffset());
    if (orientation_ == Qt::Horizontal) {
        // 标签条按内容宽度排版，超出可见区的部分由容器平移露出
        bar_->resize(content, view_->height());
        bar_->move(-offset_, 0);
        if (hit_area_ != nullptr) {
            // 只有可见的标签占位需要放行鼠标；右侧空白还给标题栏拖动
            hit_area_->setGeometry(0, 0, qMin(view_->width(), content), view_->height());
        }
    } else {
        bar_->resize(view_->width(), qMax(content, view_->height()));
        bar_->move(0, -offset_);
    }
}

void TabScrollFrame::ScrollBy(int delta) {
    offset_ = qBound(0, offset_ + delta, MaxOffset());
    ApplyOffset();
}

void TabScrollFrame::UpdateButtons() {
    if (prev_ == nullptr || next_ == nullptr) {
        return;
    }
    const int available = orientation_ == Qt::Horizontal ? width() : height();
    const bool overflow = ContentLength() > available;
    const int max_offset = MaxOffset();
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
