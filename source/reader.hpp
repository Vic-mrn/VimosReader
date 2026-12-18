#pragma once

#include "config.hpp"
#include "document.hpp"
#include "input.hpp"
#include "renderer.hpp"
#include "types.hpp"

#include <SDL2/SDL.h>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace vimo {

enum class ReaderAction {
    None,
    Close,
    ThemeChanged,
};

enum class ReaderDrawer {
    None,
    Settings,
    Toc,
    Bookmarks,
};

class ReaderScreen {
public:
    bool open(const std::string& path, ConfigStore& config, AeroRenderer& renderer,
              bool lowMemoryMode, std::string& outError);
    void close(ConfigStore& config);
    bool isOpen() const { return doc_ != nullptr; }

    ReaderAction update(float dt, const InputState& in, ConfigStore& config, AeroRenderer& renderer);
    void render(AeroRenderer& renderer, const AppSettings& settings, const SystemInfo& sys);

    const std::string& currentPath() const { return path_; }
    const std::string& toastMessage() const { return toast_; }
    bool consumeToast(std::string& out);

private:
    struct CachedPage {
        SDL_Texture* tex = nullptr;
        int w = 0;       // texture width (post-rotation)
        int h = 0;       // texture height (post-rotation)
        int origW = 0;   // unrotated rendered width
        int origH = 0;   // unrotated rendered height
        int zoomBucket = 100;
        int rotation = 0;
        FitMode fitMode = FitMode::FitPage;
        ReadingTheme theme = ReadingTheme::Light;
        int layoutEpoch = 0;
        uint64_t lastUsed = 0;
    };

    std::unique_ptr<IDocument> doc_;
    std::string path_;
    std::string displayTitle_;
    std::string customFontPath_;
    BookState state_{};
    bool lowMem_ = false;
    bool stateDirty_ = false;
    int verticalGap_ = 12;

    std::vector<TocEntry> toc_;
    std::unordered_map<int, CachedPage> pageCache_;
    std::unordered_map<int, std::pair<float, float>> pageDims_;
    uint64_t frameTick_ = 0;
    int layoutEpoch_ = 0;
    bool needPreload_ = false;

    // View transform
    float zoom_ = 1.0f;
    float panX_ = 0.0f;
    float panY_ = 0.0f;
    float verticalOffset_ = 0.0f;
    bool scrubbing_ = false;

    // UI state
    bool hudVisible_ = false;
    ReaderDrawer drawer_ = ReaderDrawer::None;
    int settingsCursor_ = 0;
    int settingsScroll_ = 0;
    int tocCursor_ = 0;
    int tocScroll_ = 0;
    int bmCursor_ = 0;
    int bmScroll_ = 0;

    float readTimerAccum_ = 0.0f;
    float autoSaveAccum_ = 0.0f;
    std::string toast_;

    void applyReflowLayout(bool preserveRatio);
    void clearPageCache();
    void prunePageCache();
    CachedPage* getOrRenderPage(int pageIndex, AeroRenderer& renderer);
    int computeZoomBucket() const;
    float computeRenderScale(int pageIndex) const;
    void computeViewportSize(int& vw, int& vh) const;
    void computeFittedRect(int texW, int texH, int& outW, int& outH) const;
    void computePageFittedSize(int pageIndex, int& outW, int& outH);
    void normalizeVerticalScroll();
    void scrollVerticalBy(float deltaY);
    void cyclePageLayout();
    void clampPan(int contentW, int contentH);

    void goToPage(int page);
    void stepPage(int delta);
    void resetView();
    void rotateNext();
    void toggleBookmarkHere();
    bool hasBookmarkOnCurrent() const;
    void syncStateToConfig(ConfigStore& config);
    void setToast(const std::string& msg);

    ReaderAction handleSettingsInput(const InputState& in, ConfigStore& config, AeroRenderer& renderer);
    void handleTocInput(const InputState& in);
    void handleBookmarksInput(const InputState& in, ConfigStore& config);

    void renderHud(AeroRenderer& renderer, const SystemInfo& sys);
    void renderSettingsDrawer(AeroRenderer& renderer, const AppSettings& settings);
    void renderTocDrawer(AeroRenderer& renderer);
    void renderBookmarksDrawer(AeroRenderer& renderer);
    int settingsItemCount() const;
};

} // namespace vimo
