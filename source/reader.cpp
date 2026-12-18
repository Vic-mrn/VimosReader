#include "reader.hpp"
#include "document_factory.hpp"
#include "theme.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>

#ifdef __SWITCH__
#include <switch.h>
#endif

namespace vimo {

namespace fs = std::filesystem;

static void setAutoSleepDisabledSafe(bool disabled) {
#ifdef __SWITCH__
    appletSetAutoSleepDisabled(disabled);
#else
    (void)disabled;
#endif
}

static void rotateRenderedPage(RenderedPage& rp, int deg) {
    if (deg == 0 || rp.width <= 0 || rp.height <= 0 || rp.rgba.empty()) return;
    const int w = rp.width;
    const int h = rp.height;
    const uint32_t* src = reinterpret_cast<const uint32_t*>(rp.rgba.data());
    std::vector<uint8_t> out(rp.rgba.size());
    uint32_t* dst = reinterpret_cast<uint32_t*>(out.data());

    if (deg == 90) {
        // Clockwise 90: (x, y) -> (h - 1 - y, x)
        for (int y = 0; y < h; ++y) {
            const uint32_t* srow = src + static_cast<size_t>(y) * w;
            const int dx = h - 1 - y;
            for (int x = 0; x < w; ++x) {
                dst[static_cast<size_t>(x) * h + dx] = srow[x];
            }
        }
        rp.width = h;
        rp.height = w;
    } else if (deg == 180) {
        for (int y = 0; y < h; ++y) {
            const uint32_t* srow = src + static_cast<size_t>(y) * w;
            uint32_t* drow = dst + static_cast<size_t>(h - 1 - y) * w;
            for (int x = 0; x < w; ++x) {
                drow[w - 1 - x] = srow[x];
            }
        }
    } else if (deg == 270) {
        // Counter-clockwise 90: (x, y) -> (y, w - 1 - x)
        for (int y = 0; y < h; ++y) {
            const uint32_t* srow = src + static_cast<size_t>(y) * w;
            for (int x = 0; x < w; ++x) {
                dst[static_cast<size_t>(w - 1 - x) * h + y] = srow[x];
            }
        }
        rp.width = h;
        rp.height = w;
    }
    rp.rgba = std::move(out);
}

static constexpr int TOP_BAR_H = 74;
static constexpr int BOT_BAR_H = 118;
static constexpr Rect SCRUB_RECT = { 104, LOGICAL_H - 96, LOGICAL_W - 260, 22 };

static constexpr Rect HUD_BTN_TOC    = { 32, LOGICAL_H - 58, 168, 40 };
static constexpr Rect HUD_BTN_BM     = { 212, LOGICAL_H - 58, 176, 40 };
static constexpr Rect HUD_BTN_LAYOUT = { 400, LOGICAL_H - 58, 170, 40 };
static constexpr Rect HUD_BTN_ROT    = { 582, LOGICAL_H - 58, 162, 40 };
static constexpr Rect HUD_BTN_SET    = { 756, LOGICAL_H - 58, 172, 40 };
static constexpr Rect HUD_BTN_CLOSE  = { LOGICAL_W - 188, LOGICAL_H - 58, 156, 40 };

bool ReaderScreen::consumeToast(std::string& out) {
    if (toast_.empty()) return false;
    out = std::move(toast_);
    toast_.clear();
    return true;
}

void ReaderScreen::setToast(const std::string& msg) {
    toast_ = msg;
}

void ReaderScreen::clearPageCache() {
    for (auto& kv : pageCache_) {
        if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
    }
    pageCache_.clear();
}

void ReaderScreen::prunePageCache() {
    size_t maxPages = (state_.layout == PageLayout::Vertical)
        ? (lowMem_ ? 5 : 9)
        : (lowMem_ ? 3 : 6);
    if (pageCache_.size() <= maxPages) return;
    std::vector<std::pair<uint64_t, int>> order;
    order.reserve(pageCache_.size());
    for (const auto& kv : pageCache_) {
        order.emplace_back(kv.second.lastUsed, kv.first);
    }
    std::sort(order.begin(), order.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
    });
    size_t drop = pageCache_.size() - maxPages;
    for (size_t i = 0; i < drop; ++i) {
        auto it = pageCache_.find(order[i].second);
        if (it != pageCache_.end()) {
            if (it->second.tex) SDL_DestroyTexture(it->second.tex);
            pageCache_.erase(it);
        }
    }
}

void ReaderScreen::computeViewportSize(int& vw, int& vh) const {
    if (state_.rotation == 90 || state_.rotation == 270) {
        vw = LOGICAL_H;
        vh = LOGICAL_W;
    } else {
        vw = LOGICAL_W;
        vh = LOGICAL_H;
    }
}

void ReaderScreen::applyReflowLayout(bool preserveRatio) {
    if (!doc_ || !doc_->isReflowable()) return;
    float ratio = 0.0f;
    if (preserveRatio && doc_->pageCount() > 1) {
        ratio = static_cast<float>(state_.page) / static_cast<float>(doc_->pageCount() - 1);
    }

    int vw = LOGICAL_W, vh = LOGICAL_H;
    computeViewportSize(vw, vh);
    float pageW = (state_.layout == PageLayout::Double) ? (vw * 0.48f) : static_cast<float>(vw);
    float pageH = static_cast<float>(vh);
    if (state_.rotation == 0 || state_.rotation == 180) {
        // Keep comfortable reading column width in landscape non-double mode
        if (state_.layout != PageLayout::Double) {
            pageW = std::min(pageW, 820.0f);
        }
    }

    doc_->layout(pageW, pageH, state_.epubFontSize, state_.epubMargin, state_.epubLineHeight, customFontPath_);
    state_.totalPages = doc_->pageCount();
    if (preserveRatio && state_.totalPages > 0) {
        state_.page = std::clamp(static_cast<int>(ratio * (state_.totalPages - 1) + 0.5f),
                                 0, state_.totalPages - 1);
    } else if (state_.totalPages > 0) {
        state_.page = std::clamp(state_.page, 0, state_.totalPages - 1);
    }
    ++layoutEpoch_;
    pageDims_.clear();
    verticalOffset_ = 0.0f;
    clearPageCache();
    toc_ = doc_->outline();
    needPreload_ = true;
}

bool ReaderScreen::open(const std::string& path, ConfigStore& config, AeroRenderer& renderer,
                        bool lowMemoryMode, std::string& outError) {
    close(config);
    lowMem_ = lowMemoryMode;

    doc_ = openDocument(path, lowMemoryMode, outError);
    if (!doc_) return false;

    path_ = path;
    state_ = config.getOrCreateBook(path, doc_->format());
    state_.lastOpened = ConfigStore::currentTimestamp();
    config.settings.lastBookPath = path;
    verticalGap_ = std::clamp(config.settings.verticalPageGap, 0, 40);
    if (!config.settings.epubFontFile.empty()) {
        customFontPath_ = std::string(FONTS_DIR) + "/" + config.settings.epubFontFile;
    } else {
        customFontPath_.clear();
    }

    if (!doc_->title().empty()) {
        displayTitle_ = doc_->title();
    } else {
        fs::path fp(path);
        displayTitle_ = fp.stem().string();
        std::replace(displayTitle_.begin(), displayTitle_.end(), '_', ' ');
    }

    if (doc_->isReflowable()) {
        applyReflowLayout(false);
    } else {
        state_.totalPages = doc_->pageCount();
        state_.page = std::clamp(state_.page, 0, std::max(0, state_.totalPages - 1));
        toc_ = doc_->outline();
    }

    hudVisible_ = false;
    drawer_ = ReaderDrawer::None;
    settingsCursor_ = settingsScroll_ = 0;
    tocCursor_ = tocScroll_ = 0;
    bmCursor_ = bmScroll_ = 0;
    resetView();
    needPreload_ = true;
    stateDirty_ = true;
    syncStateToConfig(config);
    config.save();
    if (config.settings.keepAwake) {
        setAutoSleepDisabledSafe(true);
    }

    // Render first visible page immediately
    getOrRenderPage(state_.page, renderer);
    return true;
}

