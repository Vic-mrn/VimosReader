#pragma once

#include "types.hpp"

#include <memory>
#include <string>
#include <vector>

namespace vimo {

class IDocument {
public:
    virtual ~IDocument() = default;

    virtual bool open(const std::string& path, bool lowMemoryMode) = 0;
    virtual void close() = 0;
    virtual bool isOpen() const = 0;

    virtual BookFormat format() const = 0;
    virtual bool isReflowable() const = 0;
    virtual int pageCount() const = 0;

    virtual std::string title() const = 0;
    virtual std::string author() const = 0;
    virtual std::string lastError() const = 0;

    // For reflowable documents (EPUB/FB2)
    virtual void layout(float width, float height, float fontSize, int margin, float lineHeight,
                        const std::string& customFontPath = "") = 0;

    // Natural page size in points/pixels before zoom
    virtual bool pageSize(int index, float& outW, float& outH) = 0;

    // Render page at requested scale (clamped to maxDim) into tightly packed RGBA32
    virtual bool renderPage(int index, float scale, int maxDim, RenderedPage& out) = 0;

    // Table of contents / chapters
    virtual std::vector<TocEntry> outline() = 0;
};

BookFormat detectBookFormat(const std::string& path);
std::string toLowerAscii(std::string s);
bool naturalLess(const std::string& a, const std::string& b);
void applyReadingThemeFilter(RenderedPage& page, ReadingTheme theme);

} // namespace vimo
