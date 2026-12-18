#pragma once

#include "document.hpp"

#include <archive.h>
#include <archive_entry.h>
#include <unordered_map>
#include <utility>
#include <vector>

namespace vimo {

class ArchiveDocument : public IDocument {
public:
    explicit ArchiveDocument(BookFormat fmt);
    ~ArchiveDocument() override;

    bool open(const std::string& path, bool lowMemoryMode) override;
    void close() override;
    bool isOpen() const override { return !pages_.empty(); }

    BookFormat format() const override { return format_; }
    bool isReflowable() const override { return false; }
    int pageCount() const override { return static_cast<int>(pages_.size()); }

    std::string title() const override { return title_; }
    std::string author() const override { return ""; }
    std::string lastError() const override { return lastError_; }

    void layout(float, float, float, int, float, const std::string& = "") override {}
    bool pageSize(int index, float& outW, float& outH) override;
    bool renderPage(int index, float scale, int maxDim, RenderedPage& out) override;
    std::vector<TocEntry> outline() override;

private:
    struct PageRef {
        std::string entryName;
        int archiveOrder = 0; // original header index in archive
    };

    BookFormat format_ = BookFormat::CBZ;
    std::string path_;
    std::string title_;
    std::string lastError_;
    bool lowMem_ = false;
    std::vector<PageRef> pages_;

    // Sequential stream fast-path for ZIP/RAR reading
    archive* stream_ = nullptr;
    int streamOrder_ = 0;
    std::unordered_map<int, std::pair<int, int>> dimCache_;

    // Cache last decoded raw bytes to speed up zooming the same page
    int lastRawIndex_ = -1;
    std::vector<uint8_t> lastRawBytes_;

    void closeStream();
    bool resetStream();
    bool readEntryBytes(int pageIndex, std::vector<uint8_t>& outBytes);
    static bool isImageEntry(const std::string& name);
};

} // namespace vimo
