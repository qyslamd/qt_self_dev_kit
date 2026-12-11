#include "sidebar.h"

#include "style/style_sheet.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVariant>

namespace {

// 导航图标统一是白色描边；选中态改成强调色，才看得清白底上的图标
QPixmap TintPixmap(const QPixmap& source, const QColor& color) {
    QPixmap result(source.size());
    result.fill(Qt::transparent);
    QPainter painter(&result);
    painter.drawPixmap(0, 0, source);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(result.rect(), color);
    return result;
}

}  // namespace

SideBar::SideBar(QWidget* parent) : QFrame(parent) {
    setObjectName(QStringLiteral("sidebar"));
    setFixedWidth(220);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 20, 16, 20);
    root->setSpacing(8);

    auto* brand_row = new QHBoxLayout();
    auto* logo = new QLabel(this);
    logo->setObjectName(QStringLiteral("sidebar-logo"));
    logo->setFixedSize(28, 28);
    auto* brand = new QLabel(QStringLiteral("PinHome"), this);
    brand->setObjectName(QStringLiteral("sidebar-brand"));
    brand_row->addWidget(logo);
    brand_row->addWidget(brand);
    brand_row->addStretch(1);
    root->addLayout(brand_row);
    root->addSpacing(16);

    nav_layout_ = new QVBoxLayout();
    nav_layout_->setSpacing(4);
    root->addLayout(nav_layout_);
    root->addStretch(1);
    root->addWidget(CreatePromoCard());

    nav_group_ = new QButtonGroup(this);
    nav_group_->setExclusive(true);
}

void SideBar::AddNavItem(const QString& icon_path, const QString& text, const QString& object_name) {
    const AccentPalette accent = CurrentAccentPalette();

    QIcon icon;
    const QIcon source(icon_path);
    icon.addPixmap(TintPixmap(source.pixmap(16, 16), accent.text), QIcon::Normal, QIcon::Off);
    icon.addPixmap(TintPixmap(source.pixmap(16, 16), accent.accent), QIcon::Normal, QIcon::On);

    auto* button = new QPushButton(icon, text, this);
    button->setObjectName(object_name);
    button->setProperty("nav", true);
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);
    button->setIconSize(QSize(16, 16));

    const int index = nav_group_->buttons().size();
    nav_group_->addButton(button, index);
    nav_layout_->addWidget(button);

    connect(button, &QPushButton::clicked, this, [this, index]() { Q_EMIT NavigationChanged(index); });
}

void SideBar::SetCurrentIndex(int index) {
    if (QAbstractButton* button = nav_group_->button(index)) {
        button->setChecked(true);
    }
}

QWidget* SideBar::CreatePromoCard() {
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("sidebar-promo"));

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(6);

    auto* title = new QLabel(QStringLiteral("升级方案"), card);
    title->setObjectName(QStringLiteral("sidebar-promo-title"));
    auto* text = new QLabel(QStringLiteral("解锁全部公寓管理功能"), card);
    text->setObjectName(QStringLiteral("sidebar-promo-text"));
    text->setWordWrap(true);
    auto* button = new QPushButton(QStringLiteral("立即升级"), card);
    button->setObjectName(QStringLiteral("sidebar-promo-button"));
    button->setCursor(Qt::PointingHandCursor);

    layout->addWidget(title);
    layout->addWidget(text);
    layout->addSpacing(4);
    layout->addWidget(button);
    return card;
}
