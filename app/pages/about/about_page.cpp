#include "about_page.h"

#include "pages/about/about_banner.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QStandardPaths>
#include <QSysInfo>
#include <QVBoxLayout>

#ifndef APP_GIT_HASH
#define APP_GIT_HASH ""
#endif

namespace {

QString CompilerText() {
#if defined(_MSC_VER)
    return QStringLiteral("MSVC %1").arg(_MSC_VER);
#elif defined(__clang__)
    return QStringLiteral("Clang %1.%2").arg(__clang_major__).arg(__clang_minor__);
#elif defined(__GNUC__)
    return QStringLiteral("GCC %1.%2").arg(__GNUC__).arg(__GNUC_MINOR__);
#else
    return QStringLiteral("未知");
#endif
}

QString BuildTimeText() {
    return QString::fromLatin1(__DATE__ " " __TIME__);
}

QString VersionText() {
    return QStringLiteral("V%1").arg(QCoreApplication::applicationVersion());
}

QString GitCommitText() {
    const QString hash = QString::fromLatin1(APP_GIT_HASH).trimmed();
    return hash.isEmpty() ? QStringLiteral("未知") : hash;
}

QString NonEmptyOrUnknown(const QString& value) {
    return value.isEmpty() ? QStringLiteral("未知") : value;
}

QString CommandLineText() {
    const QStringList arguments = QCoreApplication::arguments();
    QStringList parts;
    parts.reserve(arguments.size());
    for (const QString& argument : arguments) {
        if (argument.contains(QLatin1Char(' '))) {
            parts << QStringLiteral("\"%1\"").arg(argument);
        } else {
            parts << argument;
        }
    }
    return parts.join(QLatin1Char(' '));
}

}  // namespace

AboutPage::AboutPage(QWidget* parent) : QWidget(parent) {
    InitUi();
}

void AboutPage::InitUi() {
    setObjectName(QStringLiteral("about-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(16);

    root->addWidget(new AboutBanner(QStringLiteral("QWIDGET"), this));
    root->addWidget(CreateHeader());

    auto* info_title = new QLabel(QStringLiteral("系统信息"), this);
    info_title->setObjectName(QStringLiteral("about-section-title"));
    root->addWidget(info_title);
    root->addWidget(CreateInfoCard());

    auto* cli_title = new QLabel(QStringLiteral("本次运行的命令行"), this);
    cli_title->setObjectName(QStringLiteral("about-section-title"));
    root->addWidget(cli_title);
    root->addWidget(CreateCommandLineCard());

    // 随包字体许可要求注明使用了对应字体
    auto* font_note = new QLabel(
        QStringLiteral("内置字体：MiSans（小米 MiSans 字体许可）、Inter（SIL OFL 1.1）、思源黑体 CN（SIL OFL 1.1）"),
        this);
    font_note->setObjectName(QStringLiteral("about-font-note"));
    font_note->setWordWrap(true);
    root->addWidget(font_note);

    root->addStretch(1);
}

QWidget* AboutPage::CreateHeader() {
    auto* header = new QWidget(this);
    header->setObjectName(QStringLiteral("about-header"));
    auto* row = new QHBoxLayout(header);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(18);

    auto* icon = new QLabel(header);
    icon->setObjectName(QStringLiteral("about-icon"));
    icon->setPixmap(QIcon(QStringLiteral(":/icons/app_icon.svg")).pixmap(72, 72));
    icon->setFixedSize(72, 72);
    icon->setAlignment(Qt::AlignCenter);
    row->addWidget(icon, 0, Qt::AlignTop);

    auto* text = new QVBoxLayout();
    text->setContentsMargins(0, 0, 0, 0);
    text->setSpacing(4);

    auto* name = new QLabel(QCoreApplication::applicationName(), header);
    name->setObjectName(QStringLiteral("about-name"));
    text->addWidget(name);

    auto* version_row = new QHBoxLayout();
    version_row->setContentsMargins(0, 0, 0, 0);
    version_row->setSpacing(10);
    auto* version = new QLabel(QStringLiteral("版本 %1 · 构建 %2").arg(VersionText(), BuildTimeText()), header);
    version->setObjectName(QStringLiteral("about-version"));
    version_row->addWidget(version);
    auto* badge = new QLabel(QStringLiteral("正式版"), header);
    badge->setObjectName(QStringLiteral("about-badge"));
    version_row->addWidget(badge);
    version_row->addStretch(1);
    text->addLayout(version_row);

    auto* desc = new QLabel(QStringLiteral("qwidget_new_ui 桌面应用与控件实验室。Qt5 + CMake + QWindowKit，"
                                           "提供无边框主题窗口、控件展示、应用内文档与内嵌 funq UI 测试。"),
                            header);
    desc->setObjectName(QStringLiteral("about-description"));
    desc->setWordWrap(true);
    text->addWidget(desc);

    row->addLayout(text, 1);
    return header;
}

QWidget* AboutPage::CreateInfoCard() {
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("about-info-card"));
    auto* grid = new QGridLayout(card);
    grid->setContentsMargins(20, 16, 20, 16);
    grid->setHorizontalSpacing(24);
    grid->setVerticalSpacing(10);

    auto add_row = [&](int row, const QString& key, const QString& value) {
        auto* key_label = new QLabel(key, card);
        key_label->setObjectName(QStringLiteral("about-info-key"));
        key_label->setMinimumWidth(110);
        auto* value_label = new QLabel(value, card);
        value_label->setObjectName(QStringLiteral("about-info-value"));
        value_label->setWordWrap(true);
        value_label->setTextInteractionFlags(Qt::TextSelectableByMouse);
        grid->addWidget(key_label, row, 0, Qt::AlignTop);
        grid->addWidget(value_label, row, 1);
    };

    int row = 0;
    add_row(row++, QStringLiteral("应用程序"), QFileInfo(QCoreApplication::applicationFilePath()).fileName());
    add_row(row++, QStringLiteral("版本号"), VersionText());
    add_row(row++, QStringLiteral("Git 提交"), GitCommitText());
    add_row(row++, QStringLiteral("构建时间"), BuildTimeText());
    add_row(row++, QStringLiteral("Qt 版本"),
            QStringLiteral("%1（%2）").arg(QString::fromLatin1(qVersion()), QSysInfo::buildCpuArchitecture()));
    add_row(row++, QStringLiteral("编译器"), CompilerText());
    add_row(row++, QStringLiteral("操作系统"), QSysInfo::prettyProductName());
    add_row(row++, QStringLiteral("架构"), QSysInfo::buildCpuArchitecture());
    add_row(row++, QStringLiteral("安装目录"), QCoreApplication::applicationDirPath());
    add_row(row++, QStringLiteral("用户数据"),
            NonEmptyOrUnknown(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)));

    grid->setColumnStretch(1, 1);
    return card;
}

QWidget* AboutPage::CreateCommandLineCard() {
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("about-command-card"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(8);

    auto* text = new QLabel(CommandLineText(), card);
    text->setObjectName(QStringLiteral("about-command-line"));
    text->setTextFormat(Qt::PlainText);
    text->setTextInteractionFlags(Qt::TextSelectableByMouse);
    text->setWordWrap(true);
    text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    layout->addWidget(text);
    return card;
}
