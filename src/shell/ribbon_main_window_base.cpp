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
#include <QShowEvent>
#include <QSize>
#include <QTimer>
#include <QTranslator>
#include <QWKWidgets/widgetwindowagent.h>

// SARibbon 的资源（图标与内建主题 QSS）编在静态库里，显式引用一次，
// 保证链接进 qt_self_dev_kit 后资源仍然被注册。
// Q_INIT_RESOURCE 展开出的 qInitResources_* 位于全局命名空间，不能放进匿名命名空间
static void EnsureRibbonResources() {
    Q_INIT_RESOURCE(SARibbonResource);
}

namespace {

QString NormalizeWindowMaterial(const QString& value) {
    const QString normalized = value.trimmed().toLower();
    if (normalized == QLatin1String(kAppearanceWindowMaterialMica)) {
        return QString::fromLatin1(kAppearanceWindowMaterialMica);
    }
    if (normalized == QLatin1String(kAppearanceWindowMaterialAcrylic)) {
        return QString::fromLatin1(kAppearanceWindowMaterialAcrylic);
    }
    return QString::fromLatin1(kAppearanceWindowMaterialOff);
}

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

class RibbonMainWindowBasePrivate {
public:
    QWK::WidgetWindowAgent* window_agent_ = nullptr;
    QString window_material_ = QString::fromLatin1(kAppearanceWindowMaterialOff);
    // 上一次实际生效的材质档位：mica/acrylic 切换时 backdrop 仍为真也要重套样式
    QString applied_material_ = QString::fromLatin1(kAppearanceWindowMaterialOff);
    bool backdrop_active_ = false;
    QString backdrop_effect_;
};

RibbonMainWindowBase::RibbonMainWindowBase(QWidget* parent, SARibbonMainWindowStyles style, Qt::WindowFlags flags)
    : SARibbonMainWindow(parent, style, flags), d_ptr(new RibbonMainWindowBasePrivate) {
    setObjectName(QStringLiteral("ribbon-main-window"));
    EnsureRibbonResources();
    InstallRibbonTranslator();
#if SARIBBON_USE_3RDPARTY_FRAMELESSHELPER
    // Qt < 5.14 时 SARibbon 会关闭 frameless，此时没有可复用的 QWK 代理
    d_ptr->window_agent_ = framelessWindowAgent();
#endif
    d_ptr->window_material_ = NormalizeWindowMaterial(ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigWindowMaterial), QString::fromLatin1(kConfigWindowMaterialDefault)));
    // 面板在 QSS 里是圆角卡片，留出 6px 间隔才看得出一张张卡片
    if (auto* bar = ribbonBar()) {
        bar->setPanelSpacing(6);
    }

    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        if (key == QLatin1String(kConfigAppearanceTheme) || key == QLatin1String(kConfigAppearanceAccent) ||
            key == QLatin1String(kConfigUiFont)) {
            QTimer::singleShot(0, this, &RibbonMainWindowBase::ApplyRibbonAppearance);
        }
    });
    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, [this](const QString& key) {
        if (key == QLatin1String(kConfigWindowMaterial)) {
            QTimer::singleShot(0, this, &RibbonMainWindowBase::ApplyWindowMaterial);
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

QString RibbonMainWindowBase::WindowMaterial() const {
    return d_ptr->window_material_;
}

bool RibbonMainWindowBase::BackdropActive() const {
    return d_ptr->backdrop_active_;
}

QString RibbonMainWindowBase::BackdropEffect() const {
    return d_ptr->backdrop_effect_;
}

void RibbonMainWindowBase::showEvent(QShowEvent* event) {
    SARibbonMainWindow::showEvent(event);
    ApplyWindowMaterial();
}

void RibbonMainWindowBase::ApplyWindowMaterial() {
    d_ptr->window_material_ = NormalizeWindowMaterial(ConfigManager::instance().get<QString>(
        QString::fromLatin1(kConfigWindowMaterial), QString::fromLatin1(kConfigWindowMaterialDefault)));
    bool changed = false;
#ifdef Q_OS_WIN
    const bool native_ready = d_ptr->window_agent_ != nullptr && isVisible();
    if (!native_ready) {
        return;
    }
    d_ptr->window_agent_->setWindowAttribute(QStringLiteral("dark-mode"), theme_style::IsDarkTheme());
    QString desired;
    if (d_ptr->window_material_ == QLatin1String(kAppearanceWindowMaterialMica)) {
        desired = QStringLiteral("mica");
    } else if (d_ptr->window_material_ == QLatin1String(kAppearanceWindowMaterialAcrylic)) {
        desired = QStringLiteral("acrylic-material");
    }
    if (desired != d_ptr->backdrop_effect_) {
        // 先撤掉当前材质再套新的，避免多个 backdrop 属性叠加
        if (!d_ptr->backdrop_effect_.isEmpty()) {
            d_ptr->window_agent_->setWindowAttribute(d_ptr->backdrop_effect_, false);
            d_ptr->backdrop_effect_.clear();
        }
        if (!desired.isEmpty()) {
            if (d_ptr->window_agent_->setWindowAttribute(desired, true)) {
                d_ptr->backdrop_effect_ = desired;
            } else if (d_ptr->window_agent_->setWindowAttribute(QStringLiteral("dwm-blur"), true)) {
                // Win10 或系统不支持请求材质时退回旧式模糊背景
                d_ptr->backdrop_effect_ = QStringLiteral("dwm-blur");
            }
        }
    }
    const bool active = !d_ptr->backdrop_effect_.isEmpty();
    const QString effective_material = active ? (d_ptr->backdrop_effect_ == QStringLiteral("mica")
                                                     ? QString::fromLatin1(kAppearanceWindowMaterialMica)
                                                     : QString::fromLatin1(kAppearanceWindowMaterialAcrylic))
                                              : QString::fromLatin1(kAppearanceWindowMaterialOff);
    changed = active != d_ptr->backdrop_active_ || effective_material != d_ptr->applied_material_;
    d_ptr->applied_material_ = effective_material;
    d_ptr->backdrop_active_ = active;
#else
    d_ptr->backdrop_effect_.clear();
    changed = d_ptr->backdrop_active_ || d_ptr->applied_material_ != QString::fromLatin1(kAppearanceWindowMaterialOff);
    d_ptr->applied_material_ = QString::fromLatin1(kAppearanceWindowMaterialOff);
    d_ptr->backdrop_active_ = false;
#endif
    if (changed) {
        setProperty("backdrop", d_ptr->backdrop_active_);
        ApplyRibbonAppearance();
    }
}

void RibbonMainWindowBase::ApplyRibbonAppearance() {
    EnsureRibbonResources();
    InstallRibbonTranslator();

    // 样式层的材质档位按实际生效的效果走：mica 用云母透明度，
    // acrylic-material 与 Win10 退回的 dwm-blur 都用更实的亚克力透明度
    QString material = QString::fromLatin1(kAppearanceWindowMaterialOff);
    if (d_ptr->backdrop_active_) {
        material = d_ptr->backdrop_effect_ == QStringLiteral("mica")
                       ? QString::fromLatin1(kAppearanceWindowMaterialMica)
                       : QString::fromLatin1(kAppearanceWindowMaterialAcrylic);
    }
    // 应用级样式表先套，随后窗口级功能区样式表覆盖；不依赖 qApp->setStyleSheet
    // 与控件级样式表的偶然加载顺序
    theme_style::ApplyStyleSheet(*qApp, theme_style::ResolveThemeSetting(), QString(), theme_style::ResolveAccentHex(),
                                 material);
#ifdef Q_OS_WIN
    // 窗口材质跟随应用内深浅主题，否则手动深色配系统浅色时云母会和内容撞色
    if (d_ptr->window_agent_ != nullptr && !d_ptr->backdrop_effect_.isEmpty()) {
        d_ptr->window_agent_->setWindowAttribute(QStringLiteral("dark-mode"), theme_style::IsDarkTheme());
    }
#endif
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