void ReaderScreen::syncStateToConfig(ConfigStore& config) {
    if (path_.empty()) return;
    config.books[path_] = state_;
    stateDirty_ = false;
}

void ReaderScreen::close(ConfigStore& config) {
    if (doc_) {
        syncStateToConfig(config);
        config.save();
    }
    setAutoSleepDisabledSafe(false);
    clearPageCache();
    pageDims_.clear();
    verticalOffset_ = 0.0f;
    customFontPath_.clear();
    doc_.reset();
    toc_.clear();
    path_.clear();
    displayTitle_.clear();
    drawer_ = ReaderDrawer::None;
    hudVisible_ = false;
}

void ReaderScreen::resetView() {
    zoom_ = 1.0f;
    panX_ = 0.0f;
    panY_ = 0.0f;
    verticalOffset_ = 0.0f;
}

void ReaderScreen::goToPage(int page) {
    if (!doc_ || state_.totalPages <= 0) return;
    int clamped = std::clamp(page, 0, state_.totalPages - 1);
    if (clamped != state_.page || verticalOffset_ != 0.0f) {
        state_.page = clamped;
        panX_ = 0.0f;
        panY_ = 0.0f;
        verticalOffset_ = 0.0f;
        stateDirty_ = true;
        needPreload_ = true;
    }
}

void ReaderScreen::stepPage(int delta) {
    int mult = (state_.layout == PageLayout::Double) ? 2 : 1;
    goToPage(state_.page + delta * mult);
}

void ReaderScreen::rotateNext() {
    state_.rotation = (state_.rotation + 90) % 360;
    resetView();
    ++layoutEpoch_;
    clearPageCache();
    if (doc_ && doc_->isReflowable()) {
        applyReflowLayout(true);
    } else {
        needPreload_ = true;
    }
    stateDirty_ = true;
    char buf[48];
    std::snprintf(buf, sizeof(buf), "%s: %d°", tr("Rotation", "Rotación", "Rotação"), state_.rotation);
    setToast(buf);
}

bool ReaderScreen::hasBookmarkOnCurrent() const {
    for (const auto& b : state_.bookmarks) {
        if (b.page == state_.page) return true;
    }
    return false;
}

void ReaderScreen::toggleBookmarkHere() {
    for (auto it = state_.bookmarks.begin(); it != state_.bookmarks.end(); ++it) {
        if (it->page == state_.page) {
            state_.bookmarks.erase(it);
            stateDirty_ = true;
            setToast(tr("Bookmark removed", "Marcador eliminado", "Marcador removido"));
            return;
        }
    }
    Bookmark bm;
    bm.page = state_.page;
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s %d", tr("Page", "Página", "Página"), state_.page + 1);
    bm.label = buf;
    bm.createdAt = ConfigStore::currentTimestamp();
    state_.bookmarks.push_back(std::move(bm));
    std::sort(state_.bookmarks.begin(), state_.bookmarks.end(), [](const Bookmark& a, const Bookmark& b) {
        return a.page < b.page;
    });
    stateDirty_ = true;
    setToast(tr("Bookmark saved", "Marcador guardado", "Marcador salvo"));
}

int ReaderScreen::computeZoomBucket() const {
    if (zoom_ <= 1.15f) return 100;
    if (zoom_ <= 1.65f) return 150;
    if (zoom_ <= 2.35f) return 210;
    return 280;
}

float ReaderScreen::computeRenderScale(int pageIndex) const {
    float pw = 600.0f, ph = 800.0f;
    if (doc_) doc_->pageSize(pageIndex, pw, ph);
    if (pw < 1.0f) pw = 600.0f;
    if (ph < 1.0f) ph = 800.0f;

    int vw = LOGICAL_W, vh = LOGICAL_H;
    computeViewportSize(vw, vh);
    if (state_.layout == PageLayout::Double) vw /= 2;

    float base = 1.0f;
    switch (state_.fitMode) {
        case FitMode::FitWidth:  base = static_cast<float>(vw) / pw; break;
        case FitMode::FitHeight: base = static_cast<float>(vh) / ph; break;
        case FitMode::Original:  base = 1.0f; break;
        case FitMode::FitPage:
        default:                 base = std::min(static_cast<float>(vw) / pw, static_cast<float>(vh) / ph); break;
    }
    float bucketMul = static_cast<float>(computeZoomBucket()) / 100.0f;
    // Slight supersampling for razor-sharp text on Switch
    float crisp = (doc_ && !isComicFormat(doc_->format())) ? 1.15f : 1.0f;
    return base * bucketMul * crisp;
}

ReaderScreen::CachedPage* ReaderScreen::getOrRenderPage(int pageIndex, AeroRenderer& renderer) {
    if (!doc_ || pageIndex < 0 || pageIndex >= state_.totalPages) return nullptr;
    int bucket = computeZoomBucket();

    auto it = pageCache_.find(pageIndex);
    if (it != pageCache_.end()) {
        CachedPage& cp = it->second;
        if (cp.zoomBucket == bucket && cp.theme == state_.readingTheme &&
            cp.layoutEpoch == layoutEpoch_ && cp.rotation == state_.rotation &&
            cp.fitMode == state_.fitMode) {
            cp.lastUsed = frameTick_;
            return &cp;
        }
        if (cp.tex) SDL_DestroyTexture(cp.tex);
        pageCache_.erase(it);
    }

    RenderedPage rp;
    float scale = computeRenderScale(pageIndex);
    int maxDim = lowMem_ ? 1480 : 2048;
    if (!doc_->renderPage(pageIndex, scale, maxDim, rp)) return nullptr;

    applyReadingThemeFilter(rp, state_.readingTheme);

    int origW = rp.width;
    int origH = rp.height;
    pageDims_[pageIndex] = { static_cast<float>(origW), static_cast<float>(origH) };

    if (state_.rotation != 0) {
        rotateRenderedPage(rp, state_.rotation);
    }

    SDL_Texture* tex = renderer.createTextureFromRGBA(rp.rgba.data(), rp.width, rp.height);
    if (!tex) return nullptr;

    auto res = pageCache_.emplace(pageIndex, CachedPage{
        tex, rp.width, rp.height, origW, origH, bucket, state_.rotation,
        state_.fitMode, state_.readingTheme, layoutEpoch_, frameTick_
    });
    prunePageCache();
    return &res.first->second;
}

void ReaderScreen::computePageFittedSize(int pageIndex, int& outW, int& outH) {
    auto it = pageCache_.find(pageIndex);
    if (it != pageCache_.end() && it->second.origW > 0 && it->second.origH > 0) {
        computeFittedRect(it->second.origW, it->second.origH, outW, outH);
        return;
    }
    auto dit = pageDims_.find(pageIndex);
    if (dit != pageDims_.end()) {
        computeFittedRect(static_cast<int>(dit->second.first),
                          static_cast<int>(dit->second.second), outW, outH);
        return;
    }
    float pw = 600.0f, ph = 800.0f;
    if (doc_) doc_->pageSize(pageIndex, pw, ph);
    if (pw < 1.0f) pw = 600.0f;
    if (ph < 1.0f) ph = 800.0f;
    pageDims_[pageIndex] = { pw, ph };
    computeFittedRect(static_cast<int>(pw), static_cast<int>(ph), outW, outH);
}

