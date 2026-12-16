#ifndef QWIDGET_NEW_UI_SHARED_TAB_PALETTE_H_
#define QWIDGET_NEW_UI_SHARED_TAB_PALETTE_H_

#include "shared/theme_style.h"

#include <QColor>
#include <cmath>

namespace tab_palette {

inline qreal RelativeLuminance(const QColor& color) {
    const auto channel = [](qreal value) {
        return value <= 0.03928 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * channel(color.redF()) + 0.7152 * channel(color.greenF()) + 0.0722 * channel(color.blueF());
}

inline qreal ContrastRatio(const QColor& a, const QColor& b) {
    const qreal lum_a = RelativeLuminance(a);
    const qreal lum_b = RelativeLuminance(b);
    const qreal hi = qMax(lum_a, lum_b);
    const qreal lo = qMin(lum_a, lum_b);
    return (hi + 0.05) / (lo + 0.05);
}

inline QColor Mix(const QColor& from, const QColor& to, qreal amount) {
    const qreal keep = 1.0 - qBound(0.0, amount, 1.0);
    return QColor::fromRgbF(from.redF() * keep + to.redF() * (1.0 - keep),
                            from.greenF() * keep + to.greenF() * (1.0 - keep),
                            from.blueF() * keep + to.blueF() * (1.0 - keep));
}

// 系统主题深色且标题栏不着色时，base 与 chrome 同为中性深灰；内容表面压暗一档，
// 选中标签才能同时贴合内容底并与 chrome 分开
inline QColor ContentSurface(const QColor& base, const QColor& chrome, bool dark) {
    if (dark && base == chrome) {
        return Mix(base, QColor(0, 0, 0), 0.5);
    }
    return base;
}

// 选中标签胶囊的底色：优先用内容表面色；与 chrome 对比不足时向文字色混合拉开轮廓
inline QColor SelectedFill(const theme_style::ThemePalette& theme) {
    constexpr qreal kSurfaceVisibleContrast = 1.1;
    constexpr qreal kSelectedTargetContrast = 1.5;
    constexpr int kBlendSteps = 20;

    const QColor surface = theme.surface.isValid() ? theme.surface : theme.chrome;
    if (ContrastRatio(surface, theme.chrome) >= kSurfaceVisibleContrast) {
        return surface;
    }
    const QColor ink = theme.ink.isValid() ? theme.ink : theme.chrome_text;
    if (!ink.isValid()) {
        return surface;
    }
    for (int step = 1; step <= kBlendSteps; ++step) {
        const QColor candidate = Mix(surface, ink, static_cast<qreal>(step) / kBlendSteps);
        if (ContrastRatio(candidate, theme.chrome) >= kSelectedTargetContrast) {
            return candidate;
        }
    }
    return ink;
}

}  // namespace tab_palette

#endif  // QWIDGET_NEW_UI_SHARED_TAB_PALETTE_H_
