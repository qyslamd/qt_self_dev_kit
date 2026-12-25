#include "ribbon_mainwindow_base.h"

#include "SARibbonBar.h"
#include "SARibbonTabBar.h"
#include "config/config_defs.h"
#include "config/config_manager.h"
#include "theme/theme_manager.h"
#include "theme/theme_style.h"
#include "widgets/tooltip_bubble.h"

#include <QCoreApplication>
#include <QFile>
#include <QMetaType>
#include <QShowEvent>
#include <QTimer>
#include <QTranslator>
#include <QWKWidgets/widgetwindowagent.h>

// SARibbon 的资源（图标与内建主题 QSS）编在静态库里，显式引用一次，
// 保证链接进 qt_self_dev_kit 后资源仍然被注册。
// Q_INIT_RESOURCE 展开出的 qInitResources_* 位于全局命名空间，不能放进匿名命名空间
static void EnsureRibbonResources() {
    Q_INIT_RESOURCE(SARibbonResource);
}

// 2.11.0 已在 SARibbonGlobal.h 中声明 SARibbonTheme 元类型，这里只负责注册

namespace {

void EnsureRibbonMetaTypes() {
    static const int registered = qRegisterMetaType<SARibbonTheme>("SARibbonTheme");
    Q_UNUSED(registered);
}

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
    EnsureRibbonMetaTypes();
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
        if (key == QLatin1String(kConfigWindowMaterial)) {
            QTimer::singleShot(0, this, &RibbonMainWindowBase::ApplyWindowMaterial);
        }
    });
    // 自绘提示气泡：拦下 QEvent::ToolTip，配置关掉就回退到 Qt 默认
    TooltipBubble::Install();

    // 全局主题与系统主题监听统一由 ThemeManager 负责；窗口只按最新 palette 刷新本地表现
    connect(&ThemeManager::Instance(), &ThemeManager::ThemeApplied, this,
            [this](const theme_style::ThemePalette&) { ApplyRibbonAppearance(); });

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
        // backdrop 属性刚更新，按最新属性重套一次全局样式，避免 [backdrop] 规则残留旧状态
        ThemeManager::Instance().Refresh();
    }
}

void RibbonMainWindowBase::ApplyRibbonAppearance() {
    EnsureRibbonResources();
    InstallRibbonTranslator();

    // 全局 palette / 字体 / 样式表由 ThemeManager 应用；这里只刷新本窗口功能区表现
#ifdef Q_OS_WIN
    // 窗口材质跟随应用内深浅主题，否则手动深色配系统浅色时云母会和内容撞色
    if (d_ptr->window_agent_ != nullptr && !d_ptr->backdrop_effect_.isEmpty()) {
        d_ptr->window_agent_->setWindowAttribute(QStringLiteral("dark-mode"), theme_style::IsDarkTheme());
    }
#endif
    const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
    const QString style_sheet = theme_style::ApplyStyleTokens(ReadRibbonStyleSheet(), palette);
    // 先用内置主题驱动 2.11.0 的结构化主题数据，再覆盖为项目展开后的 MD3 样式表
    setRibbonTheme(palette.dark ? SARibbonTheme::RibbonThemeDark : SARibbonTheme::RibbonThemeOffice2013);
    if (SARibbonBar* bar = ribbonBar()) {
        const QColor highlight = palette.md3.primary;
        bar->setContextCategoryColorList({ palette.md3.secondary_container });
        bar->setContextCategoryColorHighLight([highlight](const QColor&) { return highlight; });
        bar->setContextCategoryTitleTextColor(palette.md3.on_secondary_container);
        bar->setTabBarBaseLineColor(palette.md3.outline_variant);
        if (SARibbonTabBar* tab_bar = bar->ribbonTabBar()) {
            // 保持 2.5.7 的页签边距，不启用 2.11.0 的选中下划线指示器
            tab_bar->setTabMargin(QMargins(5, 0, 0, 0));
            tab_bar->setTabIndicatorStyle(SARibbonTabIndicator::None);
            tab_bar->setTabUnderlineColor(QColor());
        }
    }
    setRibbonThemeStyleSheet(style_sheet);
    update();
}