void ReaderScreen::normalizeVerticalScroll() {
    if (!doc_ || state_.totalPages <= 0) {
        verticalOffset_ = 0.0f;
        return;
    }
    int vw = LOGICAL_W, vh = LOGICAL_H;
    computeViewportSize(vw, vh);

    while (state_.page + 1 < state_.totalPages) {
        int cw = 0, ch = 0;
        computePageFittedSize(state_.page, cw, ch);
        float span = static_cast<float>(ch + verticalGap_);
        if (verticalOffset_ >= span) {
            verticalOffset_ -= span;
            ++state_.page;
            stateDirty_ = true;
            needPreload_ = true;
        } else {
            break;
        }
    }

    while (verticalOffset_ < 0.0f && state_.page > 0) {
        --state_.page;
        int pw = 0, ph = 0;
        computePageFittedSize(state_.page, pw, ph);
        verticalOffset_ += static_cast<float>(ph + verticalGap_);
        stateDirty_ = true;
        needPreload_ = true;
    }

    if (state_.page == 0 && verticalOffset_ < 0.0f) {
        verticalOffset_ = 0.0f;
    }

    // Clamp so we don't scroll past the end of the final page
    float remH = 0.0f;
    bool hitEnd = false;
    for (int p = state_.page; p < state_.totalPages; ++p) {
        int cw = 0, ch = 0;
        computePageFittedSize(p, cw, ch);
        remH += static_cast<float>(ch);
        if (p + 1 < state_.totalPages) remH += static_cast<float>(verticalGap_);
        if (p + 1 == state_.totalPages) {
            hitEnd = true;
            break;
        }
        if (remH >= verticalOffset_ + static_cast<float>(vh) + 64.0f) break;
    }
    if (hitEnd) {
        float maxOff = std::max(0.0f, remH - static_cast<float>(vh));
        if (verticalOffset_ > maxOff) verticalOffset_ = maxOff;
    }
}

void ReaderScreen::scrollVerticalBy(float deltaY) {
    if (!doc_ || state_.totalPages <= 0) return;
    verticalOffset_ += deltaY;
    normalizeVerticalScroll();
}

void ReaderScreen::cyclePageLayout() {
    int n = static_cast<int>(PageLayout::Count);
    state_.layout = static_cast<PageLayout>((static_cast<int>(state_.layout) + 1) % n);
    resetView();
    if (doc_ && doc_->isReflowable()) {
        applyReflowLayout(true);
    } else {
        needPreload_ = true;
    }
    stateDirty_ = true;
    setToast(std::string(tr("View: ", "Vista: ", "Modo: ")) + pageLayoutName(state_.layout));
}

void ReaderScreen::computeFittedRect(int texW, int texH, int& outW, int& outH) const {
    if (texW <= 0 || texH <= 0) { outW = outH = 0; return; }
    int vw = LOGICAL_W, vh = LOGICAL_H;
    computeViewportSize(vw, vh);
    if (state_.layout == PageLayout::Double) vw = (vw - 8) / 2;

    float scale = 1.0f;
    switch (state_.fitMode) {
        case FitMode::FitWidth:  scale = static_cast<float>(vw) / texW; break;
        case FitMode::FitHeight: scale = static_cast<float>(vh) / texH; break;
        case FitMode::Original:  scale = 1.0f; break;
        case FitMode::FitPage:
        default:                 scale = std::min(static_cast<float>(vw) / texW, static_cast<float>(vh) / texH); break;
    }
    scale *= zoom_;
    outW = std::max(1, static_cast<int>(texW * scale));
    outH = std::max(1, static_cast<int>(texH * scale));
}

void ReaderScreen::clampPan(int contentW, int contentH) {
    int vw = LOGICAL_W, vh = LOGICAL_H;
    computeViewportSize(vw, vh);
    float maxX = std::max(0.0f, (contentW - vw) * 0.5f);
    float maxY = std::max(0.0f, (contentH - vh) * 0.5f);
    panX_ = std::clamp(panX_, -maxX, maxX);
    panY_ = std::clamp(panY_, -maxY, maxY);
}

int ReaderScreen::settingsItemCount() const {
    return (doc_ && doc_->isReflowable()) ? 15 : 12;
}

ReaderAction ReaderScreen::handleSettingsInput(const InputState& in, ConfigStore& config, AeroRenderer& renderer) {
    int count = settingsItemCount();
    const int visibleRows = 9;

    if (in.isDown(Button::B) || in.isDown(Button::Y)) {
        drawer_ = ReaderDrawer::None;
        syncStateToConfig(config);
        config.save();
        return ReaderAction::None;
    }
    if (in.isRepeat(Button::Up)) settingsCursor_ = (settingsCursor_ + count - 1) % count;
    if (in.isRepeat(Button::Down)) settingsCursor_ = (settingsCursor_ + 1) % count;

    // Touch tap inside settings drawer (right side: x=760..1260, y=90..660)
    int dir = 0;
    bool activate = in.isDown(Button::A);
    if (in.isRepeat(Button::Left)) dir = -1;
    if (in.isRepeat(Button::Right)) dir = 1;

    if (in.tapped) {
        Rect panel{ 750, 86, 510, 560 };
        if (!panel.contains(in.touchX, in.touchY)) {
            drawer_ = ReaderDrawer::None;
            syncStateToConfig(config);
            config.save();
            return ReaderAction::None;
        }
        int row = (in.touchY - 150) / 52 + settingsScroll_;
        if (row >= 0 && row < count && in.touchY >= 150 && in.touchY < 150 + visibleRows * 52) {
            settingsCursor_ = row;
            dir = (in.touchX < panel.x + panel.w / 2) ? -1 : 1;
            activate = true;
        }
    }

    if (settingsCursor_ < settingsScroll_) settingsScroll_ = settingsCursor_;
    if (settingsCursor_ >= settingsScroll_ + visibleRows) settingsScroll_ = settingsCursor_ - visibleRows + 1;

    if (dir == 0 && !activate) return ReaderAction::None;
    int step = (dir != 0) ? dir : 1;

    bool reflow = (doc_ && doc_->isReflowable());
    int idx = settingsCursor_;
    ReaderAction action = ReaderAction::None;

    if (idx == 0) {
        int n = static_cast<int>(ReadingTheme::Count);
        state_.readingTheme = static_cast<ReadingTheme>((static_cast<int>(state_.readingTheme) + step + n) % n);
        clearPageCache();
        needPreload_ = true;
    } else if (idx == 1) {
        int n = static_cast<int>(FitMode::Count);
        state_.fitMode = static_cast<FitMode>((static_cast<int>(state_.fitMode) + step + n) % n);
        resetView();
        ++layoutEpoch_;
        clearPageCache();
        needPreload_ = true;
    } else if (idx == 2) {
        int n = static_cast<int>(PageLayout::Count);
        state_.layout = static_cast<PageLayout>((static_cast<int>(state_.layout) + step + n) % n);
        resetView();
        if (reflow) applyReflowLayout(true);
    } else if (idx == 3) {
        state_.mangaMode = !state_.mangaMode;
    } else if (idx == 4) {
        state_.rotation = (state_.rotation + (step > 0 ? 90 : 270)) % 360;
        resetView();
        ++layoutEpoch_;
        clearPageCache();
        if (reflow) applyReflowLayout(true);
        else needPreload_ = true;
    } else if (idx == 5) {
        zoom_ = std::clamp(zoom_ + step * 0.25f, 0.75f, 3.5f);
        if (zoom_ <= 1.0f) { panX_ = 0.0f; panY_ = 0.0f; }
    } else if (idx == 6) {
        config.settings.dimmerPercent = std::clamp(config.settings.dimmerPercent + step * 5, 0, 75);
    } else if (idx == 7) {
        config.settings.warmthPercent = std::clamp(config.settings.warmthPercent + step * 5, 0, 70);
    } else if (reflow && idx == 8) {
        state_.epubFontSize = std::clamp(state_.epubFontSize + step * 2.0f, 12.0f, 34.0f);
        applyReflowLayout(true);
    } else if (reflow && idx == 9) {
        state_.epubMargin = std::clamp(state_.epubMargin + step * 6, 10, 76);
        applyReflowLayout(true);
    } else if (reflow && idx == 10) {
        state_.epubLineHeight = std::clamp(state_.epubLineHeight + step * 0.1f, 1.15f, 2.05f);
        applyReflowLayout(true);
    } else {
        int base = reflow ? 11 : 8;
        if (idx == base + 0) {
            config.settings.showStatusBarInReader = !config.settings.showStatusBarInReader;
        } else if (idx == base + 1) {
            int n = static_cast<int>(AeroThemeId::Count);
            config.settings.aeroTheme = static_cast<AeroThemeId>((static_cast<int>(config.settings.aeroTheme) + step + n) % n);
            renderer.setTheme(config.settings.aeroTheme);
            action = ReaderAction::ThemeChanged;
        } else if (idx == base + 2) {
            state_.favorite = !state_.favorite;
            setToast(state_.favorite ? tr("Added to favorites", "Añadido a favoritos", "Adicionado aos favoritos")
                                     : tr("Removed from favorites", "Quitado de favoritos", "Removido dos favoritos"));
        } else if (idx == base + 3) {
            toggleBookmarkHere();
        }
    }

    stateDirty_ = true;
    return action;
}

