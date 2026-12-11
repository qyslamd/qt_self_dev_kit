#include "about_page.h"

#include <QCoreApplication>
#include <QFrame>
#include <QIcon>
#include <QLabel>
#include <QVBoxLayout>

AboutPage::AboutPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("about-page"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);

    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("about-card"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(10);

    auto* icon = new QLabel(card);
    icon->setObjectName(QStringLiteral("about-icon"));
    icon->setFixedSize(48, 48);
    icon->setPixmap(QIcon(QStringLiteral(":/icons/app_icon.svg")).pixmap(48, 48));

    auto* title = new QLabel(QStringLiteral("关于"), card);
    title->setObjectName(QStringLiteral("about-title"));
    auto* name = new QLabel(QStringLiteral("qwidget_new_ui"), card);
    name->setObjectName(QStringLiteral("about-name"));
    auto* meta = new QLabel(QStringLiteral("版本 %1 · Qt %2")
                                .arg(QCoreApplication::applicationVersion(), QString::fromLatin1(QT_VERSION_STR)),
                            card);
    meta->setObjectName(QStringLiteral("about-text"));
    auto* desc = new QLabel(QStringLiteral("无边框窗口 + 主题化标签页骨架；UI 测试走内嵌 funq，不抢真实鼠标。"), card);
    desc->setObjectName(QStringLiteral("about-text"));
    desc->setWordWrap(true);

    layout->addWidget(icon);
    layout->addWidget(title);
    layout->addSpacing(6);
    layout->addWidget(name);
    layout->addWidget(meta);
    layout->addSpacing(6);
    layout->addWidget(desc);
    layout->addStretch(1);

    root->addWidget(card, 1);
}
