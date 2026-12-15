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

QColor TextOn(const QColor& background) {
    const qreal luminance = RelativeLuminance(background);
    const qreal white_contrast = 1.05 / (luminance + 0.05);
    const qreal dark_contrast = (luminance + 0.05) / 0.05;
    return white_contrast >= dark_contrast ? QColor(0xFF, 0xFF, 0xFF) : QColor(0x1F, 0x29, 0x37);
}

bool PaletteIsDark(const QPalette& palette) {
    const QColor window = palette.color(QPalette::Window);
    return window.isValid() && RelativeLuminance(window) < 0.35;
}

QPalette AdaptSystemPaletteForDark(const QPalette& base) {
    if (PaletteIsDark(base)) {
        return base;
    }
    // Qt5 在 Windows 上系统 palette 不一定跟着深色模式走：只做中性深色适配，
    // 系统 Highlight/HighlightedText 由调用方按实际强调色写入
    QPalette result = base;
    result.setColor(QPalette::Window, QColor(0x1E, 0x1E, 0x1E));
    result.setColor(QPalette::WindowText, QColor(0xE6, 0xED, 0xF3));
    result.setColor(QPalette::Base, QColor(0x1E, 0x1E, 0x1E));
    result.setColor(QPalette::AlternateBase, QColor(0x25, 0x25, 0x26));
    result.setColor(QPalette::Text, QColor(0xC9, 0xD1, 0xD9));
    result.setColor(QPalette::Button, QColor(0x2D, 0x2D, 0x30));
    result.setColor(QPalette::ButtonText, QColor(0xC9, 0xD1, 0xD9));
    result.setColor(QPalette::Mid, QColor(0x3A, 0x3A, 0x3E));
    result.setColor(QPalette::ToolTipBase, QColor(0x25, 0x25, 0x26));
    result.setColor(QPalette::ToolTipText, QColor(0xC9, 0xD1, 0xD9));
    result.setColor(QPalette::PlaceholderText, QColor(0x8B, 0x94, 0x9E));
    return result;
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

QPalette PaletteFor(const Info& info) {
    QPalette result = BasePalette();
#ifdef Q_OS_WIN
    if (info.dark) {
        result = AdaptSystemPaletteForDark(result);
    }
#else
    Q_UNUSED(info);
#endif
    if (info.accent.isValid()) {
        result.setColor(QPalette::Highlight, info.accent);
        result.setColor(QPalette::HighlightedText, TextOn(info.accent));
    }
    return result;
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