void ReaderScreen::handleTocInput(const InputState& in) {
    int count = static_cast<int>(toc_.size());
    const int visibleRows = 10;
    if (in.isDown(Button::B) || in.isDown(Button::L)) {
        drawer_ = ReaderDrawer::None;
        return;
    }
    if (in.tapped && !Rect{ 24, 86, 520, 560 }.contains(in.touchX, in.touchY)) {
        drawer_ = ReaderDrawer::None;
        return;
    }
    if (count == 0) return;

    if (in.isRepeat(Button::Up)) tocCursor_ = (tocCursor_ + count - 1) % count;
    if (in.isRepeat(Button::Down)) tocCursor_ = (tocCursor_ + 1) % count;
    if (in.isDown(Button::A)) {
        goToPage(toc_[tocCursor_].page);
        drawer_ = ReaderDrawer::None;
        hudVisible_ = false;
        return;
    }
    if (in.tapped) {
        Rect panel{ 24, 86, 520, 560 };
        if (!panel.contains(in.touchX, in.touchY)) {
            drawer_ = ReaderDrawer::None;
            return;
        }
        int row = (in.touchY - 148) / 46 + tocScroll_;
        if (row >= 0 && row < count && in.touchY >= 148 && in.touchY < 148 + visibleRows * 46) {
            goToPage(toc_[row].page);
            drawer_ = ReaderDrawer::None;
            hudVisible_ = false;
            return;
        }
    }
    if (tocCursor_ < tocScroll_) tocScroll_ = tocCursor_;
    if (tocCursor_ >= tocScroll_ + visibleRows) tocScroll_ = tocCursor_ - visibleRows + 1;
}

void ReaderScreen::handleBookmarksInput(const InputState& in, ConfigStore& config) {
    int count = static_cast<int>(state_.bookmarks.size()) + 1; // row 0 = add/toggle
    const int visibleRows = 10;
    if (in.isDown(Button::B)) {
        drawer_ = ReaderDrawer::None;
        return;
    }
    if (in.isRepeat(Button::Up)) bmCursor_ = (bmCursor_ + count - 1) % count;
    if (in.isRepeat(Button::Down)) bmCursor_ = (bmCursor_ + 1) % count;

    auto activateRow = [&](int row) {
        if (row == 0) {
            toggleBookmarkHere();
            syncStateToConfig(config);
            config.save();
        } else if (row - 1 < static_cast<int>(state_.bookmarks.size())) {
            goToPage(state_.bookmarks[row - 1].page);
            drawer_ = ReaderDrawer::None;
            hudVisible_ = false;
        }
    };

    if (in.isDown(Button::A)) {
        activateRow(bmCursor_);
    } else if (in.isDown(Button::X) && bmCursor_ > 0 && bmCursor_ - 1 < static_cast<int>(state_.bookmarks.size())) {
        state_.bookmarks.erase(state_.bookmarks.begin() + (bmCursor_ - 1));
        bmCursor_ = std::max(0, bmCursor_ - 1);
        stateDirty_ = true;
        syncStateToConfig(config);
        config.save();
        setToast(tr("Bookmark removed", "Marcador eliminado", "Marcador removido"));
    }

    if (in.tapped) {
        Rect panel{ 24, 86, 500, 560 };
        if (!panel.contains(in.touchX, in.touchY)) {
            drawer_ = ReaderDrawer::None;
            return;
        }
        int row = (in.touchY - 148) / 46 + bmScroll_;
        if (row >= 0 && row < count && in.touchY >= 148 && in.touchY < 148 + visibleRows * 46) {
            bmCursor_ = row;
            activateRow(row);
        }
    }
    if (bmCursor_ < bmScroll_) bmScroll_ = bmCursor_;
    if (bmCursor_ >= bmScroll_ + visibleRows) bmScroll_ = bmCursor_ - visibleRows + 1;
}

