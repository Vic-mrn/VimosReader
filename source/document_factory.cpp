#include "document_factory.hpp"
#include "archive_doc.hpp"
#include "mupdf_doc.hpp"

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <algorithm>
#include <cctype>
#include <cstdio>

namespace vimo {

std::string toLowerAscii(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

BookFormat detectBookFormat(const std::string& path) {
    size_t dot = path.find_last_of('.');
    if (dot == std::string::npos) return BookFormat::Unknown;
    std::string ext = toLowerAscii(path.substr(dot));
    if (ext == ".epub") return BookFormat::EPUB;
    if (ext == ".pdf")  return BookFormat::PDF;
    if (ext == ".cbz")  return BookFormat::CBZ;
    if (ext == ".cbr")  return BookFormat::CBR;
    if (ext == ".cb7")  return BookFormat::CB7;
    if (ext == ".cbt")  return BookFormat::CBT;
    if (ext == ".xps")  return BookFormat::XPS;
    if (ext == ".fb2")  return BookFormat::FB2;
    return BookFormat::Unknown;
}

bool naturalLess(const std::string& a, const std::string& b) {
    size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        unsigned char ca = static_cast<unsigned char>(a[i]);
        unsigned char cb = static_cast<unsigned char>(b[j]);
        if (std::isdigit(ca) && std::isdigit(cb)) {
            while (i < a.size() && a[i] == '0') ++i;
            while (j < b.size() && b[j] == '0') ++j;
            size_t i0 = i, j0 = j;
            while (i < a.size() && std::isdigit(static_cast<unsigned char>(a[i]))) ++i;
            while (j < b.size() && std::isdigit(static_cast<unsigned char>(b[j]))) ++j;
            size_t lenA = i - i0;
            size_t lenB = j - j0;
            if (lenA != lenB) return lenA < lenB;
            int cmp = a.compare(i0, lenA, b, j0, lenB);
            if (cmp != 0) return cmp < 0;
        } else {
            int la = std::tolower(ca);
            int lb = std::tolower(cb);
            if (la != lb) return la < lb;
            ++i;
            ++j;
        }
    }
    return a.size() < b.size();
}

void applyReadingThemeFilter(RenderedPage& page, ReadingTheme theme) {
    if (theme == ReadingTheme::Light || page.rgba.empty()) return;
    size_t count = static_cast<size_t>(page.width) * page.height;
    uint8_t* p = page.rgba.data();

    if (theme == ReadingTheme::Sepia) {
        for (size_t i = 0; i < count; ++i) {
            float r = p[0];
            float g = p[1];
            float b = p[2];
            int nr = static_cast<int>(std::min(255.0f, r * 0.96f + 8.0f));
            int ng = static_cast<int>(std::min(255.0f, g * 0.91f + 4.0f));
            int nb = static_cast<int>(std::min(255.0f, b * 0.80f));
            p[0] = static_cast<uint8_t>(nr);
            p[1] = static_cast<uint8_t>(ng);
            p[2] = static_cast<uint8_t>(nb);
            p += 4;
        }
    } else if (theme == ReadingTheme::Dark) {
        for (size_t i = 0; i < count; ++i) {
            // Smooth luminance-preserving inversion mapped to cozy slate #161B22..#E6EBF2
            uint8_t r = 255 - p[0];
            uint8_t g = 255 - p[1];
            uint8_t b = 255 - p[2];
            p[0] = static_cast<uint8_t>(22 + (r * 208) / 255);
            p[1] = static_cast<uint8_t>(27 + (g * 208) / 255);
            p[2] = static_cast<uint8_t>(34 + (b * 208) / 255);
            p += 4;
        }
    } else if (theme == ReadingTheme::OLED) {
        for (size_t i = 0; i < count; ++i) {
            p[0] = static_cast<uint8_t>(((255 - p[0]) * 232) / 255);
            p[1] = static_cast<uint8_t>(((255 - p[1]) * 232) / 255);
            p[2] = static_cast<uint8_t>(((255 - p[2]) * 232) / 255);
            p += 4;
        }
    } else if (theme == ReadingTheme::HighContrast) {
        for (size_t i = 0; i < count; ++i) {
            int lum = (p[0] * 77 + p[1] * 150 + p[2] * 29) >> 8;
            int inv = 255 - lum;
            inv = (inv < 64) ? 0 : (inv > 165 ? 255 : ((inv - 64) * 255) / 101);
            p[0] = static_cast<uint8_t>(inv);
            p[1] = static_cast<uint8_t>((inv * 248) / 255);
            p[2] = static_cast<uint8_t>((inv * 212) / 255);
            p += 4;
        }
    }
}

std::unique_ptr<IDocument> openDocument(const std::string& path, bool lowMemoryMode, std::string& outError) {
    BookFormat fmt = detectBookFormat(path);
    if (fmt == BookFormat::Unknown) {
        outError = tr("Unsupported file format.",
                      "Formato de archivo no compatible.",
                      "Formato de arquivo não compatível.");
        return nullptr;
    }

    std::unique_ptr<IDocument> doc;
    if (isComicFormat(fmt)) {
        doc = std::make_unique<ArchiveDocument>(fmt);
    } else {
        doc = std::make_unique<MuPdfDocument>(fmt);
    }

    if (!doc->open(path, lowMemoryMode)) {
        outError = doc->lastError();
        return nullptr;
    }
    return doc;
}

bool saveRenderedPagePng(const RenderedPage& page, const std::string& pngPath) {
    if (page.width <= 0 || page.height <= 0 || page.rgba.empty()) return false;
    SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormatFrom(
        const_cast<uint8_t*>(page.rgba.data()),
        page.width, page.height, 32, page.width * 4, SDL_PIXELFORMAT_RGBA32);
    if (!surf) return false;
    int res = IMG_SavePNG(surf, pngPath.c_str());
    SDL_FreeSurface(surf);
    return res == 0;
}

std::string hashPathHex(const std::string& path) {
    uint64_t h = 1469598103934665603ULL;
    for (unsigned char c : path) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    char buf[20];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(h));
    return buf;
}

} // namespace vimo
