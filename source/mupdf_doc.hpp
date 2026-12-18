#pragma once

#include "document.hpp"

#include <mupdf/fitz.h>

namespace vimo {

class MuPdfDocument : public IDocument {
public:
    explicit MuPdfDocument(BookFormat fmt);
    ~MuPdfDocument() override;

    bool open(const std::string& path, bool lowMemoryMode) override;
    void close() override;
    bool isOpen() const override { return doc_ != nullptr; }

    BookFormat format() const override { return format_; }
    bool isReflowable() const override { return reflowable_; }
    int pageCount() const override { return pageCount_; }

    std::string title() const override { return title_; }
    std::string author() const override { return author_; }
    std::string lastError() const override { return lastError_; }

    void layout(float width, float height, float fontSize, int margin, float lineHeight,
                const std::string& customFontPath = "") override;
    bool pageSize(int index, float& outW, float& outH) override;
    bool renderPage(int index, float scale, int maxDim, RenderedPage& out) override;
    std::vector<TocEntry> outline() override;

private:
    BookFormat format_ = BookFormat::PDF;
    fz_context* ctx_ = nullptr;
    fz_document* doc_ = nullptr;
    bool reflowable_ = false;
    int pageCount_ = 0;
    std::string title_;
    std::string author_;
    std::string lastError_;

    void loadMetadata();
    void collectOutline(fz_outline* node, int depth, std::vector<TocEntry>& out);
};

} // namespace vimo