ReaderAction ReaderScreen::update(float dt, const InputState& in, ConfigStore& config, AeroRenderer& renderer) {
    if (!doc_) return ReaderAction::Close;
    ++frameTick_;

    // Track reading time & periodic autosave
    readTimerAccum_ += dt;
    if (readTimerAccum_ >= 5.0f) {
        state_.readSeconds += static_cast<int64_t>(readTimerAccum_);
        readTimerAccum_ = 0.0f;
        stateDirty_ = true;
    }
    autoSaveAccum_ += dt;
    if (autoSaveAccum_ >= 15.0f && stateDirty_) {
        autoSaveAccum_ = 0.0f;
        syncStateToConfig(config);
        config.save();
    }

    // Active drawer consumes input
    if (drawer_ == ReaderDrawer::Settings) {
        return handleSettingsInput(in, config, renderer);
    }
    if (drawer_ == ReaderDrawer::Toc) {
        handleTocInput(in);
        return ReaderAction::None;
    }
    if (drawer_ == ReaderDrawer::Bookmarks) {
        handleBookmarksInput(in, config);
        return ReaderAction::None;
    }

    // Quick exit / close HUD
    if (in.isDown(Button::B)) {
        if (hudVisible_) {
            hudVisible_ = false;
            return ReaderAction::None;
        }
        return ReaderAction::Close;
    }

    // Toggle HUD & drawers
    if (in.isDown(Button::X) || in.isDown(Button::A)) {
        hudVisible_ = !hudVisible_;
    }
    if (in.isDown(Button::Y)) {
        hudVisible_ = true;
        drawer_ = ReaderDrawer::Settings;
        return ReaderAction::None;
    }
    if (in.isDown(Button::Minus)) {
        toggleBookmarkHere();
        syncStateToConfig(config);
        config.save();
    }
    if (in.isDown(Button::StickL)) {
        rotateNext();
    }
    if (in.isDown(Button::StickR)) {
        resetView();
        setToast(tr("Zoom reset", "Zoom restablecido", "Zoom redefinido"));
    }

    // Zoom with ZL/ZR and pinch
    if (in.isDown(Button::ZR)) {
        zoom_ = std::clamp(zoom_ + 0.25f, 0.75f, 3.5f);
    }
    if (in.isDown(Button::ZL)) {
        zoom_ = std::clamp(zoom_ - 0.25f, 0.75f, 3.5f);
        if (zoom_ <= 1.0f) { panX_ = 0.0f; panY_ = 0.0f; }
    }
    if (in.pinching) {
        zoom_ = std::clamp(zoom_ + in.pinchDelta * 1.6f, 0.75f, 3.5f);
        if (zoom_ <= 1.0f) { panX_ = 0.0f; panY_ = 0.0f; }
    }

    // HUD touch buttons & scrubber
    if (hudVisible_) {
        if (in.touchDown && Rect{SCRUB_RECT.x - 16, SCRUB_RECT.y - 16, SCRUB_RECT.w + 32, SCRUB_RECT.h + 32}.contains(in.touchX, in.touchY)) {
            scrubbing_ = true;
        }
        if (scrubbing_) {
            if (in.touching && state_.totalPages > 1) {
                float t = std::clamp(static_cast<float>(in.touchX - SCRUB_RECT.x) / SCRUB_RECT.w, 0.0f, 1.0f);
                goToPage(static_cast<int>(t * (state_.totalPages - 1) + 0.5f));
            } else if (in.touchUp) {
                scrubbing_ = false;
            }
            return ReaderAction::None;
        }

        if (in.tapped) {
            Rect btnStar{ LOGICAL_W - 255, 16, 44, 42 };

            if (HUD_BTN_TOC.contains(in.touchX, in.touchY)) { drawer_ = ReaderDrawer::Toc; return ReaderAction::None; }
            if (HUD_BTN_BM.contains(in.touchX, in.touchY)) { drawer_ = ReaderDrawer::Bookmarks; return ReaderAction::None; }
            if (HUD_BTN_LAYOUT.contains(in.touchX, in.touchY)) { cyclePageLayout(); return ReaderAction::None; }
            if (HUD_BTN_ROT.contains(in.touchX, in.touchY)) { rotateNext(); return ReaderAction::None; }
            if (HUD_BTN_SET.contains(in.touchX, in.touchY)) { drawer_ = ReaderDrawer::Settings; return ReaderAction::None; }
            if (HUD_BTN_CLOSE.contains(in.touchX, in.touchY)) { return ReaderAction::Close; }
            if (btnStar.contains(in.touchX, in.touchY)) {
                toggleBookmarkHere();
                syncStateToConfig(config);
                config.save();
                return ReaderAction::None;
            }
            if (in.touchY > TOP_BAR_H && in.touchY < LOGICAL_H - BOT_BAR_H) {
                hudVisible_ = false;
                return ReaderAction::None;
            }
        }
    }

    int vw = LOGICAL_W, vh = LOGICAL_H;
    computeViewportSize(vw, vh);
    verticalGap_ = std::clamp(config.settings.verticalPageGap, 0, 40);
    int lrSign = config.settings.invertLR ? -1 : 1;

    // When HUD is visible, L/R open TOC/Bookmarks for effortless controller-only access
    if (hudVisible_) {
        if (in.isDown(Button::L)) { drawer_ = ReaderDrawer::Toc; return ReaderAction::None; }
        if (in.isDown(Button::R)) { drawer_ = ReaderDrawer::Bookmarks; return ReaderAction::None; }
    } else if (state_.layout == PageLayout::Vertical) {
        int vSign = config.settings.invertVerticalControls ? -1 : 1;
        if (in.isDown(Button::R)) scrollVerticalBy(static_cast<float>(vh) * 0.82f * lrSign * vSign);
        if (in.isDown(Button::L)) scrollVerticalBy(-static_cast<float>(vh) * 0.82f * lrSign * vSign);
    } else {
        // L/R page stepping when reading
        int rtlStep = (state_.mangaMode ? -1 : 1) * lrSign;
        if (in.isDown(Button::R)) stepPage(rtlStep);
        if (in.isDown(Button::L)) stepPage(-rtlStep);
    }

    if (state_.layout == PageLayout::Vertical) {
        float scrollSpeed = static_cast<float>(std::clamp(config.settings.verticalScrollSpeed, 400, 1200)) * dt;
        float vSign = config.settings.invertVerticalControls ? -1.0f : 1.0f;
        float sx = (in.rightX + in.leftX) * scrollSpeed;
        float sy = (in.rightY + in.leftY) * scrollSpeed;

        if (in.isHeld(Button::Right)) sx += scrollSpeed;
        if (in.isHeld(Button::Left))  sx -= scrollSpeed;
        if (in.isHeld(Button::Down))  sy += scrollSpeed;
        if (in.isHeld(Button::Up))    sy -= scrollSpeed;

        float pageDx = 0.0f, pageDy = 0.0f;
        if (state_.rotation == 0)        { pageDx = sx;  pageDy = sy * vSign;  }
        else if (state_.rotation == 90)  { pageDx = sy;  pageDy = -sx * vSign; }
        else if (state_.rotation == 180) { pageDx = -sx; pageDy = -sy * vSign; }
        else                             { pageDx = -sy; pageDy = sx * vSign;  }

        // Touch drag always follows finger directly without invertVerticalControls
        if (in.touching && !hudVisible_ && !in.pinching) {
            float tx = -static_cast<float>(in.touchDeltaX);
            float ty = -static_cast<float>(in.touchDeltaY);
            if (state_.rotation == 0)        { pageDx += tx; pageDy += ty; }
            else if (state_.rotation == 90)  { pageDx += ty; pageDy -= tx; }
            else if (state_.rotation == 180) { pageDx -= tx; pageDy -= ty; }
            else                             { pageDx -= ty; pageDy += tx; }
        }

        panX_ -= pageDx;
        if (std::fabs(pageDy) > 0.01f) {
            scrollVerticalBy(pageDy);
        }

        int cw = 0, ch = 0;
        computePageFittedSize(state_.page, cw, ch);
        float maxX = std::max(0.0f, (static_cast<float>(cw) - static_cast<float>(vw)) * 0.5f);
        panX_ = std::clamp(panX_, -maxX, maxX);

        if (!hudVisible_ && in.tapped && config.settings.touchZonesEnabled) {
            float rx = static_cast<float>(in.touchX - LOGICAL_W / 2);
            float ry = static_cast<float>(in.touchY - LOGICAL_H / 2);
            float py = 0.0f;
            if (state_.rotation == 0)        py = ry;
            else if (state_.rotation == 90)  py = -rx;
            else if (state_.rotation == 180) py = -ry;
            else                             py = rx;
            float normY = py / std::max(1.0f, static_cast<float>(vh));
            if (normY < -0.24f) {
                scrollVerticalBy(-static_cast<float>(vh) * 0.78f);
            } else if (normY > 0.24f) {
                scrollVerticalBy(static_cast<float>(vh) * 0.78f);
            } else {
                hudVisible_ = true;
            }
        }
    } else {
        int rtl = state_.mangaMode ? -1 : 1;

        // Rotation-aware directional navigation
        int navX = 0, navY = 0;
        if (in.isDown(Button::Right) || in.swipeDirX < 0) navX += 1;
        if (in.isDown(Button::Left)  || in.swipeDirX > 0) navX -= 1;
        if (in.isDown(Button::Down)  || in.swipeDirY < 0) navY += 1;
        if (in.isDown(Button::Up)    || in.swipeDirY > 0) navY -= 1;

        int pageDir = 0;
        if (state_.rotation == 0)        pageDir = (navX != 0) ? navX : 0;
        else if (state_.rotation == 90)  pageDir = (navY != 0) ? navY : 0;
        else if (state_.rotation == 180) pageDir = (navX != 0) ? -navX : 0;
        else if (state_.rotation == 270) pageDir = (navY != 0) ? -navY : 0;

        // Smooth panning via right stick (or touch drag when zoomed)
        bool zoomedOrOverflow = (zoom_ > 1.02f || state_.fitMode == FitMode::FitWidth ||
                                 state_.fitMode == FitMode::FitHeight || state_.fitMode == FitMode::Original);
        float panSpeed = 620.0f * dt;
        float sx = in.rightX * panSpeed + (zoomedOrOverflow ? in.leftX * panSpeed : 0.0f);
        float sy = in.rightY * panSpeed + (zoomedOrOverflow ? in.leftY * panSpeed : 0.0f);

        if (zoomedOrOverflow && in.touching && !hudVisible_) {
            sx -= static_cast<float>(in.touchDeltaX);
            sy -= static_cast<float>(in.touchDeltaY);
        }

        // Rotate pan vector into page space
        if (state_.rotation == 0)        { panX_ -= sx; panY_ -= sy; }
        else if (state_.rotation == 90)  { panX_ -= sy; panY_ += sx; }
        else if (state_.rotation == 180) { panX_ += sx; panY_ += sy; }
        else if (state_.rotation == 270) { panX_ += sy; panY_ -= sx; }

        if (pageDir != 0 && !(zoomedOrOverflow && (in.swipeDirX != 0 || in.swipeDirY != 0))) {
            stepPage(pageDir * rtl);
        }

        // Rotation-aware touch tap zones when HUD is hidden
        if (!hudVisible_ && in.tapped && config.settings.touchZonesEnabled) {
            float rx = static_cast<float>(in.touchX - LOGICAL_W / 2);
            float ry = static_cast<float>(in.touchY - LOGICAL_H / 2);
            float px = 0.0f;
            if (state_.rotation == 0)        px = rx;
            else if (state_.rotation == 90)  px = ry;
            else if (state_.rotation == 180) px = -rx;
            else                             px = -ry;
            float normX = px / std::max(1.0f, static_cast<float>(vw));
            if (normX < -0.22f) {
                stepPage(-rtl);
            } else if (normX > 0.22f) {
                stepPage(rtl);
            } else {
                hudVisible_ = true;
            }
        }
    }

    // Gentle idle preload of next page
    if (needPreload_) {
        needPreload_ = false;
        int step = (state_.layout == PageLayout::Double) ? 2 : 1;
        if (state_.page + step < state_.totalPages) {
            getOrRenderPage(state_.page + step, renderer);
        }
        if (state_.layout == PageLayout::Double && state_.page + 1 < state_.totalPages) {
            getOrRenderPage(state_.page + 1, renderer);
        } else if (state_.layout == PageLayout::Vertical && !lowMem_ && state_.page + 2 < state_.totalPages) {
            getOrRenderPage(state_.page + 2, renderer);
        }
    }

    return ReaderAction::None;
}

