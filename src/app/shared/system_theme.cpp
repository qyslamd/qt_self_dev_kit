#include "shared/system_theme.h"

#include <QApplication>
#include <QEvent>
#include <QGuiApplication>
#include <QWKCore/styleagent.h>
#include <cmath>

namespace system_theme {

namespace {

QPalette& BasePaletteStorage() {
    static QPalette palette;
    return palette;
}

bool& BasePaletteCaptured() {
    static bool captured = false;
    return captured;
}

qreal RelativeLuminance(const QColor& color) {
    const auto channel = [](qreal value) {
        return value <= 0.03928 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * channel(color.redF()) + 0.7152 * channel(color.greenF()) + 0.0722 * channel(color.blueF());
}

bool PaletteIsDark(const QPalette& palette) {
    const QColor window = palette.color(QPalette::Window);
    return window.isValid() && RelativeLuminance(window) < 0.35;
}

bool SameInfo(const Info& a, const Info& b) {
    return a.dark == b.dark && a.window_frame_colorized == b.window_frame_colorized &&
           a.accent.rgba() == b.accent.rgba();
}

}  // namespace

void CaptureBasePalette(QApplication& app) {
    if (!BasePaletteCaptured()) {
        BasePaletteStorage() = app.palette();
        BasePaletteCaptured() = true;
    }
    Watcher::Instance();
}

const QPalette& BasePalette() {
    if (!BasePaletteCaptured() && qApp != nullptr) {
        BasePaletteStorage() = qApp->palette();
        BasePaletteCaptured() = true;
    }
    return BasePaletteStorage();
}

Info Watcher::ReadCurrent() const {
    Info info;
    const QPalette base = BasePalette();
    const QColor fallback_highlight = base.color(QPalette::Highlight);
#ifdef Q_OS_WIN
    if (agent_ != nullptr) {
        auto* agent = static_cast<QWK::StyleAgent*>(agent_);
        const QWK::StyleAgent::SystemTheme theme = agent->systemTheme();
        if (theme == QWK::StyleAgent::Dark) {
            info.dark = true;
        } else if (theme == QWK::StyleAgent::Light) {
            info.dark = false;
        } else {
            info.dark = PaletteIsDark(base);
        }
        info.accent = agent->systemAccentColor();
        info.window_frame_colorized = agent->isWindowFrameColorized();
    } else {
        info.dark = PaletteIsDark(base);
    }
#else
    info.dark = PaletteIsDark(base);
    info.accent = fallback_highlight;
    info.window_frame_colorized = false;
#endif
    if (!info.accent.isValid()) {
        info.accent = fallback_highlight.isValid() ? fallback_highlight : QColor(0x0F, 0x76, 0x6E);
    }
    return info;
}

Info CurrentInfo() {
    if (qApp == nullptr) {
        return Info{};
    }
    return Watcher::Instance().ReadCurrent();
}

Watcher::Watcher(QObject* parent) : QObject(parent) {
    agent_ = new QWK::StyleAgent(this);
    auto* agent = static_cast<QWK::StyleAgent*>(agent_);
    connect(agent, &QWK::StyleAgent::systemThemeChanged, this, &Watcher::OnPlatformChanged);
    connect(agent, &QWK::StyleAgent::systemAccentColorChanged, this, &Watcher::OnPlatformChanged);
    connect(agent, &QWK::StyleAgent::systemWindowFrameColorizedChanged, this, &Watcher::OnPlatformChanged);
#ifndef Q_OS_WIN
    if (qApp != nullptr) {
        qApp->installEventFilter(this);
    }
#endif
}

Watcher& Watcher::Instance() {
    static Watcher* instance = nullptr;
    if (instance == nullptr) {
        instance = new Watcher(qApp);
    }
    return *instance;
}

void Watcher::SetApplyingStyleSheet(bool applying) {
    applying_style_sheet_ = applying;
}

void SetApplyingStyleSheet(bool applying) {
    Watcher::Instance().SetApplyingStyleSheet(applying);
}

bool Watcher::eventFilter(QObject* watched, QEvent* event) {
    Q_UNUSED(watched);
#ifndef Q_OS_WIN
    if (!applying_style_sheet_ && qApp != nullptr &&
        qApp->property("themeSource").toString() == QLatin1String("system") &&
        (event->type() == QEvent::ApplicationPaletteChange || event->type() == QEvent::ThemeChange ||
         event->type() == QEvent::PaletteChange)) {
        // Linux 等平台没有 DWM 式通知：平台主题变化会更新应用 palette，
        // 这里把它作为新的系统基色并通知刷新
        BasePaletteStorage() = qApp->palette();
        BasePaletteCaptured() = true;
        OnPlatformChanged();
    }
#else
    Q_UNUSED(event);
#endif
    return QObject::eventFilter(watched, event);
}

void Watcher::OnPlatformChanged() {
    if (qApp == nullptr || qApp->property("themeSource").toString() != QLatin1String("system")) {
        return;
    }
    const Info now = ReadCurrent();
    if (has_last_ && SameInfo(now, last_info_)) {
        return;
    }
    last_info_ = now;
    has_last_ = true;
    emit SystemInfoChanged();
}

}  // namespace system_theme
