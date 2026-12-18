#pragma once

#include <SDL2/SDL_ttf.h>
#include <cstdint>
#include <unordered_map>

namespace vimo {

class FontManager {
public:
    bool init();
    void shutdown();

    TTF_Font* get(int size, bool bold = false);

private:
    const void* sharedFontData_ = nullptr;
    size_t sharedFontSize_ = 0;
    bool plInitialized_ = false;
    std::unordered_map<int, TTF_Font*> fonts_; // key = size * 2 + (bold ? 1 : 0)
};

} // namespace vimo
