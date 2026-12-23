#include "shared/tour_theme_bridge.h"

#include "shared/theme_style.h"
#include "tour/tour_colors.h"
#include "tour/tour_style.h"

#include <QColor>

void InstallTourTheme() {
    TourStyle::setTokenReplacer(
        [](const QString& qss) { return theme_style::ApplyStyleTokens(qss, theme_style::CurrentThemePalette()); });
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
