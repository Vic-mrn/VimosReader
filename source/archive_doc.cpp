#include "archive_doc.hpp"

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>

namespace vimo {

namespace fs = std::filesystem;

static constexpr size_t MAX_ENTRY_BYTES = 48u * 1024u * 1024u;

ArchiveDocument::ArchiveDocument(BookFormat fmt) : format_(fmt) {}

ArchiveDocument::~ArchiveDocument() {
    close();
}

void ArchiveDocument::closeStream() {
    if (stream_) {
        archive_read_close(stream_);
        archive_read_free(stream_);
        stream_ = nullptr;
    }
    streamOrder_ = 0;
}

bool ArchiveDocument::resetStream() {
    closeStream();
    stream_ = archive_read_new();
    if (!stream_) return false;
    archive_read_support_filter_all(stream_);
    archive_read_support_format_all(stream_);
    if (archive_read_open_filename(stream_, path_.c_str(), 16384) != ARCHIVE_OK) {
        closeStream();
        return false;
    }
    streamOrder_ = 0;
    return true;
}

void ArchiveDocument::close() {
    closeStream();
    pages_.clear();
    dimCache_.clear();
    lastRawIndex_ = -1;
    lastRawBytes_.clear();
    path_.clear();
    title_.clear();
}

bool ArchiveDocument::isImageEntry(const std::string& name) {
    if (name.empty()) return false;
    std::string lower = toLowerAscii(name);
    if (lower.find("__macosx/") != std::string::npos) return false;

    size_t slash = lower.find_last_of("/\\");
    std::string base = (slash == std::string::npos) ? lower : lower.substr(slash + 1);
    if (base.empty() || base[0] == '.') return false;

    auto endsWith = [&](const char* ext) {
        size_t el = std::strlen(ext);
        return base.size() > el && base.compare(base.size() - el, el, ext) == 0;
    };
    return endsWith(".jpg") || endsWith(".jpeg") || endsWith(".png") ||
           endsWith(".webp") || endsWith(".bmp") || endsWith(".gif");
}

bool ArchiveDocument::open(const std::string& path, bool lowMemoryMode) {
    close();
    path_ = path;
    lowMem_ = lowMemoryMode;
    lastError_.clear();

    if (!resetStream()) {
        lastError_ = tr("Could not open archive (CBZ/CBR).",
                        "No se pudo abrir el archivo comprimido (CBZ/CBR).",
                        "Não foi possível abrir o arquivo compactado (CBZ/CBR).");
        return false;
    }

    archive_entry* entry = nullptr;
    int order = 0;
    while (archive_read_next_header(stream_, &entry) == ARCHIVE_OK) {
        const char* p = archive_entry_pathname_utf8(entry);
        if (!p) p = archive_entry_pathname(entry);
        mode_t ftype = archive_entry_filetype(entry);
        if (p && (ftype == AE_IFREG || ftype == 0)) {
            std::string name = p;
            if (isImageEntry(name)) {
                pages_.push_back({ std::move(name), order });
            }
        }
        archive_read_data_skip(stream_);
        ++order;
    }
    closeStream();

    if (pages_.empty()) {
        lastError_ = tr("Archive contains no supported images.",
                        "El archivo comprimido no contiene imágenes compatibles.",
                        "O arquivo compactado não contém imagens compatíveis.");
        return false;
    }

    std::sort(pages_.begin(), pages_.end(), [](const PageRef& a, const PageRef& b) {
        return naturalLess(a.entryName, b.entryName);
    });

    std::error_code ec;
    fs::path fp(path);
    title_ = fp.stem().string();
    return true;
}

bool ArchiveDocument::readEntryBytes(int pageIndex, std::vector<uint8_t>& outBytes) {
    if (pageIndex < 0 || pageIndex >= static_cast<int>(pages_.size())) return false;
    if (pageIndex == lastRawIndex_ && !lastRawBytes_.empty()) {
        outBytes = lastRawBytes_;
        return true;
    }

    int targetOrder = pages_[pageIndex].archiveOrder;
    if (!stream_ || streamOrder_ > targetOrder) {
        if (!resetStream()) return false;
    }

    archive_entry* entry = nullptr;
    while (archive_read_next_header(stream_, &entry) == ARCHIVE_OK) {
        int cur = streamOrder_++;
        if (cur == targetOrder) {
            outBytes.clear();
            int64_t sz = archive_entry_size(entry);
            if (sz > 0 && static_cast<size_t>(sz) <= MAX_ENTRY_BYTES) {
                outBytes.reserve(static_cast<size_t>(sz));
            }
            uint8_t buf[16384];
            while (true) {
                la_ssize_t r = archive_read_data(stream_, buf, sizeof(buf));
                if (r > 0) {
                    if (outBytes.size() + static_cast<size_t>(r) > MAX_ENTRY_BYTES) {
                        outBytes.clear();
                        return false;
                    }
                    outBytes.insert(outBytes.end(), buf, buf + r);
                } else if (r == 0) {
                    break;
                } else {
                    outBytes.clear();
                    return false;
                }
            }
            if (!lowMem_ && outBytes.size() <= 12u * 1024u * 1024u) {
                lastRawIndex_ = pageIndex;
                lastRawBytes_ = outBytes;
            }
            return !outBytes.empty();
        }
        archive_read_data_skip(stream_);
    }

    closeStream();
    return false;
}

static void resizeRGBA(const uint8_t* src, int sw, int sh,
                       std::vector<uint8_t>& dst, int dw, int dh) {
    dst.resize(static_cast<size_t>(dw) * dh * 4);
    float scaleX = static_cast<float>(sw) / dw;
    float scaleY = static_cast<float>(sh) / dh;

    for (int y = 0; y < dh; ++y) {
        float sy = (y + 0.5f) * scaleY - 0.5f;
        int y0 = std::clamp(static_cast<int>(std::floor(sy)), 0, sh - 1);
        int y1 = std::min(y0 + 1, sh - 1);
        float fy = std::clamp(sy - y0, 0.0f, 1.0f);
        for (int x = 0; x < dw; ++x) {
            float sx = (x + 0.5f) * scaleX - 0.5f;
            int x0 = std::clamp(static_cast<int>(std::floor(sx)), 0, sw - 1);
            int x1 = std::min(x0 + 1, sw - 1);
            float fx = std::clamp(sx - x0, 0.0f, 1.0f);

            const uint8_t* p00 = src + (static_cast<size_t>(y0) * sw + x0) * 4;
            const uint8_t* p10 = src + (static_cast<size_t>(y0) * sw + x1) * 4;
            const uint8_t* p01 = src + (static_cast<size_t>(y1) * sw + x0) * 4;
            const uint8_t* p11 = src + (static_cast<size_t>(y1) * sw + x1) * 4;

            uint8_t* dp = dst.data() + (static_cast<size_t>(y) * dw + x) * 4;
            for (int c = 0; c < 4; ++c) {
                float top = p00[c] + (p10[c] - p00[c]) * fx;
                float bot = p01[c] + (p11[c] - p01[c]) * fx;
                dp[c] = static_cast<uint8_t>(std::clamp(top + (bot - top) * fy + 0.5f, 0.0f, 255.0f));
            }
        }
    }
}

bool ArchiveDocument::pageSize(int index, float& outW, float& outH) {
    auto it = dimCache_.find(index);
    if (it != dimCache_.end()) {
        outW = static_cast<float>(it->second.first);
        outH = static_cast<float>(it->second.second);
        return true;
    }
    // Lightweight fallback ratio until decoded; reader updates exact size on render
    outW = 800.0f;
    outH = 1200.0f;
    return index >= 0 && index < static_cast<int>(pages_.size());
}

bool ArchiveDocument::renderPage(int index, float scale, int maxDim, RenderedPage& out) {
    out.width = 0;
    out.height = 0;
    out.rgba.clear();

    std::vector<uint8_t> raw;
    if (!readEntryBytes(index, raw)) return false;

    SDL_RWops* rw = SDL_RWFromConstMem(raw.data(), static_cast<int>(raw.size()));
    if (!rw) return false;

    SDL_Surface* loaded = IMG_Load_RW(rw, 1);
    if (!loaded) return false;

    SDL_Surface* rgbaSurf = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(loaded);
    if (!rgbaSurf) return false;

    int sw = rgbaSurf->w;
    int sh = rgbaSurf->h;
    dimCache_[index] = { sw, sh };

    int cap = (maxDim > 64) ? maxDim : (lowMem_ ? 1400 : 2048);
    int dw = sw;
    int dh = sh;

    if (scale > 0.05f && scale < 0.99f) {
        dw = std::max(1, static_cast<int>(sw * scale));
        dh = std::max(1, static_cast<int>(sh * scale));
    }
    int longest = std::max(dw, dh);
    if (longest > cap) {
        float ratio = static_cast<float>(cap) / longest;
        dw = std::max(1, static_cast<int>(dw * ratio));
        dh = std::max(1, static_cast<int>(dh * ratio));
    }

    if (dw == sw && dh == sh) {
        out.width = sw;
        out.height = sh;
        out.rgba.resize(static_cast<size_t>(sw) * sh * 4);
        const uint8_t* pixels = static_cast<const uint8_t*>(rgbaSurf->pixels);
        for (int y = 0; y < sh; ++y) {
            std::memcpy(out.rgba.data() + static_cast<size_t>(y) * sw * 4,
                        pixels + static_cast<size_t>(y) * rgbaSurf->pitch,
                        static_cast<size_t>(sw) * 4);
        }
    } else {
        // Pack tightly first if pitch differs
        const uint8_t* srcPtr = static_cast<const uint8_t*>(rgbaSurf->pixels);
        std::vector<uint8_t> packed;
        if (rgbaSurf->pitch != sw * 4) {
            packed.resize(static_cast<size_t>(sw) * sh * 4);
            for (int y = 0; y < sh; ++y) {
                std::memcpy(packed.data() + static_cast<size_t>(y) * sw * 4,
                            srcPtr + static_cast<size_t>(y) * rgbaSurf->pitch,
                            static_cast<size_t>(sw) * 4);
            }
            srcPtr = packed.data();
        }
        out.width = dw;
        out.height = dh;
        resizeRGBA(srcPtr, sw, sh, out.rgba, dw, dh);
    }

    SDL_FreeSurface(rgbaSurf);
    return out.width > 0 && out.height > 0;
}

std::vector<TocEntry> ArchiveDocument::outline() {
    std::vector<TocEntry> result;
    std::string lastFolder;
    for (int i = 0; i < static_cast<int>(pages_.size()); ++i) {
        const std::string& name = pages_[i].entryName;
        size_t slash = name.find_last_of("/\\");
        if (slash != std::string::npos) {
            std::string folder = name.substr(0, slash);
            if (folder != lastFolder) {
                lastFolder = folder;
                size_t p = folder.find_last_of("/\\");
                std::string label = (p == std::string::npos) ? folder : folder.substr(p + 1);
                result.push_back({ label, i, 0 });
            }
        }
    }
    if (result.size() <= 1) result.clear();
    return result;
}

} // namespace vimo
