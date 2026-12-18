#include "library.hpp"
#include "document_factory.hpp"

#include <algorithm>
#include <filesystem>

namespace vimo {

namespace fs = std::filesystem;

void Library::shutdown() {
    for (auto& kv : coverCache_) {
        if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
    }
    coverCache_.clear();
    books_.clear();
    visible_.clear();
}

void Library::scanDirectory(const std::string& root, std::unordered_map<std::string, bool>& seen,
                            const ConfigStore& config) {
    std::error_code ec;
    if (!fs::exists(root, ec) || !fs::is_directory(root, ec)) return;

    fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec);
    fs::recursive_directory_iterator end;
    for (; !ec && it != end; it.increment(ec)) {
        const fs::path p = it->path();
        std::string fname = p.filename().string();
        if (!fname.empty() && fname[0] == '.') {
            if (it->is_directory(ec)) it.disable_recursion_pending();
            continue;
        }
        if (!it->is_regular_file(ec)) continue;

        std::string fullPath = p.generic_string();
        if (seen.count(fullPath)) continue;

        BookFormat fmt = detectBookFormat(fullPath);
        if (fmt == BookFormat::Unknown) continue;

        seen[fullPath] = true;

        BookEntry entry;
        entry.path = fullPath;
        entry.filename = fname;
        entry.title = p.stem().string();
        // Replace underscores with spaces for cleaner display
        std::replace(entry.title.begin(), entry.title.end(), '_', ' ');
        entry.folder = p.parent_path().filename().string();
        entry.format = fmt;
        entry.fileSize = it->file_size(ec);
        entry.coverCachePath = std::string(COVERS_DIR) + "/" + hashPathHex(fullPath) + ".png";

        if (const BookState* st = config.findBook(fullPath)) {
            entry.totalPages = st->totalPages;
        }

        books_.push_back(std::move(entry));
    }
}

void Library::scan(const ConfigStore& config) {
    books_.clear();
    visible_.clear();
    std::unordered_map<std::string, bool> seen;

    scanDirectory(DEFAULT_BOOKS, seen, config);
    scanDirectory(ALT_BOOKS, seen, config);
    scanDirectory("sdmc:/ebooks", seen, config);
    scanDirectory("sdmc:/comics", seen, config);
    scanDirectory("sdmc:/manga", seen, config);
}

void Library::rebuildView(LibraryTab tab, SortMode sort, const ConfigStore& config) {
    visible_.clear();
    if (tab == LibraryTab::Settings) {
        return;
    }

    for (int i = 0; i < static_cast<int>(books_.size()); ++i) {
        const BookEntry& b = books_[i];
        const BookState* st = config.findBook(b.path);
        bool keep = true;
        switch (tab) {
            case LibraryTab::Recent:
                keep = (st != nullptr && st->lastOpened > 0);
                break;
            case LibraryTab::Favorites:
                keep = (st != nullptr && st->favorite);
                break;
            case LibraryTab::Comics:
                keep = isComicFormat(b.format);
                break;
            case LibraryTab::Books:
                keep = !isComicFormat(b.format);
                break;
            case LibraryTab::All:
            default:
                keep = true;
                break;
        }
        if (keep) visible_.push_back(i);
    }

    auto lastOpenedOf = [&](int idx) -> int64_t {
        const BookState* st = config.findBook(books_[idx].path);
        return st ? st->lastOpened : 0;
    };

    if (tab == LibraryTab::Recent) {
        std::sort(visible_.begin(), visible_.end(), [&](int a, int b) {
            int64_t ta = lastOpenedOf(a);
            int64_t tb = lastOpenedOf(b);
            if (ta != tb) return ta > tb;
            return naturalLess(books_[a].title, books_[b].title);
        });
        return;
    }

    std::sort(visible_.begin(), visible_.end(), [&](int a, int b) {
        switch (sort) {
            case SortMode::TitleDesc:
                return naturalLess(books_[b].title, books_[a].title);
            case SortMode::Recent: {
                int64_t ta = lastOpenedOf(a);
                int64_t tb = lastOpenedOf(b);
                if (ta != tb) return ta > tb;
                return naturalLess(books_[a].title, books_[b].title);
            }
            case SortMode::Format: {
                int fa = static_cast<int>(books_[a].format);
                int fb = static_cast<int>(books_[b].format);
                if (fa != fb) return fa < fb;
                return naturalLess(books_[a].title, books_[b].title);
            }
            case SortMode::TitleAsc:
            default:
                return naturalLess(books_[a].title, books_[b].title);
        }
    });
}

