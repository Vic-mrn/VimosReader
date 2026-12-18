#pragma once

#include "types.hpp"

namespace vimo {

struct AeroPalette {
    Color bgTop;
    Color bgMid;
    Color bgHorizon;
    Color bgBottom;
    Color ribbonA;
    Color ribbonB;
    Color ribbonC;
    Color sunGlow;
    Color horizonGlow;

    Color panelTop;
    Color panelBottom;
    Color panelBorder;
    Color panelInner;

    Color darkPanelTop;
    Color darkPanelBottom;
    Color darkPanelBorder;

    Color pillTop;
    Color pillBottom;
    Color pillBorder;

    Color accentTop;
    Color accentBottom;
    Color accentBorder;
    Color accentGlow;

    Color cardTop;
    Color cardBottom;
    Color cardBorder;

    Color textPrimary;
    Color textSecondary;
    Color textShadowLight;
    Color textOnAccent;
    Color textOnDark;

    Color shadow;
    Color progressTrack;
    Color progressTop;
    Color progressBottom;
    Color starGold;
    Color bubbleTint;
    Color divider;
    bool isDark = false;
    bool isFlat = false;
    float glossScale = 1.0f;
    bool isLiquidGlass = false;
};

struct ReadingPalette {
    Color viewportBg;
    Color pageTint; // used when applying software filter
    bool invertLuminance = false;
    bool sepia = false;
    bool highContrast = false;
};

const AeroPalette& getAeroPalette(AeroThemeId id);
Color getAccentColorValue(AccentColor accent);
AeroPalette makeAeroPalette(AeroThemeId id, AccentColor accent);
ReadingPalette getReadingPalette(ReadingTheme theme);
Color getFormatBadgeColor(BookFormat format);

} // namespace vimo