void ReaderScreen::render(AeroRenderer& renderer, const AppSettings& settings, const SystemInfo& sys) {
    ReadingPalette rp = getReadingPalette(state_.readingTheme);
    renderer.drawRectFilled({0, 0, LOGICAL_W, LOGICAL_H}, rp.viewportBg);

    if (doc_) {
        auto drawPageRotated = [&](CachedPage* cp, int cx, int cy, int dw, int dh) {
            if (!cp || !cp->tex) return;
            // Texture is already software-rotated to state_.rotation inside getOrRenderPage
            int sw = (state_.rotation == 90 || state_.rotation == 270) ? dh : dw;
            int sh = (state_.rotation == 90 || state_.rotation == 270) ? dw : dh;
            SDL_Rect dst{ cx - sw / 2, cy - sh / 2, sw, sh };
            SDL_RenderCopy(renderer.raw(), cp->tex, nullptr, &dst);
        };

        auto pageOffsetToScreen = [&](float ox, float oy, int& sx, int& sy) {
            if (state_.rotation == 0)        { sx = static_cast<int>(ox); sy = static_cast<int>(oy); }
            else if (state_.rotation == 90)  { sx = static_cast<int>(-oy); sy = static_cast<int>(ox); }
            else if (state_.rotation == 180) { sx = static_cast<int>(-ox); sy = static_cast<int>(-oy); }
            else                             { sx = static_cast<int>(oy); sy = static_cast<int>(-ox); }
        };

        if (state_.layout == PageLayout::Vertical) {
            normalizeVerticalScroll();
            int vw = LOGICAL_W, vh = LOGICAL_H;
            computeViewportSize(vw, vh);

            int anchorW = 0, anchorH = 0;
            computePageFittedSize(state_.page, anchorW, anchorH);
            float maxX = std::max(0.0f, (static_cast<float>(anchorW) - static_cast<float>(vw)) * 0.5f);
            panX_ = std::clamp(panX_, -maxX, maxX);

            float halfH = static_cast<float>(vh) * 0.5f;
            float curTop = -halfH - verticalOffset_;

            // Draw preceding page edge if visible
            if (curTop > -halfH && state_.page > 0) {
                CachedPage* prev = getOrRenderPage(state_.page - 1, renderer);
                int pw = 0, ph = 0;
                if (prev) computeFittedRect(prev->origW, prev->origH, pw, ph);
                else computePageFittedSize(state_.page - 1, pw, ph);
                float cy = curTop - static_cast<float>(verticalGap_) - ph * 0.5f;
                int sx, sy;
                pageOffsetToScreen(panX_, cy, sx, sy);
                drawPageRotated(prev, LOGICAL_W / 2 + sx, LOGICAL_H / 2 + sy, pw, ph);
            }

            // Draw visible stacked pages
            for (int pIdx = state_.page; pIdx < state_.totalPages && curTop < halfH + 32.0f; ++pIdx) {
                CachedPage* cp = getOrRenderPage(pIdx, renderer);
                int dw = 0, dh = 0;
                if (cp) computeFittedRect(cp->origW, cp->origH, dw, dh);
                else computePageFittedSize(pIdx, dw, dh);
                float cy = curTop + dh * 0.5f;
                int sx, sy;
                pageOffsetToScreen(panX_, cy, sx, sy);
                if (cp) {
                    drawPageRotated(cp, LOGICAL_W / 2 + sx, LOGICAL_H / 2 + sy, dw, dh);
                }
                curTop += static_cast<float>(dh + verticalGap_);
            }
        } else if (state_.layout == PageLayout::Double && state_.page + 1 < state_.totalPages) {
            int firstIdx = state_.page;
            int secondIdx = state_.page + 1;
            int leftIdx = state_.mangaMode ? secondIdx : firstIdx;
            int rightIdx = state_.mangaMode ? firstIdx : secondIdx;

            CachedPage* pL = getOrRenderPage(leftIdx, renderer);
            CachedPage* pR = getOrRenderPage(rightIdx, renderer);
            int lw = 0, lh = 0, rw = 0, rh = 0;
            if (pL) computeFittedRect(pL->origW, pL->origH, lw, lh);
            if (pR) computeFittedRect(pR->origW, pR->origH, rw, rh);
            int totalW = lw + rw + 8;
            int maxH = std::max(lh, rh);
            clampPan(totalW, maxH);

            int sxL, syL, sxR, syR;
            pageOffsetToScreen(panX_ - (rw + 8) * 0.5f, panY_, sxL, syL);
            pageOffsetToScreen(panX_ + (lw + 8) * 0.5f, panY_, sxR, syR);
            drawPageRotated(pL, LOGICAL_W / 2 + sxL, LOGICAL_H / 2 + syL, lw, lh);
            drawPageRotated(pR, LOGICAL_W / 2 + sxR, LOGICAL_H / 2 + syR, rw, rh);
        } else {
            CachedPage* p = getOrRenderPage(state_.page, renderer);
            if (p) {
                int dw = 0, dh = 0;
                computeFittedRect(p->origW, p->origH, dw, dh);
                clampPan(dw, dh);
                int sx, sy;
                pageOffsetToScreen(panX_, panY_, sx, sy);
                drawPageRotated(p, LOGICAL_W / 2 + sx, LOGICAL_H / 2 + sy, dw, dh);
            } else {
                renderer.drawText(tr("Could not render this page.",
                                     "No se pudo renderizar esta página.",
                                     "Não foi possível renderizar esta página."),
                                  LOGICAL_W / 2, LOGICAL_H / 2 - 14,
                                  24, {220, 80, 80, 255}, true, TextAlign::Center);
            }
        }
    }

    // Optional warm light / blue-light filter
    if (settings.warmthPercent > 0) {
        uint8_t wa = static_cast<uint8_t>(std::clamp(settings.warmthPercent, 0, 70) * 145 / 100);
        renderer.drawRectFilled({0, 0, LOGICAL_W, LOGICAL_H}, {255, 162, 56, wa});
    }

    // Optional software screen dimmer
    if (settings.dimmerPercent > 0) {
        uint8_t a = static_cast<uint8_t>(std::clamp(settings.dimmerPercent, 0, 75) * 255 / 100);
        renderer.drawRectFilled({0, 0, LOGICAL_W, LOGICAL_H}, {0, 0, 0, a});
    }

    // Minimal corner pill when HUD is hidden
    if (!hudVisible_ && settings.showStatusBarInReader && state_.totalPages > 0) {
        char info[96];
        int pct = (state_.totalPages > 1) ? (state_.page * 100) / (state_.totalPages - 1) : 100;
        std::snprintf(info, sizeof(info), "%d / %d (%d%%)   %s   %d%%%s",
                      state_.page + 1, state_.totalPages, pct,
                      sys.clockText.c_str(), sys.batteryPercent, sys.charging ? "+" : "");
        int tw = renderer.measureTextWidth(info, 15, true);
        Rect pill{ LOGICAL_W - tw - 38, LOGICAL_H - 38, tw + 26, 28 };
        renderer.drawGlossyBox(pill, 14, {8, 36, 64, 150}, {4, 20, 38, 175}, {180, 238, 255, 130}, 0.5f, false);
        renderer.drawText(info, pill.x + pill.w / 2, pill.y + 4, 15, {242, 252, 255, 235},
                          true, TextAlign::Center, true, {0, 0, 0, 140});
    }

    if (hudVisible_) {
        renderHud(renderer, sys);
    }
    if (drawer_ == ReaderDrawer::Settings) {
        renderSettingsDrawer(renderer, settings);
    } else if (drawer_ == ReaderDrawer::Toc) {
        renderTocDrawer(renderer);
    } else if (drawer_ == ReaderDrawer::Bookmarks) {
        renderBookmarksDrawer(renderer);
    }
}

