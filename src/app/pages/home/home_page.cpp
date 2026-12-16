#include "home_page.h"

#include "shared/design_tokens.h"

#include <QAbstractButton>
#include <QGridLayout>
#include <QLabel>
#include <QPaintEvent>
#include <QPainter>
#include <QVBoxLayout>

namespace {

// 应用图标是白色的（本来画在主色标签条上），放到白卡片上会看不见。
// 统一染成主色：既看得见，也和全局品牌色一致
QPixmap TintedIcon(const QIcon& icon, const QColor& color, int size) {
    const QPixmap source = icon.pixmap(size, size);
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

constexpr int kCardWidth = 252;
constexpr int kCardHeight = 116;
constexpr int kColumns = 3;

// 卡片自绘：图标、标题、一句说明，悬停时描边换成主色。
// 用 QAbstractButton 而不是 QFrame，是为了白拿 click 信号与键盘可达性
class HomeCard : public QAbstractButton {
public:
    explicit HomeCard(const HomePageEntry& entry, QWidget* parent) : QAbstractButton(parent), entry_(entry) {
        setObjectName(QStringLiteral("home-card-") + entry.id);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::TabFocus);
        setAttribute(Qt::WA_Hover, true);
        // 撑满网格单元格：三列等分页宽，卡片右缘才和标题/描述对齐
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setText(entry.title);
        setToolTip(entry.description);
        setAccessibleName(entry.title);
    }

    QSize sizeHint() const override { return QSize(kCardWidth, kCardHeight); }

protected:
    void paintEvent(QPaintEvent* event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QPalette pal = palette();
        const QColor accent = pal.color(QPalette::Highlight);
        const bool hot = underMouse() || hasFocus();
        const QRectF box = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

        painter.setPen(QPen(hot ? accent : pal.color(QPalette::Mid), hot ? 1.5 : 1.0));
        painter.setBrush(hot ? pal.color(QPalette::AlternateBase) : pal.color(QPalette::Base));
        painter.drawRoundedRect(box, design_tokens::kRadiusLg, design_tokens::kRadiusLg);

        // 图标：白色线稿染成主色，白底上才看得见
        const QPixmap icon = TintedIcon(entry_.icon, accent, 24);
        if (!icon.isNull()) {
            painter.drawPixmap(design_tokens::kSpaceLg, design_tokens::kSpaceLg, icon);
        }

        // 标题
        QFont title_font = font();
        title_font.setPixelSize(design_tokens::kFontTitle);
        title_font.setWeight(QFont::DemiBold);
        painter.setFont(title_font);
        painter.setPen(pal.color(QPalette::WindowText));
        const int title_left = design_tokens::kSpaceLg + (icon.isNull() ? 0 : 24 + design_tokens::kSpaceMd);
        painter.drawText(QRect(title_left, design_tokens::kSpaceLg, width() - title_left - design_tokens::kSpaceLg, 24),
                         Qt::AlignLeft | Qt::AlignVCenter, entry_.title);

        // 说明：两行以内，超出省略
        QFont desc_font = font();
        desc_font.setPixelSize(design_tokens::kFontCaption);
        painter.setFont(desc_font);
        painter.setPen(pal.color(QPalette::PlaceholderText));
        const QRect desc_rect(design_tokens::kSpaceLg, 60, width() - 2 * design_tokens::kSpaceLg, 40);
        painter.drawText(desc_rect, Qt::AlignLeft | Qt::TextWordWrap, entry_.description);
    }

    void enterEvent(QEvent* event) override {
        QAbstractButton::enterEvent(event);
        update();
    }

    void leaveEvent(QEvent* event) override {
        QAbstractButton::leaveEvent(event);
        update();
    }

private:
    HomePageEntry entry_;
};

}  // namespace

HomePage::HomePage(const QList<HomePageEntry>& entries, QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("home-page"));

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("qwidget_new_ui"), this);
    title->setObjectName(QStringLiteral("home-title"));
    layout->addWidget(title);

    auto* desc = new QLabel(QStringLiteral("选一个页面开始。打开的页面会出现在标签条上，右上角的叉可以关掉它。"), this);
    desc->setObjectName(QStringLiteral("home-desc"));
    layout->addWidget(desc);

    auto* grid = new QGridLayout();
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(design_tokens::kSpaceMd);
    grid->setVerticalSpacing(design_tokens::kSpaceMd);

    for (int i = 0; i < entries.size(); ++i) {
        const HomePageEntry& entry = entries.at(i);
        auto* card = new HomeCard(entry, this);
        connect(card, &QAbstractButton::clicked, this, [this, id = entry.id]() { emit PageRequested(id); });
        grid->addWidget(card, i / kColumns, i % kColumns, Qt::AlignTop);
    }
    // 三列等分页宽（原来把 stretch 给了没有卡片的第 4 列，网格右侧空出一大块）
    for (int column = 0; column < kColumns; ++column) {
        grid->setColumnStretch(column, 1);
    }
    layout->addLayout(grid);
    layout->addStretch(1);
}
