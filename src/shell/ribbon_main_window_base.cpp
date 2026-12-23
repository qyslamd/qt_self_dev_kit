#include "ribbon_main_window_base.h"

#include "SARibbonBar.h"
#include "SARibbonTabBar.h"
#include "config/config_defs.h"
#include "config/config_manager.h"
#include "theme/system_theme.h"
#include "theme/theme_style.h"

#include <QAbstractButton>
#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QIcon>
#include <QSize>
#include <QTimer>
#include <QTranslator>

// SARibbon 的资源（图标与内建主题 QSS）编在静态库里，显式引用一次，
// 保证链接进 qt_self_dev_kit 后资源仍然被注册。
// Q_INIT_RESOURCE 展开出的 qInitResources_* 位于全局命名空间，不能放进匿名命名空间
static void EnsureRibbonResources() {
    Q_INIT_RESOURCE(SARibbonResource);
}

namespace {

void InstallRibbonTranslator() {
    static QTranslator* translator = nullptr;
    if (translator != nullptr || QCoreApplication::instance() == nullptr) {
        return;
    }
    translator = new QTranslator(QCoreApplication::instance());
    if (translator->load(QStringLiteral(":/translations/SARibbon_zh_CN.qm"))) {
        QCoreApplication::instance()->installTranslator(translator);
    }
}

QString ReadRibbonStyleSheet() {
    QFile file(QStringLiteral(":/styles/ribbon.qss"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

}  // namespace

class RibbonMainWindowBasePrivate {};

RibbonMainWindowBase::RibbonMainWindowBase(QWidget* parent, SARibbonMainWindowStyles style, Qt::WindowFlags flags)
    : SARibbonMainWindow(parent, style, flags), d_ptr(new RibbonMainWindowBasePrivate) {
    setObjectName(QStringLiteral("ribbon-main-window"));
    EnsureRibbonResources();
    InstallRibbonTranslator();

    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        if (key == QLatin1String(kConfigAppearanceTheme) || key == QLatin1String(kConfigAppearanceAccent) ||
            key == QLatin1String(kConfigUiFont)) {
            QTimer::singleShot(0, this, &RibbonMainWindowBase::ApplyRibbonAppearance);
        }
    });
    connect(&system_theme::Watcher::Instance(), &system_theme::Watcher::SystemInfoChanged, this, [this]() {
        if (theme_style::ResolveThemeSetting() != QLatin1String(kAppearanceThemeSystem)) {
            return;
        }
        QTimer::singleShot(0, this, &RibbonMainWindowBase::ApplyRibbonAppearance);
    });

    ApplyRibbonAppearance();
}

RibbonMainWindowBase::~RibbonMainWindowBase() = default;

void RibbonMainWindowBase::ApplyRibbonAppearance() {
    EnsureRibbonResources();
    InstallRibbonTranslator();

    // 应用级样式表先套，随后窗口级功能区样式表覆盖；不依赖 qApp->setStyleSheet
    // 与控件级样式表的偶然加载顺序
    theme_style::ApplyStyleSheet(*qApp, theme_style::ResolveThemeSetting(), QString(), theme_style::ResolveAccentHex());
    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    const QString ribbon_qss = theme_style::ApplyStyleTokens(ReadRibbonStyleSheet(), palette);

    auto* bar = ribbonBar();
    if (bar != nullptr) {
        bar->setAttribute(Qt::WA_StyledBackground, true);
        setRibbonThemeStyleSheet(ribbon_qss);
        setRibbonTheme(palette.dark ? SARibbonTheme::RibbonThemeDark : SARibbonTheme::RibbonThemeOffice2013);
        bar->setStyleSheet(ribbon_qss);

        // 代码绘制的颜色也接到 ThemePalette，避免内建主题色残留
        bar->setContextCategoryColorList({palette.md3.secondary_container});
        const QColor context_highlight = palette.md3.primary;
        bar->setContextCategoryColorHighLight([context_highlight](const QColor&) { return context_highlight; });
        bar->setContextCategoryTitleTextColor(palette.md3.on_secondary_container);
        bar->setTabBarBaseLineColor(palette.md3.outline_variant);
    } else {
        setRibbonThemeStyleSheet(ribbon_qss);
        setRibbonTheme(palette.dark ? SARibbonTheme::RibbonThemeDark : SARibbonTheme::RibbonThemeOffice2013);
    }

    // 系统按钮条是独立子窗口，单独套一份相同的功能区样式
    if (QWidget* system_bar = findChild<QWidget*>(QStringLiteral("objSARibbonSystemButtonBar"))) {
        system_bar->setStyleSheet(ribbon_qss);
    }

    // 关闭键常态/悬停图标：浅色主题深叉，深色主题白叉；悬停始终白叉（红底）
    if (auto* close_button = findChild<QAbstractButton*>(QStringLiteral("SACloseWindowButton"))) {
        const QString normal_path = palette.dark ? QStringLiteral(":/SARibbon/image/resource/Titlebar_Close_Hover.svg")
                                                 : QStringLiteral(":/SARibbon/image/resource/Titlebar_Close.svg");
        const QString hover_path = QStringLiteral(":/SARibbon/image/resource/Titlebar_Close_Hover.svg");
        close_button->setIcon(QIcon(normal_path));
        close_button->setIconSize(QSize(16, 16));
        close_button->setProperty("normalIconPath", normal_path);
        close_button->setProperty("hoverIconPath", hover_path);
    }
    update();
}