void Library::loadOrGenerateCover(BookEntry& book, AeroRenderer& renderer, bool lowMemoryMode) {
    book.coverAttempted = true;

    std::error_code ec;
    if (fs::exists(book.coverCachePath, ec)) {
        SDL_Texture* tex = renderer.loadTextureFromFile(book.coverCachePath);
        if (tex) {
            coverCache_[book.path] = { tex, tick_ };
            pruneCoverCache(lowMemoryMode ? 24 : 48);
        }
        return;
    }

    // Generate cover thumbnail from first page
    std::string err;
    auto doc = openDocument(book.path, true, err);
    if (!doc) return;

    if (!doc->title().empty()) {
        book.title = doc->title();
    }
    if (!doc->author().empty()) {
        book.author = doc->author();
    }
    book.totalPages = doc->pageCount();
    book.metadataLoaded = true;

    RenderedPage thumb;
    if (doc->renderPage(0, 0.45f, 240, thumb)) {
        saveRenderedPagePng(thumb, book.coverCachePath);
        SDL_Texture* tex = renderer.createTextureFromRGBA(thumb.rgba.data(), thumb.width, thumb.height);
        if (tex) {
            coverCache_[book.path] = { tex, tick_ };
            pruneCoverCache(lowMemoryMode ? 24 : 48);
        }
    }
}

void Library::pumpCovers(AeroRenderer& renderer, int firstVisible, int lastVisible, bool lowMemoryMode) {
    ++tick_;
    if (coverCooldown_ > 0) {
        --coverCooldown_;
        return;
    }
    if (visible_.empty()) return;

    firstVisible = std::clamp(firstVisible, 0, visibleCount() - 1);
    lastVisible = std::clamp(lastVisible, firstVisible, visibleCount() - 1);

    for (int vi = firstVisible; vi <= lastVisible; ++vi) {
        BookEntry& b = books_[visible_[vi]];
        auto it = coverCache_.find(b.path);
        if (it != coverCache_.end()) {
            it->second.lastUsed = tick_;
            continue;
        }
        if (b.coverAttempted) continue;

        std::error_code ec;
        bool onDisk = fs::exists(b.coverCachePath, ec);
        loadOrGenerateCover(b, renderer, lowMemoryMode);
        // Fast when loading cached PNG, gentler when extracting from archive/PDF/EPUB
        coverCooldown_ = onDisk ? 1 : 6;
        return;
    }
}

SDL_Texture* Library::getCoverTexture(int bookIndex) {
    if (bookIndex < 0 || bookIndex >= static_cast<int>(books_.size())) return nullptr;
    auto it = coverCache_.find(books_[bookIndex].path);
    if (it == coverCache_.end()) return nullptr;
    it->second.lastUsed = tick_;
    return it->second.tex;
}

void Library::registerCover(const std::string& path, const RenderedPage& page, AeroRenderer& renderer) {
    if (page.width <= 0 || page.height <= 0 || page.rgba.empty()) return;
    std::string cachePath = std::string(COVERS_DIR) + "/" + hashPathHex(path) + ".png";
    std::error_code ec;
    if (!fs::exists(cachePath, ec)) {
        saveRenderedPagePng(page, cachePath);
    }
    auto it = coverCache_.find(path);
    if (it == coverCache_.end()) {
        SDL_Texture* tex = renderer.createTextureFromRGBA(page.rgba.data(), page.width, page.height);
        if (tex) coverCache_[path] = { tex, tick_ };
    }
}

void Library::clearCoverCache() {
    for (auto& kv : coverCache_) {
        if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
    }
    coverCache_.clear();
    for (auto& b : books_) {
        b.coverAttempted = false;
    }
    std::error_code ec;
    if (fs::exists(COVERS_DIR, ec)) {
        for (const auto& entry : fs::directory_iterator(COVERS_DIR, ec)) {
            if (entry.is_regular_file(ec)) {
                fs::remove(entry.path(), ec);
            }
        }
    }
}

void Library::pruneCoverCache(size_t maxEntries) {
    if (coverCache_.size() <= maxEntries) return;
    std::vector<std::pair<uint64_t, std::string>> order;
    order.reserve(coverCache_.size());
    for (const auto& kv : coverCache_) {
        order.emplace_back(kv.second.lastUsed, kv.first);
    }
    std::sort(order.begin(), order.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
    });
    size_t drop = coverCache_.size() - (maxEntries * 3 / 4);
    for (size_t i = 0; i < drop; ++i) {
        auto it = coverCache_.find(order[i].second);
        if (it != coverCache_.end()) {
            if (it->second.tex) SDL_DestroyTexture(it->second.tex);
            coverCache_.erase(it);
        }
    }
}

} // namespace vimo