void ReaderScreen::renderHud(AeroRenderer& renderer, const SystemInfo& sys) {
    // Top Aero glass bar
    renderer.drawGlassPanel({ 14, 10, LOGICAL_W - 28, TOP_BAR_H - 8 }, 20, true, false, 0.9f);
    int topCY = 10 + (TOP_BAR_H - 8) / 2;
    std::string title = renderer.truncateText(displayTitle_, 700, 22, true);
    renderer.drawTextCenteredY(title, 36, topCY, 22, {248, 253, 255, 255}, true, TextAlign::Left, true, {0, 12, 28, 180});

    int badgeX = 760;
    if (state_.layout == PageLayout::Vertical) {
        renderer.drawBadge(badgeX, 29, "VERTICAL", {0, 168, 132, 255}, 13);
        badgeX += 96;
    } else if (state_.layout == PageLayout::Double) {
        renderer.drawBadge(badgeX, 29, tr("DOUBLE", "DOBLE", "DUPLA"), {64, 132, 218, 255}, 13);
        badgeX += 80;
    }
    if (state_.rotation != 0) {
        char rb[16];
        std::snprintf(rb, sizeof(rb), "%d°", state_.rotation);
        renderer.drawBadge(badgeX, 29, rb, {118, 92, 214, 255}, 13);
        badgeX += 58;
    }
    if (state_.mangaMode) {
        renderer.drawBadge(badgeX, 29, "MANGA", {0, 156, 212, 255}, 13);
    }

    renderer.drawStar(LOGICAL_W - 233, 42, 16, hasBookmarkOnCurrent());
    renderer.drawSystemStatus(LOGICAL_W - 36, 42, sys, true);

    // Bottom Aero glass bar
    renderer.drawGlassPanel({ 14, LOGICAL_H - BOT_BAR_H, LOGICAL_W - 28, BOT_BAR_H - 10 }, 22, true, false, 0.9f);

    float frac = (state_.totalPages > 1)
                 ? static_cast<float>(state_.page) / static_cast<float>(state_.totalPages - 1)
                 : 1.0f;
    renderer.drawProgressBar(SCRUB_RECT, frac);

    // Scrubber glossy knob
    int kx = SCRUB_RECT.x + static_cast<int>(SCRUB_RECT.w * frac);
    renderer.drawGlossyBox({kx - 12, SCRUB_RECT.y - 4, 24, SCRUB_RECT.h + 8}, 12,
                           {255, 255, 255, 255}, {140, 232, 255, 255}, {0, 168, 230, 255}, 1.0f, true, 2);

    char leftPg[32], rightPg[32];
    std::snprintf(leftPg, sizeof(leftPg), "%d", state_.page + 1);
    std::snprintf(rightPg, sizeof(rightPg), "%d · %d%%", state_.totalPages, static_cast<int>(frac * 100.0f + 0.5f));
    int scrubCY = SCRUB_RECT.y + SCRUB_RECT.h / 2;
    renderer.drawTextCenteredY(leftPg, SCRUB_RECT.x - 14, scrubCY, 17, {240, 252, 255, 255}, true, TextAlign::Right);
    renderer.drawTextCenteredY(rightPg, SCRUB_RECT.x + SCRUB_RECT.w + 14, scrubCY, 17, {240, 252, 255, 255}, true, TextAlign::Left);

    IconId layIcon = (state_.layout == PageLayout::Vertical) ? IconId::ScrollVertical
                   : (state_.layout == PageLayout::Double ? IconId::DoublePage : IconId::SinglePage);
    char rotBuf[16];
    std::snprintf(rotBuf, sizeof(rotBuf), "%d°", state_.rotation);

    renderer.drawIconPillButton(HUD_BTN_TOC, IconId::List, tr("Index", "Índice", "Índice"), drawer_ == ReaderDrawer::Toc, false, 16, true, "L");
    renderer.drawIconPillButton(HUD_BTN_BM, IconId::Bookmark, tr("Marks", "Marc.", "Marc."), drawer_ == ReaderDrawer::Bookmarks, false, 16, true, "R");
    renderer.drawIconPillButton(HUD_BTN_LAYOUT, layIcon, pageLayoutName(state_.layout), false, state_.layout == PageLayout::Vertical, 16, true);
    renderer.drawIconPillButton(HUD_BTN_ROT, IconId::Rotate, rotBuf, false, state_.rotation != 0, 16, true, "L3");
    renderer.drawIconPillButton(HUD_BTN_SET, IconId::Sliders, tr("Settings", "Ajustes", "Ajustes"), drawer_ == ReaderDrawer::Settings, false, 16, true, "Y");
    renderer.drawIconPillButton(HUD_BTN_CLOSE, IconId::Close, tr("Exit", "Salir", "Sair"), false, false, 16, true, "B");
}

