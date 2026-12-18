#include "font_manager.hpp"

#include <SDL2/SDL.h>
#include <cstdio>

#ifdef __SWITCH__
#include <switch.h>
#endif

namespace vimo {

bool FontManager::init() {
    if (TTF_Init() != 0) {
        std::fprintf(stderr, "TTF_Init failed: %s\n", TTF_GetError());
        return false;
    }

#ifdef __SWITCH__
    if (R_SUCCEEDED(plInitialize(PlServiceType_User))) {
        plInitialized_ = true;
        PlFontData fontData{};
        if (R_SUCCEEDED(plGetSharedFontByType(&fontData, PlSharedFontType_Standard))) {
            sharedFontData_ = fontData.address;
            sharedFontSize_ = fontData.size;
        }
    }
#endif

    // Verify we can open at least one font size
    return get(20) != nullptr;
}

void FontManager::shutdown() {
    for (auto& kv : fonts_) {
        if (kv.second) {
            TTF_CloseFont(kv.second);
        }
    }
    fonts_.clear();
    TTF_Quit();

#ifdef __SWITCH__
    if (plInitialized_) {
        plExit();
        plInitialized_ = false;
    }
#endif
    sharedFontData_ = nullptr;
    sharedFontSize_ = 0;
}

TTF_Font* FontManager::get(int size, bool bold) {
    if (size < 10) size = 10;
    if (size > 64) size = 64;
    int key = size * 2 + (bold ? 1 : 0);
    auto it = fonts_.find(key);
    if (it != fonts_.end()) return it->second;

    TTF_Font* font = nullptr;

    if (sharedFontData_ && sharedFontSize_ > 0) {
        SDL_RWops* rw = SDL_RWFromConstMem(sharedFontData_, static_cast<int>(sharedFontSize_));
        if (rw) {
            font = TTF_OpenFontRW(rw, 1, size);
        }
    }

    if (!font) {
        const char* candidates[] = {
            "sdmc:/switch/VimosReader/font.ttf",
            "romfs:/font.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        };
        for (const char* path : candidates) {
            font = TTF_OpenFont(path, size);
            if (font) break;
        }
    }

    if (font && bold) {
        TTF_SetFontStyle(font, TTF_STYLE_BOLD);
    }

    fonts_[key] = font;
    return font;
}

} // namespace vimo
