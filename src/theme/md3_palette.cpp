#include "theme/md3_palette.h"

#include "theme/theme_style.h"

#include "cpp/cam/hct.h"
#include "cpp/palettes/tones.h"
#include "cpp/scheme/scheme_fidelity.h"

#include <QColor>

namespace theme_style {

namespace {

using material_color_utilities::Argb;
using material_color_utilities::Hct;
using material_color_utilities::SchemeFidelity;
using material_color_utilities::TonalPalette;

constexpr const char* kDefaultAccent = "#0078D4";

Argb ToOpaqueArgb(const QColor& color) {
    return 0xFF000000u | static_cast<Argb>(color.rgb() & 0x00FFFFFFu);
}

QColor FromArgb(Argb argb) {
    return QColor::fromRgba(argb);
}

QColor Blend(const QColor& base, const QColor& overlay, qreal amount) {
    const qreal overlay_amount = qBound(0.0, amount, 1.0);
    const qreal base_amount = 1.0 - overlay_amount;
    return QColor::fromRgbF(base.redF() * base_amount + overlay.redF() * overlay_amount,
                            base.greenF() * base_amount + overlay.greenF() * overlay_amount,
                            base.blueF() * base_amount + overlay.blueF() * overlay_amount);
}

QColor Tone(const TonalPalette& palette, double tone) {
    return FromArgb(palette.get(tone));
}

void FillExtendedRole(const QColor& source, bool dark, QColor* color, QColor* on_color, QColor* container,
                      QColor* on_container) {
    const Hct hct(ToOpaqueArgb(source));
    const TonalPalette palette(hct.get_hue(), hct.get_chroma());
    *color = Tone(palette, dark ? 80.0 : 40.0);
    *on_color = Tone(palette, dark ? 20.0 : 100.0);
    *container = Tone(palette, dark ? 30.0 : 90.0);
    *on_container = Tone(palette, dark ? 90.0 : 10.0);
}

void FillStateRoles(Md3Palette* palette) {
    palette->primary_hover = Blend(palette->primary, palette->on_primary, design_tokens::kStateLayerHover);
    palette->primary_pressed = Blend(palette->primary, palette->on_primary, design_tokens::kStateLayerPressed);
    palette->error_hover = Blend(palette->error, palette->on_error, design_tokens::kStateLayerHover);
    palette->error_pressed = Blend(palette->error, palette->on_error, design_tokens::kStateLayerPressed);
    palette->secondary_container_hover =
        Blend(palette->secondary_container, palette->on_secondary_container, design_tokens::kStateLayerHover);
    palette->secondary_container_pressed =
        Blend(palette->secondary_container, palette->on_secondary_container, design_tokens::kStateLayerPressed);
    palette->surface_hover = Blend(palette->surface, palette->on_surface, design_tokens::kStateLayerHover);
    palette->surface_pressed = Blend(palette->surface, palette->on_surface, design_tokens::kStateLayerPressed);
    palette->surface_container_hover =
        Blend(palette->surface_container, palette->on_surface, design_tokens::kStateLayerHover);
    palette->surface_container_pressed =
        Blend(palette->surface_container, palette->on_surface, design_tokens::kStateLayerPressed);
    palette->surface_container_high_hover =
        Blend(palette->surface_container_high, palette->on_surface, design_tokens::kStateLayerHover);
    palette->surface_container_high_pressed =
        Blend(palette->surface_container_high, palette->on_surface, design_tokens::kStateLayerPressed);
    palette->surface_bright_hover = Blend(palette->surface_bright, palette->on_surface, design_tokens::kStateLayerHover);
    palette->surface_bright_pressed =
        Blend(palette->surface_bright, palette->on_surface, design_tokens::kStateLayerPressed);
    palette->disabled_container =
        Blend(palette->surface, palette->on_surface, design_tokens::kDisabledContainerOpacity);
    palette->disabled_content = Blend(palette->surface, palette->on_surface, design_tokens::kDisabledContentOpacity);
}

}  // namespace

Md3Palette ResolveMd3Palette(const QString& accent_hex, bool dark, double contrast_level) {
    QColor source_color(accent_hex);
    if (!source_color.isValid()) {
        source_color = QColor(QString::fromLatin1(kDefaultAccent));
    }

    // Fidelity 仍是标准 MD3 scheme，但比 TonalSpot 更保留用户选的 source color：
    // 桌面主题里强调色是用户显式挑选的，不应被固定 chroma 明显压灰。
    const Hct source_hct(ToOpaqueArgb(source_color));
    const SchemeFidelity scheme(source_hct, dark, contrast_level);
    const SchemeFidelity dark_scheme(source_hct, true, contrast_level);

    Md3Palette palette;
    palette.dark = dark;

    palette.primary = FromArgb(scheme.GetPrimary());
    palette.on_primary = FromArgb(scheme.GetOnPrimary());
    palette.primary_container = FromArgb(scheme.GetPrimaryContainer());
    palette.on_primary_container = FromArgb(scheme.GetOnPrimaryContainer());
    palette.inverse_primary = FromArgb(scheme.GetInversePrimary());
    palette.primary_fixed = FromArgb(scheme.GetPrimaryFixed());
    palette.primary_fixed_dim = FromArgb(scheme.GetPrimaryFixedDim());
    palette.on_primary_fixed = FromArgb(scheme.GetOnPrimaryFixed());
    palette.on_primary_fixed_variant = FromArgb(scheme.GetOnPrimaryFixedVariant());

    palette.secondary = FromArgb(scheme.GetSecondary());
    palette.on_secondary = FromArgb(scheme.GetOnSecondary());
    palette.secondary_container = FromArgb(scheme.GetSecondaryContainer());
    palette.on_secondary_container = FromArgb(scheme.GetOnSecondaryContainer());
    palette.secondary_fixed = FromArgb(scheme.GetSecondaryFixed());
    palette.secondary_fixed_dim = FromArgb(scheme.GetSecondaryFixedDim());
    palette.on_secondary_fixed = FromArgb(scheme.GetOnSecondaryFixed());
    palette.on_secondary_fixed_variant = FromArgb(scheme.GetOnSecondaryFixedVariant());

    palette.tertiary = FromArgb(scheme.GetTertiary());
    palette.on_tertiary = FromArgb(scheme.GetOnTertiary());
    palette.tertiary_container = FromArgb(scheme.GetTertiaryContainer());
    palette.on_tertiary_container = FromArgb(scheme.GetOnTertiaryContainer());
    palette.tertiary_fixed = FromArgb(scheme.GetTertiaryFixed());
    palette.tertiary_fixed_dim = FromArgb(scheme.GetTertiaryFixedDim());
    palette.on_tertiary_fixed = FromArgb(scheme.GetOnTertiaryFixed());
    palette.on_tertiary_fixed_variant = FromArgb(scheme.GetOnTertiaryFixedVariant());

    palette.error = FromArgb(scheme.GetError());
    palette.on_error = FromArgb(scheme.GetOnError());
    palette.error_container = FromArgb(scheme.GetErrorContainer());
    palette.on_error_container = FromArgb(scheme.GetOnErrorContainer());

    palette.background = FromArgb(scheme.GetBackground());
    palette.on_background = FromArgb(scheme.GetOnBackground());
    palette.surface = FromArgb(scheme.GetSurface());
    palette.on_surface = FromArgb(scheme.GetOnSurface());
    palette.surface_variant = FromArgb(scheme.GetSurfaceVariant());
    palette.on_surface_variant = FromArgb(scheme.GetOnSurfaceVariant());
    palette.surface_dim = FromArgb(scheme.GetSurfaceDim());
    palette.surface_bright = FromArgb(scheme.GetSurfaceBright());
    palette.surface_container_lowest = FromArgb(scheme.GetSurfaceContainerLowest());
    palette.surface_container_low = FromArgb(scheme.GetSurfaceContainerLow());
    palette.surface_container = FromArgb(scheme.GetSurfaceContainer());
    palette.surface_container_high = FromArgb(scheme.GetSurfaceContainerHigh());
    palette.surface_container_highest = FromArgb(scheme.GetSurfaceContainerHighest());
    palette.inverse_surface = FromArgb(scheme.GetInverseSurface());
    palette.inverse_on_surface = FromArgb(scheme.GetInverseOnSurface());
    palette.outline = FromArgb(scheme.GetOutline());
    palette.outline_variant = FromArgb(scheme.GetOutlineVariant());
    palette.shadow = FromArgb(scheme.GetShadow());
    palette.scrim = FromArgb(scheme.GetScrim());
    palette.surface_tint = FromArgb(scheme.GetSurfaceTint());

    FillExtendedRole(QColor(0x16, 0xA3, 0x4A), dark, &palette.success, &palette.on_success, &palette.success_container,
                     &palette.on_success_container);
    FillExtendedRole(QColor(0xD9, 0x77, 0x06), dark, &palette.warning, &palette.on_warning, &palette.warning_container,
                     &palette.on_warning_container);
    palette.media_background = FromArgb(dark_scheme.GetSurfaceContainerLowest());
    palette.media_bar = FromArgb(dark_scheme.GetSurfaceContainer());
    palette.media_on_surface = FromArgb(dark_scheme.GetOnSurface());
    palette.media_on_surface_variant = FromArgb(dark_scheme.GetOnSurfaceVariant());
    palette.media_hover = FromArgb(dark_scheme.GetSurfaceContainerHigh());
    FillStateRoles(&palette);
    return palette;
}

}  // namespace theme_style
