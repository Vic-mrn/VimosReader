#pragma once

#include "font_manager.hpp"
#include "theme.hpp"
#include "types.hpp"

#include <SDL2/SDL.h>
#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace vimo {

enum class TextAlign { Left, Center, Right };

enum class IconId : int {
    Grid = 0,
    List,
    Clock,
    Star,
    Comic,
    Book,
    Gear,
    Palette,
    Image,
    Refresh,
    Trash,
    Sliders,
    Info,
    Bookmark,
    Rotate,
    ScrollVertical,
    DoublePage,
    SinglePage,
    Sort,
    Close,
    Alert,
    Bubble,
    Count,
};

struct Bubble {
    float x;
    float y;
    float radius;
    float speedY;
    float phase;
    float drift;
    float alpha;
};

class AeroRenderer {
public:
    bool init();
    void shutdown();

    void setTheme(AeroThemeId theme);
    AeroThemeId themeId() const { return themeId_; }
    void setAccentColor(AccentColor accent);
    AccentColor accentColor() const { return accentColor_; }
    void setBackgroundStyle(BackgroundStyle style);
    BackgroundStyle backgroundStyle() const { return bgStyle_; }
    void reloadWallpaper();
    bool hasCustomWallpaper() const { return hasCustomBg_; }
    const AeroPalette& palette() const { return activePalette_; }

    void update(float dt, bool animateBubbles);
    void beginFrame(Color clearColor);
    void endFrame();

    SDL_Renderer* raw() const { return renderer_; }
    float time() const { return time_; }

    // Background & Frutiger Aero layers
    void drawAeroBackground(bool withBubbles = true);
    void drawGlassPanel(Rect r, int radius = 18, bool dark = false, bool frosted = true, float gloss = 1.0f);
    void drawGlossyBox(Rect r, int radius, Color top, Color bottom, Color border,
                       float gloss = 1.0f, bool withShadow = true, int shadowOffset = 4);
    void drawFocusGlow(Rect r, int radius = 18, float intensity = 1.0f);
    void drawPillButton(Rect r, const std::string& label, bool focused, bool active = false,
                        int fontSize = 19, bool dark = false);
    void drawIconPillButton(Rect r, IconId icon, const std::string& label, bool focused,
                            bool active = false, int fontSize = 17, bool dark = false,
                            const char* keyHint = nullptr);
    void drawIconButton(Rect r, IconId icon, bool focused, bool active = false,
                        bool dark = false, int iconSize = 18);
    void drawIcon(IconId id, int cx, int cy, int size, Color color);
    int drawButtonGlyph(int leftX, int centerY, const char* label, bool dark = false);
    void drawColorSwatch(int cx, int cy, int radius, Color top, Color bottom);
    void drawProgressBar(Rect r, float fraction);
    void drawBadge(int x, int y, const std::string& text, Color bgColor, int fontSize = 14);
    void drawStar(int cx, int cy, int radius, bool filled);
    void drawRectFilled(Rect r, Color c);
    void drawRectOutline(Rect r, Color c, int thickness = 1);
    void drawDivider(int x, int y, int w, bool dark = false);

    // Text helpers (UTF-8 cached)
    void drawText(const std::string& text, int x, int y, int size, Color color,
                  bool bold = false, TextAlign align = TextAlign::Left,
                  bool shadow = false, Color shadowColor = {0, 20, 40, 120});
    void drawTextCenteredY(const std::string& text, int x, int centerY, int size, Color color,
                           bool bold = false, TextAlign align = TextAlign::Left,
                           bool shadow = false, Color shadowColor = {0, 20, 40, 120});
    int measureTextWidth(const std::string& text, int size, bool bold = false);
    int measureTextHeight(int size, bool bold = false);
    std::string truncateText(const std::string& text, int maxWidth, int size, bool bold = false);
    void drawTextWrapped(const std::string& text, Rect bounds, int size, Color color,
                         bool bold = false, int lineSpacing = 6, TextAlign align = TextAlign::Left);

    // System status strip (clock + battery)
    void drawSystemStatus(int rightX, int centerY, const SystemInfo& sys, bool darkBg = false);

    // Book placeholder cover (glossy Aero book spine)
    void drawBookPlaceholder(Rect r, const BookEntry& book);

    // Texture helper for pages/covers
    SDL_Texture* createTextureFromRGBA(const uint8_t* rgba, int w, int h);
    SDL_Texture* loadTextureFromFile(const std::string& path);

    void setClip(const Rect* r);

private:
    struct CachedTex {
        SDL_Texture* tex = nullptr;
        int w = 0;
        int h = 0;
        uint64_t lastUsed = 0;
    };

    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    FontManager fonts_;
    AeroThemeId themeId_ = AeroThemeId::AquaCielo;
    AccentColor accentColor_ = AccentColor::Blue;
    AeroPalette activePalette_{};
    BackgroundStyle bgStyle_ = BackgroundStyle::Classic;
    bool hasCustomBg_ = false;
    int bgTexW_ = 0;
    int bgTexH_ = 0;

    SDL_Texture* bgTex_ = nullptr;
    SDL_Texture* bgBlurTex_ = nullptr;
    SDL_Texture* bubbleTex_ = nullptr;
    SDL_Texture* starFilledTex_ = nullptr;
    SDL_Texture* starEmptyTex_ = nullptr;
    std::array<SDL_Texture*, static_cast<size_t>(IconId::Count)> iconCache_{};
    std::vector<Bubble> bubbles_;

    std::unordered_map<uint64_t, CachedTex> boxCache_;
    std::unordered_map<std::string, CachedTex> textCache_;
    uint64_t frameCounter_ = 0;
    float time_ = 0.0f;

    void rebuildWallpaper();
    void buildBubbleTexture();
    void buildStarTextures();
    void initBubbles();
    SDL_Texture* getIconTex(IconId id);
    SDL_Texture* getGlossyBoxTex(int w, int h, int radius, Color top, Color bottom,
                                 Color border, uint8_t glossByte);
    CachedTex* getTextTex(const std::string& text, int size, Color color, bool bold);
    void pruneCaches();
    void clearCaches();
};

} // namespace vimo
