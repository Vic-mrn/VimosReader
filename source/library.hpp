#pragma once

#include "config.hpp"
#include "renderer.hpp"
#include "types.hpp"

#include <SDL2/SDL.h>
#include <string>
#include <unordered_map>
#include <vector>

namespace vimo {

class Library {
public:
    void shutdown();

    void scan(const ConfigStore& config);
    void rebuildView(LibraryTab tab, SortMode sort, const ConfigStore& config);

    const std::vector<BookEntry>& allBooks() const { return books_; }
    const std::vector<int>& visibleIndices() const { return visible_; }
    int visibleCount() const { return static_cast<int>(visible_.size()); }
    const BookEntry& visibleBook(int idx) const { return books_[visible_[idx]]; }
    BookEntry& visibleBookMut(int idx) { return books_[visible_[idx]]; }

    // Lazy cover loading (call once per frame with currently visible visible-index range)
    void pumpCovers(AeroRenderer& renderer, int firstVisible, int lastVisible, bool lowMemoryMode);
    SDL_Texture* getCoverTexture(int bookIndex);
    void registerCover(const std::string& path, const RenderedPage& page, AeroRenderer& renderer);
    void clearCoverCache();

    int totalScanned() const { return static_cast<int>(books_.size()); }

private:
    std::vector<BookEntry> books_;
    std::vector<int> visible_;

    struct CoverEntry {
        SDL_Texture* tex = nullptr;
        uint64_t lastUsed = 0;
    };
    std::unordered_map<std::string, CoverEntry> coverCache_;
    uint64_t tick_ = 0;
    int coverCooldown_ = 0;

    void scanDirectory(const std::string& root, std::unordered_map<std::string, bool>& seen,
                       const ConfigStore& config);
    void loadOrGenerateCover(BookEntry& book, AeroRenderer& renderer, bool lowMemoryMode);
    void pruneCoverCache(size_t maxEntries);
};

} // namespace vimo
