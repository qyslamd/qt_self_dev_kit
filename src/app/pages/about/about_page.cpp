#include "about_page.h"

#include "pages/about/about_banner.h"

#include <QCoreApplication>
#include <QFrame>
#include <QHBoxLayout>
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
    layout->setContentsMargins(24, 20, 24, 24);
    layout->setSpacing(14);

    // 字标就是这一页的标题，不再另写一行「关于」
    layout->addStretch(1);
    auto* banner = new AboutBanner(QStringLiteral("QWIDGET"), card);
    layout->addWidget(banner);

    auto* row = new QHBoxLayout();
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(12);

    auto* icon = new QLabel(card);
    icon->setObjectName(QStringLiteral("about-icon"));
    icon->setFixedSize(32, 32);
    icon->setPixmap(QIcon(QStringLiteral(":/icons/app_icon.svg")).pixmap(32, 32));

    auto* texts = new QVBoxLayout();
    texts->setContentsMargins(0, 0, 0, 0);
    texts->setSpacing(2);
    auto* name = new QLabel(QStringLiteral("qwidget_new_ui"), card);
    name->setObjectName(QStringLiteral("about-name"));
    auto* meta = new QLabel(QStringLiteral("版本 %1 · Qt %2")
                                .arg(QCoreApplication::applicationVersion(), QString::fromLatin1(QT_VERSION_STR)),
                            card);
    meta->setObjectName(QStringLiteral("about-text"));
    texts->addWidget(name);
    texts->addWidget(meta);

    row->addWidget(icon);
    row->addLayout(texts);
    row->addStretch(1);
    layout->addLayout(row);

    auto* desc = new QLabel(QStringLiteral("无边框窗口 + 主题化标签页骨架；UI 测试走内嵌 funq，不抢真实鼠标。"), card);
    desc->setObjectName(QStringLiteral("about-text"));
    desc->setWordWrap(true);
    layout->addWidget(desc);

    // 随包字体许可要求注明使用了对应字体
    auto* font_note = new QLabel(
        QStringLiteral("内置字体：MiSans（小米 MiSans 字体许可）、Inter（SIL OFL 1.1）、思源黑体 CN（SIL OFL 1.1）"),
        card);
    font_note->setObjectName(QStringLiteral("about-text"));
    font_note->setWordWrap(true);
    layout->addWidget(font_note);

    layout->addStretch(1);
    root->addWidget(card, 1);
}