void ReaderScreen::renderSettingsDrawer(AeroRenderer& renderer, const AppSettings& settings) {
    Rect panel{ 750, 86, 510, 560 };
    renderer.drawGlassPanel(panel, 22, true, false, 0.85f);
    renderer.drawIcon(IconId::Sliders, panel.x + 36, panel.y + 31, 22, {255, 255, 255, 255});
    renderer.drawTextCenteredY(tr("Reading", "Lectura", "Leitura"), panel.x + 56, panel.y + 31, 23,
                               {255, 255, 255, 255}, true, TextAlign::Left, true, {0, 12, 28, 180});
    renderer.drawDivider(panel.x + 20, panel.y + 54, panel.w - 40, true);

    bool reflow = (doc_ && doc_->isReflowable());
    struct DrawerRow { IconId icon; std::string label; std::string value; };
    std::vector<DrawerRow> rows;
    char buf[48];
    const char* yes = tr("Yes", "Sí", "Sim");
    const char* no  = tr("No", "No", "Não");

    rows.push_back({IconId::Palette, tr("Theme", "Tema", "Tema"), readingThemeName(state_.readingTheme)});
    rows.push_back({IconId::Image, tr("Fit", "Ajuste", "Ajuste"), fitModeName(state_.fitMode)});
    rows.push_back({state_.layout == PageLayout::Vertical ? IconId::ScrollVertical : IconId::SinglePage,
                    tr("View", "Vista", "Modo"), pageLayoutName(state_.layout)});
    rows.push_back({IconId::Comic, "Manga RTL", state_.mangaMode ? yes : no});
    std::snprintf(buf, sizeof(buf), "%d°", state_.rotation);
    rows.push_back({IconId::Rotate, tr("Rotation", "Rotación", "Rotação"), buf});
    std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(zoom_ * 100.0f + 0.5f));
    rows.push_back({IconId::Sliders, "Zoom", buf});
    std::snprintf(buf, sizeof(buf), "%d%%", settings.dimmerPercent);
    rows.push_back({IconId::Clock, tr("Dimmer", "Atenuador", "Escurecer"), buf});
    std::snprintf(buf, sizeof(buf), "%d%%", settings.warmthPercent);
    rows.push_back({IconId::Palette, tr("Warm light", "Luz cálida", "Luz quente"), buf});

    if (reflow) {
        std::snprintf(buf, sizeof(buf), "%.0f pt", state_.epubFontSize);
        rows.push_back({IconId::Book, tr("Font size", "Letra", "Fonte"), buf});
        std::snprintf(buf, sizeof(buf), "%d px", state_.epubMargin);
        rows.push_back({IconId::Grid, tr("Margins", "Márgenes", "Margens"), buf});
        std::snprintf(buf, sizeof(buf), "%.2f", state_.epubLineHeight);
        rows.push_back({IconId::List, tr("Line height", "Interlineado", "Entrelinhas"), buf});
    }

    rows.push_back({IconId::Info, tr("Mini bar", "Barra mini", "Barra mini"), settings.showStatusBarInReader ? yes : no});
    rows.push_back({IconId::Palette, tr("UI Theme", "Tema UI", "Tema UI"), aeroThemeName(settings.aeroTheme)});
    rows.push_back({IconId::Star, tr("Favorite", "Favorito", "Favorito"), state_.favorite ? yes : no});
    rows.push_back({IconId::Bookmark, tr("Bookmark", "Marcador", "Marcador"),
                    hasBookmarkOnCurrent() ? tr("Remove", "Quitar", "Remover") : tr("Save", "Guardar", "Salvar")});

    const int visibleRows = 9;
    for (int i = 0; i < visibleRows; ++i) {
        int idx = settingsScroll_ + i;
        if (idx >= static_cast<int>(rows.size())) break;
        Rect rr{ panel.x + 18, 150 + i * 52, panel.w - 36, 44 };
        bool sel = (idx == settingsCursor_);
        if (sel) {
            const AeroPalette& p = renderer.palette();
            renderer.drawGlossyBox(rr, 14, p.accentTop, p.accentBottom, p.accentBorder, 0.95f, false);
        } else {
            renderer.drawGlossyBox(rr, 14, {22, 68, 112, 130}, {12, 42, 74, 145}, {150, 225, 255, 80}, 0.5f, false);
        }
        renderer.drawIcon(rows[idx].icon, rr.x + 24, rr.y + rr.h / 2, 18, {250, 254, 255, 240});
        renderer.drawTextCenteredY(rows[idx].label, rr.x + 44, rr.y + rr.h / 2, 17, {250, 254, 255, 255}, sel);
        renderer.drawTextCenteredY(rows[idx].value, rr.x + rr.w - 16, rr.y + rr.h / 2, 17,
                                   sel ? Color{255, 255, 255, 255} : Color{165, 238, 255, 255},
                                   true, TextAlign::Right);
    }

    int fx = panel.x + 86;
    int fy = panel.y + panel.h - 20;
    fx += renderer.drawButtonGlyph(fx, fy, "◀▶", true) + 6;
    renderer.drawTextCenteredY(tr("Change", "Cambiar", "Alterar"), fx, fy, 14, {210, 240, 255, 230});
    fx += 78;
    fx += renderer.drawButtonGlyph(fx, fy, "A", true) + 6;
    renderer.drawTextCenteredY(tr("Toggle", "Alternar", "Alternar"), fx, fy, 14, {210, 240, 255, 230});
    fx += 78;
    fx += renderer.drawButtonGlyph(fx, fy, "B", true) + 6;
    renderer.drawTextCenteredY(tr("Close", "Cerrar", "Fechar"), fx, fy, 14, {210, 240, 255, 230});
}

void ReaderScreen::renderTocDrawer(AeroRenderer& renderer) {
    Rect panel{ 24, 86, 520, 560 };
    renderer.drawGlassPanel(panel, 22, true, false, 0.85f);
    renderer.drawIcon(IconId::List, panel.x + 36, panel.y + 31, 22, {255, 255, 255, 255});
    renderer.drawTextCenteredY(tr("Index", "Índice", "Índice"), panel.x + 56, panel.y + 31, 23,
                               {255, 255, 255, 255}, true, TextAlign::Left, true, {0, 12, 28, 180});
    renderer.drawDivider(panel.x + 20, panel.y + 54, panel.w - 40, true);

    if (toc_.empty()) {
        renderer.drawText(tr("No table of contents", "Sin índice de capítulos", "Sem sumário"),
                          panel.x + panel.w / 2, panel.y + 240,
                          19, {210, 238, 252, 220}, false, TextAlign::Center);
        return;
    }

    const int visibleRows = 10;
    for (int i = 0; i < visibleRows; ++i) {
        int idx = tocScroll_ + i;
        if (idx >= static_cast<int>(toc_.size())) break;
        const TocEntry& e = toc_[idx];
        Rect rr{ panel.x + 18, 148 + i * 46, panel.w - 36, 40 };
        bool sel = (idx == tocCursor_);
        if (sel) {
            const AeroPalette& p = renderer.palette();
            renderer.drawGlossyBox(rr, 12, p.accentTop, p.accentBottom, p.accentBorder, 0.95f, false);
        }
        int indent = e.depth * 18;
        std::string label = renderer.truncateText(e.title, rr.w - 92 - indent, 17, sel);
        renderer.drawText(label, rr.x + 14 + indent, rr.y + 9, 17, {248, 253, 255, 255}, sel);
        char pg[16];
        std::snprintf(pg, sizeof(pg), "%d", e.page + 1);
        renderer.drawText(pg, rr.x + rr.w - 14, rr.y + 9, 16, {170, 238, 255, 240}, true, TextAlign::Right);
    }

    renderer.drawText(tr("A go to chapter   •   B close", "A ir al capítulo   •   B cerrar", "A ir ao capítulo   •   B fechar"),
                      panel.x + panel.w / 2, panel.y + panel.h - 28, 15,
                      {195, 236, 255, 220}, false, TextAlign::Center);
}

void ReaderScreen::renderBookmarksDrawer(AeroRenderer& renderer) {
    Rect panel{ 24, 86, 500, 560 };
    renderer.drawGlassPanel(panel, 22, true, false, 0.85f);
    renderer.drawIcon(IconId::Bookmark, panel.x + 36, panel.y + 31, 22, {255, 255, 255, 255});
    renderer.drawTextCenteredY(tr("Bookmarks", "Marcadores", "Marcadores"), panel.x + 56, panel.y + 31, 23,
                               {255, 255, 255, 255}, true, TextAlign::Left, true, {0, 12, 28, 180});
    renderer.drawDivider(panel.x + 20, panel.y + 54, panel.w - 40, true);

    int total = static_cast<int>(state_.bookmarks.size()) + 1;
    const int visibleRows = 10;
    for (int i = 0; i < visibleRows; ++i) {
        int idx = bmScroll_ + i;
        if (idx >= total) break;
        Rect rr{ panel.x + 18, 148 + i * 46, panel.w - 36, 40 };
        bool sel = (idx == bmCursor_);
        if (sel) {
            const AeroPalette& p = renderer.palette();
            renderer.drawGlossyBox(rr, 12, p.accentTop, p.accentBottom, p.accentBorder, 0.95f, false);
        } else {
            renderer.drawGlossyBox(rr, 12, {22, 68, 112, 120}, {12, 42, 74, 140}, {150, 225, 255, 70}, 0.45f, false);
        }
        if (idx == 0) {
            std::string txt = hasBookmarkOnCurrent()
                ? tr("− Remove bookmark", "− Quitar marcador", "− Remover marcador")
                : tr("+ Add bookmark", "+ Guardar marcador", "+ Salvar marcador");
            renderer.drawTextCenteredY(txt, rr.x + rr.w / 2, rr.y + rr.h / 2, 17, {255, 255, 255, 255}, true, TextAlign::Center);
        } else {
            const Bookmark& bm = state_.bookmarks[idx - 1];
            renderer.drawStar(rr.x + 24, rr.y + 20, 10, true);
            renderer.drawTextCenteredY(bm.label, rr.x + 44, rr.y + rr.h / 2, 17, {248, 253, 255, 255}, sel);
            char pg[24];
            std::snprintf(pg, sizeof(pg), "%s %d", tr("Pg", "Pág", "Pág"), bm.page + 1);
            renderer.drawTextCenteredY(pg, rr.x + rr.w - 14, rr.y + rr.h / 2, 16, {170, 238, 255, 240}, true, TextAlign::Right);
        }
    }

    renderer.drawText(tr("A open   •   X delete   •   B close", "A abrir   •   X eliminar   •   B cerrar", "A abrir   •   X excluir   •   B fechar"),
                      panel.x + panel.w / 2, panel.y + panel.h - 28, 15,
                      {195, 236, 255, 220}, false, TextAlign::Center);
}

} // namespace vimo
