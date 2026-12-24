#include "theme/theme_manager.h"

#include "config/config_defs.h"
#include "config/config_manager.h"
#include "theme/system_theme.h"

#include <QApplication>
#include <QTimer>

namespace {

bool IsThemeConfigKey(const QString& key) {
    return key == QLatin1String(kConfigAppearanceTheme) || key == QLatin1String(kConfigAppearanceAccent) ||
           key == QLatin1String(kConfigUiFont) || key == QLatin1String(kConfigWindowMaterial);
}

}  // namespace

ThemeManager& ThemeManager::Instance() {
    static ThemeManager* instance = nullptr;
    if (instance == nullptr) {
        instance = new ThemeManager(QCoreApplication::instance());
    }
    return *instance;
}

ThemeManager::ThemeManager(QObject* parent) : QObject(parent), palette_(theme_style::CurrentThemePalette()) {}

ThemeManager::~ThemeManager() = default;

void ThemeManager::Install() {
    if (installed_) {
        return;
    }
    installed_ = true;
    theme_style::EnsureStyleResources();
    connect(&ConfigManager::instance(), &ConfigManager::configChanged, this, &ThemeManager::OnConfigChanged);
    connect(&system_theme::Watcher::Instance(), &system_theme::Watcher::SystemInfoChanged, this,
            &ThemeManager::OnSystemInfoChanged);
    ApplyNow();
}

void ThemeManager::Refresh() {
    if (!installed_ || refresh_pending_) {
        return;
    }
    refresh_pending_ = true;
    QTimer::singleShot(0, this, [this]() {
        refresh_pending_ = false;
        if (installed_) {
            ApplyNow();
        }
    });
}

const theme_style::ThemePalette& ThemeManager::Palette() const {
    return palette_;
}

void ThemeManager::ApplyNow() {
    if (qApp == nullptr) {
        return;
    }
    // 窗口材质令牌只跟随应用级配置的请求值，窗口实际回退状态不写回全局样式
    const QString material = ConfigManager::instance().get<QString>(QString::fromLatin1(kConfigWindowMaterial),
                                                                    QString::fromLatin1(kConfigWindowMaterialDefault));
    theme_style::ApplyStyleSheet(*qApp, theme_style::ResolveThemeSetting(), QString(), theme_style::ResolveAccentHex(),
                                 material);
    palette_ = theme_style::CurrentThemePalette();
    Q_EMIT ThemeApplied(palette_);
}

void ThemeManager::OnConfigChanged(const QString& key) {
    if (IsThemeConfigKey(key)) {
        Refresh();
    }
}

void ThemeManager::OnSystemInfoChanged() {
    if (theme_style::ResolveThemeSetting() != QLatin1String(kAppearanceThemeSystem)) {
        return;
    }
    Refresh();
}
