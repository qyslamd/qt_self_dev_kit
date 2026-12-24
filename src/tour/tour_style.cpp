#include "tour_style.h"

#include "theme/theme_style.h"

#include <QApplication>
#include <QColor>
#include <QFile>
#include <QString>

namespace {

const char kStyleSheetPath[] = ":/styles/tour_default.qss";

TourColorProvider& ColorProvider() {
    static TourColorProvider provider;
    return provider;
}

QString ReadStyleSheetText() {
    QFile file(QString::fromLatin1(kStyleSheetPath));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

}  // namespace

void SetTourColorProvider(TourColorProvider provider) {
    ColorProvider() = std::move(provider);
}

QColor TourMaskColor() {
    if (ColorProvider()) {
        return ColorProvider()(TourColorRole::kMask);
    }
    return QColor(0, 0, 0, 128);
}

QColor TourBubbleColor() {
    if (ColorProvider()) {
        return ColorProvider()(TourColorRole::kBubble);
    }
    QColor color(0xF0, 0xF0, 0xF0);
    color.setAlpha(245);
    return color;
}

QColor TourAccentColor() {
    if (ColorProvider()) {
        return ColorProvider()(TourColorRole::kAccent);
    }
    const QColor configured(qApp != nullptr ? qApp->property("accentColor").toString() : QString());
    return configured.isValid() ? configured : QColor("#007ACC");
}

QString TourStyle::styleSheet() {
    // 样式模板已并入 core.qrc；确保核心资源已注册（确保链入并最先加载）
    theme_style::EnsureStyleResources();
    return ReadStyleSheetText();
}

void InstallTourTheme() {
    theme_style::RegisterStyleSheetProvider([]() { return TourStyle::styleSheet(); });
    SetTourColorProvider([](TourColorRole role) {
        const theme_style::ThemePalette palette = theme_style::CurrentThemePalette();
        switch (role) {
        case TourColorRole::kMask: {
            QColor mask(0, 0, 0);
            mask.setAlpha(palette.dark ? 160 : 128);
            return mask;
        }
        case TourColorRole::kBubble: {
            QColor bubble(palette.md3.surface_container_low);
            bubble.setAlpha(245);
            return bubble;
        }
        case TourColorRole::kAccent:
            return palette.md3.primary;
        }
        return QColor();
    });
}
