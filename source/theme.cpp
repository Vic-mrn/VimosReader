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
    /* glossScale      */ 1.0f,
    /* isLiquidGlass   */ false,
};

static const AeroPalette kModoOscuro = {
    /* bgTop           */ { 10, 13, 20, 255 },
    /* bgMid           */ { 16, 22, 34, 255 },
    /* bgHorizon       */ { 24, 34, 52, 255 },
    /* bgBottom        */ { 8, 11, 16, 255 },
    /* ribbonA         */ { 68, 132, 245, 72 },
    /* ribbonB         */ { 124, 92, 238, 60 },
    /* ribbonC         */ { 180, 214, 255, 42 },
    /* sunGlow         */ { 78, 148, 255, 68 },
    /* horizonGlow     */ { 38, 82, 148, 75 },

    /* panelTop        */ { 26, 32, 44, 228 },
    /* panelBottom     */ { 18, 23, 32, 236 },
    /* panelBorder     */ { 78, 94, 122, 175 },
    /* panelInner      */ { 255, 255, 255, 36 },

    /* darkPanelTop    */ { 16, 20, 28, 242 },
    /* darkPanelBottom */ { 10, 13, 18, 246 },
    /* darkPanelBorder */ { 92, 118, 158, 190 },

    /* pillTop         */ { 38, 46, 62, 224 },
    /* pillBottom      */ { 28, 34, 46, 232 },
    /* pillBorder      */ { 84, 102, 132, 165 },

    /* accentTop       */ { 76, 156, 255, 250 },
    /* accentBottom    */ { 38, 108, 232, 255 },
    /* accentBorder    */ { 172, 214, 255, 245 },
    /* accentGlow      */ { 66, 148, 255, 135 },

    /* cardTop         */ { 30, 36, 49, 232 },
    /* cardBottom      */ { 22, 27, 38, 238 },
    /* cardBorder      */ { 72, 86, 112, 165 },

    /* textPrimary     */ { 238, 244, 252, 255 },
    /* textSecondary   */ { 156, 172, 196, 255 },
    /* textShadowLight */ { 0, 0, 0, 150 },
    /* textOnAccent    */ { 255, 255, 255, 255 },
    /* textOnDark      */ { 242, 247, 255, 255 },

    /* shadow          */ { 0, 0, 0, 145 },
    /* progressTrack   */ { 255, 255, 255, 34 },
    /* progressTop     */ { 96, 178, 255, 255 },
    /* progressBottom  */ { 46, 122, 240, 255 },
    /* starGold        */ { 255, 206, 56, 255 },
    /* bubbleTint      */ { 130, 182, 255, 150 },
    /* divider         */ { 160, 186, 224, 48 },
    /* isDark          */ true,
    /* glossScale      */ 0.35f,
    /* isLiquidGlass   */ false,
};

static const AeroPalette kMinimalista = {
    /* bgTop           */ { 242, 244, 248, 255 },
    /* bgMid           */ { 235, 239, 245, 255 },
    /* bgHorizon       */ { 229, 234, 242, 255 },
    /* bgBottom        */ { 222, 228, 237, 255 },
    /* ribbonA         */ { 188, 206, 236, 42 },
    /* ribbonB         */ { 202, 212, 228, 36 },
    /* ribbonC         */ { 255, 255, 255, 65 },
    /* sunGlow         */ { 255, 255, 255, 110 },
    /* horizonGlow     */ { 210, 220, 236, 48 },

    /* panelTop        */ { 252, 253, 255, 242 },
    /* panelBottom     */ { 246, 248, 252, 238 },
    /* panelBorder     */ { 206, 214, 226, 230 },
    /* panelInner      */ { 255, 255, 255, 180 },

    /* darkPanelTop    */ { 24, 28, 36, 236 },
    /* darkPanelBottom */ { 16, 19, 26, 242 },
    /* darkPanelBorder */ { 112, 126, 148, 190 },

    /* pillTop         */ { 246, 248, 252, 240 },
    /* pillBottom      */ { 236, 240, 247, 236 },
    /* pillBorder      */ { 198, 207, 222, 235 },

    /* accentTop       */ { 46, 108, 246, 252 },
    /* accentBottom    */ { 28, 86, 218, 255 },
    /* accentBorder    */ { 168, 198, 255, 245 },
    /* accentGlow      */ { 46, 108, 246, 95 },

    /* cardTop         */ { 255, 255, 255, 246 },
    /* cardBottom      */ { 248, 250, 253, 242 },
    /* cardBorder      */ { 210, 218, 230, 235 },

    /* textPrimary     */ { 18, 24, 34, 255 },
    /* textSecondary   */ { 86, 98, 118, 255 },
    /* textShadowLight */ { 255, 255, 255, 0 },
    /* textOnAccent    */ { 255, 255, 255, 255 },
    /* textOnDark      */ { 246, 249, 253, 255 },

    /* shadow          */ { 16, 28, 48, 42 },
    /* progressTrack   */ { 28, 44, 72, 34 },
    /* progressTop     */ { 54, 118, 252, 255 },
    /* progressBottom  */ { 32, 92, 226, 255 },
    /* starGold        */ { 242, 178, 18, 255 },
    /* bubbleTint      */ { 205, 218, 238, 120 },
    /* divider         */ { 160, 174, 196, 85 },
    /* isDark          */ false,
    /* glossScale      */ 0.16f,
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
    /* glossScale      */ 1.15f,
    /* isLiquidGlass   */ true,
};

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
