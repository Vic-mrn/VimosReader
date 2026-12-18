#include "theme.hpp"

namespace vimo {

static const AeroPalette kAquaCielo = {
    /* bgTop           */ { 10, 128, 224, 255 },
    /* bgMid           */ { 48, 192, 244, 255 },
    /* bgHorizon       */ { 165, 242, 252, 255 },
    /* bgBottom        */ { 62, 188, 92, 255 },
    /* ribbonA         */ { 120, 240, 255, 110 },
    /* ribbonB         */ { 145, 255, 168, 95 },
    /* ribbonC         */ { 255, 255, 255, 90 },
    /* sunGlow         */ { 255, 255, 232, 195 },
    /* horizonGlow     */ { 118, 236, 128, 175 },

    /* panelTop        */ { 246, 253, 255, 212 },
    /* panelBottom     */ { 206, 238, 252, 196 },
    /* panelBorder     */ { 255, 255, 255, 235 },
    /* panelInner      */ { 255, 255, 255, 170 },

    /* darkPanelTop    */ { 10, 56, 98, 224 },
    /* darkPanelBottom */ { 6, 30, 58, 234 },
    /* darkPanelBorder */ { 145, 232, 255, 220 },

    /* pillTop         */ { 248, 254, 255, 225 },
    /* pillBottom      */ { 192, 232, 250, 210 },
    /* pillBorder      */ { 112, 198, 236, 230 },

    /* accentTop       */ { 38, 212, 255, 250 },
    /* accentBottom    */ { 0, 124, 218, 252 },
    /* accentBorder    */ { 215, 252, 255, 255 },
    /* accentGlow      */ { 55, 228, 255, 165 },

    /* cardTop         */ { 250, 254, 255, 228 },
    /* cardBottom      */ { 212, 240, 252, 214 },
    /* cardBorder      */ { 255, 255, 255, 240 },

    /* textPrimary     */ { 7, 36, 64, 255 },
    /* textSecondary   */ { 20, 74, 114, 255 },
    /* textShadowLight */ { 255, 255, 255, 185 },
    /* textOnAccent    */ { 255, 255, 255, 255 },
    /* textOnDark      */ { 242, 251, 255, 255 },

    /* shadow          */ { 6, 52, 92, 85 },
    /* progressTrack   */ { 12, 72, 118, 70 },
    /* progressTop     */ { 116, 246, 126, 255 },
    /* progressBottom  */ { 22, 178, 76, 255 },
    /* starGold        */ { 255, 198, 24, 255 },
    /* bubbleTint      */ { 215, 250, 255, 255 },
    /* divider         */ { 20, 112, 168, 65 },
    /* isDark          */ false,
    /* isFlat          */ false,
    /* glossScale      */ 1.0f,
    /* isLiquidGlass   */ false,
};

static const AeroPalette kAuroraVista = {
    /* bgTop           */ { 6, 30, 82, 255 },
    /* bgMid           */ { 10, 96, 158, 255 },
    /* bgHorizon       */ { 24, 184, 196, 255 },
    /* bgBottom        */ { 8, 52, 94, 255 },
    /* ribbonA         */ { 46, 248, 218, 125 },
    /* ribbonB         */ { 72, 188, 255, 120 },
    /* ribbonC         */ { 170, 255, 232, 95 },
    /* sunGlow         */ { 140, 248, 255, 155 },
    /* horizonGlow     */ { 38, 226, 196, 145 },

    /* panelTop        */ { 232, 248, 255, 208 },
    /* panelBottom     */ { 184, 224, 246, 194 },
    /* panelBorder     */ { 185, 246, 255, 235 },
    /* panelInner      */ { 255, 255, 255, 175 },

    /* darkPanelTop    */ { 8, 40, 78, 230 },
    /* darkPanelBottom */ { 4, 20, 44, 240 },
    /* darkPanelBorder */ { 96, 238, 246, 225 },

    /* pillTop         */ { 238, 251, 255, 220 },
    /* pillBottom      */ { 174, 218, 242, 208 },
    /* pillBorder      */ { 96, 208, 238, 230 },

    /* accentTop       */ { 44, 236, 224, 252 },
    /* accentBottom    */ { 0, 126, 198, 255 },
    /* accentBorder    */ { 210, 255, 252, 255 },
    /* accentGlow      */ { 48, 246, 232, 180 },

    /* cardTop         */ { 242, 251, 255, 224 },
    /* cardBottom      */ { 196, 230, 248, 212 },
    /* cardBorder      */ { 195, 246, 255, 240 },

    /* textPrimary     */ { 6, 28, 56, 255 },
    /* textSecondary   */ { 18, 66, 108, 255 },
    /* textShadowLight */ { 255, 255, 255, 185 },
    /* textOnAccent    */ { 255, 255, 255, 255 },
    /* textOnDark      */ { 240, 252, 255, 255 },

    /* shadow          */ { 3, 22, 54, 115 },
    /* progressTrack   */ { 10, 56, 98, 80 },
    /* progressTop     */ { 62, 248, 232, 255 },
    /* progressBottom  */ { 0, 152, 214, 255 },
    /* starGold        */ { 255, 204, 38, 255 },
    /* bubbleTint      */ { 175, 252, 255, 255 },
    /* divider         */ { 14, 96, 148, 70 },
    /* isDark          */ false,
    /* isFlat          */ false,
    /* glossScale      */ 1.0f,
    /* isLiquidGlass   */ false,
};

static const AeroPalette kEsmeralda = {
    /* bgTop           */ { 8, 138, 142, 255 },
    /* bgMid           */ { 48, 206, 178, 255 },
    /* bgHorizon       */ { 176, 252, 212, 255 },
    /* bgBottom        */ { 34, 162, 72, 255 },
    /* ribbonA         */ { 132, 255, 188, 125 },
    /* ribbonB         */ { 112, 244, 236, 110 },
    /* ribbonC         */ { 248, 255, 225, 100 },
    /* sunGlow         */ { 246, 255, 214, 195 },
    /* horizonGlow     */ { 108, 242, 132, 180 },

    /* panelTop        */ { 244, 255, 249, 216 },
    /* panelBottom     */ { 202, 244, 224, 200 },
    /* panelBorder     */ { 255, 255, 255, 238 },
    /* panelInner      */ { 255, 255, 255, 175 },

    /* darkPanelTop    */ { 8, 66, 56, 226 },
    /* darkPanelBottom */ { 5, 36, 32, 236 },
    /* darkPanelBorder */ { 138, 248, 204, 220 },

    /* pillTop         */ { 246, 255, 250, 225 },
    /* pillBottom      */ { 190, 240, 216, 212 },
    /* pillBorder      */ { 88, 206, 162, 230 },

    /* accentTop       */ { 78, 238, 146, 252 },
    /* accentBottom    */ { 8, 148, 92, 255 },
    /* accentBorder    */ { 218, 255, 232, 255 },
    /* accentGlow      */ { 92, 248, 164, 175 },

    /* cardTop         */ { 248, 255, 251, 228 },
    /* cardBottom      */ { 208, 246, 226, 214 },
    /* cardBorder      */ { 255, 255, 255, 240 },

    /* textPrimary     */ { 8, 44, 34, 255 },
    /* textSecondary   */ { 20, 86, 66, 255 },
    /* textShadowLight */ { 255, 255, 255, 185 },
    /* textOnAccent    */ { 255, 255, 255, 255 },
    /* textOnDark      */ { 242, 255, 248, 255 },

    /* shadow          */ { 5, 62, 46, 88 },
    /* progressTrack   */ { 10, 82, 58, 72 },
    /* progressTop     */ { 72, 234, 255, 255 },
    /* progressBottom  */ { 0, 146, 212, 255 },
    /* starGold        */ { 255, 202, 28, 255 },
    /* bubbleTint      */ { 205, 255, 232, 255 },
    /* divider         */ { 18, 128, 92, 65 },
    /* isDark          */ false,
    /* isFlat          */ false,
    /* glossScale      */ 1.0f,
    /* isLiquidGlass   */ false,
};

static const AeroPalette kModoOscuro = {
    /* bgTop           */ { 13, 16, 22, 255 },
    /* bgMid           */ { 13, 16, 22, 255 },
    /* bgHorizon       */ { 16, 20, 28, 255 },
    /* bgBottom        */ { 13, 16, 22, 255 },
    /* ribbonA         */ { 59, 130, 246, 56 },
    /* ribbonB         */ { 99, 102, 241, 44 },
    /* ribbonC         */ { 180, 210, 255, 28 },
    /* sunGlow         */ { 59, 130, 246, 52 },
    /* horizonGlow     */ { 37, 99, 235, 58 },

    /* panelTop        */ { 23, 27, 35, 255 },
    /* panelBottom     */ { 23, 27, 35, 255 },
    /* panelBorder     */ { 50, 58, 72, 255 },
    /* panelInner      */ { 0, 0, 0, 0 },

    /* darkPanelTop    */ { 18, 22, 29, 250 },
    /* darkPanelBottom */ { 18, 22, 29, 250 },
    /* darkPanelBorder */ { 58, 68, 86, 255 },

    /* pillTop         */ { 34, 40, 52, 255 },
    /* pillBottom      */ { 34, 40, 52, 255 },
    /* pillBorder      */ { 60, 70, 88, 255 },

    /* accentTop       */ { 59, 130, 246, 255 },
    /* accentBottom    */ { 59, 130, 246, 255 },
    /* accentBorder    */ { 118, 172, 252, 255 },
    /* accentGlow      */ { 59, 130, 246, 95 },

    /* cardTop         */ { 28, 33, 43, 255 },
    /* cardBottom      */ { 28, 33, 43, 255 },
    /* cardBorder      */ { 52, 60, 76, 255 },

    /* textPrimary     */ { 240, 244, 250, 255 },
    /* textSecondary   */ { 152, 164, 184, 255 },
    /* textShadowLight */ { 0, 0, 0, 0 },
    /* textOnAccent    */ { 255, 255, 255, 255 },
    /* textOnDark      */ { 242, 246, 252, 255 },

    /* shadow          */ { 0, 0, 0, 110 },
    /* progressTrack   */ { 50, 58, 72, 255 },
    /* progressTop     */ { 59, 130, 246, 255 },
    /* progressBottom  */ { 59, 130, 246, 255 },
    /* starGold        */ { 250, 204, 21, 255 },
    /* bubbleTint      */ { 148, 163, 184, 90 },
    /* divider         */ { 50, 58, 72, 255 },
    /* isDark          */ true,
    /* isFlat          */ true,
    /* glossScale      */ 0.0f,
    /* isLiquidGlass   */ false,
};

static const AeroPalette kMinimalista = {
    /* bgTop           */ { 234, 238, 244, 255 },
    /* bgMid           */ { 234, 238, 244, 255 },
    /* bgHorizon       */ { 228, 233, 240, 255 },
    /* bgBottom        */ { 234, 238, 244, 255 },
    /* ribbonA         */ { 188, 206, 236, 36 },
    /* ribbonB         */ { 202, 212, 228, 30 },
    /* ribbonC         */ { 255, 255, 255, 48 },
    /* sunGlow         */ { 255, 255, 255, 72 },
    /* horizonGlow     */ { 208, 218, 234, 42 },

    /* panelTop        */ { 255, 255, 255, 255 },
    /* panelBottom     */ { 255, 255, 255, 255 },
    /* panelBorder     */ { 212, 219, 230, 255 },
    /* panelInner      */ { 0, 0, 0, 0 },

    /* darkPanelTop    */ { 24, 28, 36, 250 },
    /* darkPanelBottom */ { 24, 28, 36, 250 },
    /* darkPanelBorder */ { 78, 88, 106, 255 },

    /* pillTop         */ { 241, 244, 249, 255 },
    /* pillBottom      */ { 241, 244, 249, 255 },
    /* pillBorder      */ { 206, 214, 226, 255 },

    /* accentTop       */ { 37, 99, 235, 255 },
    /* accentBottom    */ { 37, 99, 235, 255 },
    /* accentBorder    */ { 96, 148, 248, 255 },
    /* accentGlow      */ { 37, 99, 235, 75 },

    /* cardTop         */ { 255, 255, 255, 255 },
    /* cardBottom      */ { 255, 255, 255, 255 },
    /* cardBorder      */ { 212, 219, 230, 255 },

    /* textPrimary     */ { 17, 24, 39, 255 },
    /* textSecondary   */ { 86, 98, 118, 255 },
    /* textShadowLight */ { 255, 255, 255, 0 },
    /* textOnAccent    */ { 255, 255, 255, 255 },
    /* textOnDark      */ { 248, 250, 252, 255 },

    /* shadow          */ { 15, 23, 42, 30 },
    /* progressTrack   */ { 222, 228, 238, 255 },
    /* progressTop     */ { 37, 99, 235, 255 },
    /* progressBottom  */ { 37, 99, 235, 255 },
    /* starGold        */ { 234, 179, 8, 255 },
    /* bubbleTint      */ { 203, 213, 225, 110 },
    /* divider         */ { 216, 222, 232, 255 },
    /* isDark          */ false,
    /* isFlat          */ true,
    /* glossScale      */ 0.0f,
    /* isLiquidGlass   */ false,
};

static const AeroPalette kLiquidGlass = {
    /* bgTop           */ { 126, 168, 252, 255 },
    /* bgMid           */ { 164, 198, 255, 255 },
    /* bgHorizon       */ { 222, 212, 252, 255 },
    /* bgBottom        */ { 132, 218, 244, 255 },
    /* ribbonA         */ { 255, 184, 226, 118 },
    /* ribbonB         */ { 124, 236, 255, 125 },
    /* ribbonC         */ { 255, 255, 255, 130 },
    /* sunGlow         */ { 255, 248, 255, 210 },
    /* horizonGlow     */ { 168, 244, 232, 135 },

    /* panelTop        */ { 252, 254, 255, 166 },
    /* panelBottom     */ { 232, 242, 255, 142 },
    /* panelBorder     */ { 255, 255, 255, 250 },
    /* panelInner      */ { 255, 255, 255, 215 },

    /* darkPanelTop    */ { 24, 38, 66, 192 },
    /* darkPanelBottom */ { 16, 26, 48, 206 },
    /* darkPanelBorder */ { 232, 244, 255, 240 },

    /* pillTop         */ { 254, 255, 255, 178 },
    /* pillBottom      */ { 234, 244, 255, 152 },
    /* pillBorder      */ { 255, 255, 255, 246 },

    /* accentTop       */ { 68, 172, 255, 236 },
    /* accentBottom    */ { 22, 118, 248, 244 },
    /* accentBorder    */ { 242, 250, 255, 255 },
    /* accentGlow      */ { 118, 206, 255, 175 },

    /* cardTop         */ { 254, 255, 255, 184 },
    /* cardBottom      */ { 236, 244, 255, 158 },
    /* cardBorder      */ { 255, 255, 255, 248 },

    /* textPrimary     */ { 14, 24, 44, 255 },
    /* textSecondary   */ { 44, 62, 92, 255 },
    /* textShadowLight */ { 255, 255, 255, 195 },
    /* textOnAccent    */ { 255, 255, 255, 255 },
    /* textOnDark      */ { 248, 252, 255, 255 },

    /* shadow          */ { 32, 54, 108, 64 },
    /* progressTrack   */ { 255, 255, 255, 108 },
    /* progressTop     */ { 82, 186, 255, 255 },
    /* progressBottom  */ { 46, 124, 252, 255 },
    /* starGold        */ { 255, 196, 28, 255 },
    /* bubbleTint      */ { 248, 252, 255, 235 },
    /* divider         */ { 255, 255, 255, 125 },
    /* isDark          */ false,
    /* isFlat          */ false,
    /* glossScale      */ 1.15f,
    /* isLiquidGlass   */ true,
};

Color getAccentColorValue(AccentColor accent) {
    switch (accent) {
        case AccentColor::Cyan:   return { 6, 182, 212, 255 };
        case AccentColor::Purple: return { 139, 92, 246, 255 };
        case AccentColor::Pink:   return { 236, 72, 153, 255 };
        case AccentColor::Red:    return { 239, 68, 68, 255 };
        case AccentColor::Orange: return { 249, 115, 22, 255 };
        case AccentColor::Green:  return { 34, 197, 94, 255 };
        case AccentColor::Teal:   return { 20, 184, 166, 255 };
        case AccentColor::Amber:  return { 217, 119, 6, 255 };
        case AccentColor::Blue:
        default:                  return { 59, 130, 246, 255 };
    }
}

AeroPalette makeAeroPalette(AeroThemeId id, AccentColor accent) {
    AeroPalette p = getAeroPalette(id);
    if (!themeSupportsAccent(id)) return p;

    Color c = getAccentColorValue(accent);
    auto mix = [](Color a, Color b, float t) -> Color {
        return {
            static_cast<uint8_t>(a.r + (b.r - a.r) * t),
            static_cast<uint8_t>(a.g + (b.g - a.g) * t),
            static_cast<uint8_t>(a.b + (b.b - a.b) * t),
            255
        };
    };
    p.accentTop = c;
    p.accentBottom = c;
    p.accentBorder = mix(c, {255, 255, 255, 255}, p.isDark ? 0.30f : 0.22f);
    p.accentGlow = { c.r, c.g, c.b, p.isDark ? uint8_t(95) : uint8_t(75) };
    p.progressTop = c;
    p.progressBottom = c;
    p.ribbonA = { c.r, c.g, c.b, p.isDark ? uint8_t(52) : uint8_t(36) };
    p.sunGlow = { c.r, c.g, c.b, p.isDark ? uint8_t(48) : uint8_t(34) };
    p.horizonGlow = { c.r, c.g, c.b, p.isDark ? uint8_t(42) : uint8_t(28) };
    return p;
}

const AeroPalette& getAeroPalette(AeroThemeId id) {
    switch (id) {
        case AeroThemeId::AuroraVista: return kAuroraVista;
        case AeroThemeId::Esmeralda:   return kEsmeralda;
        case AeroThemeId::ModoOscuro:  return kModoOscuro;
        case AeroThemeId::Minimalista: return kMinimalista;
        case AeroThemeId::LiquidGlass: return kLiquidGlass;
        case AeroThemeId::AquaCielo:
        default:                       return kAquaCielo;
    }
}

ReadingPalette getReadingPalette(ReadingTheme theme) {
    switch (theme) {
        case ReadingTheme::Sepia:
            return { { 228, 214, 186, 255 }, { 245, 234, 208, 255 }, false, true, false };
        case ReadingTheme::Dark:
            return { { 18, 23, 30, 255 }, { 230, 234, 240, 255 }, true, false, false };
        case ReadingTheme::OLED:
            return { { 0, 0, 0, 255 }, { 235, 235, 235, 255 }, true, false, false };
        case ReadingTheme::HighContrast:
            return { { 0, 0, 0, 255 }, { 255, 250, 224, 255 }, true, false, true };
        case ReadingTheme::Light:
        default:
            return { { 228, 238, 246, 255 }, { 255, 255, 255, 255 }, false, false, false };
    }
}

Color getFormatBadgeColor(BookFormat format) {
    switch (format) {
        case BookFormat::EPUB: return { 0, 158, 142, 255 };
        case BookFormat::PDF:  return { 214, 52, 72, 255 };
        case BookFormat::CBZ:  return { 0, 134, 228, 255 };
        case BookFormat::CBR:  return { 224, 132, 12, 255 };
        case BookFormat::CB7:
        case BookFormat::CBT:  return { 114, 92, 218, 255 };
        case BookFormat::XPS:
        case BookFormat::FB2:  return { 142, 72, 198, 255 };
        default:               return { 72, 118, 148, 255 };
    }
}

} // namespace vimo
