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
};

const AeroPalette& getAeroPalette(AeroThemeId id) {
    switch (id) {
        case AeroThemeId::AuroraVista: return kAuroraVista;
        case AeroThemeId::Esmeralda:   return kEsmeralda;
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
