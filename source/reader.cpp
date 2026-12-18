#include "reader.hpp"
#include "document_factory.hpp"
#include "theme.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>

namespace vimo {

namespace fs = std::filesystem;

static constexpr int TOP_BAR_H = 74;
static constexpr int BOT_BAR_H = 118;
static constexpr Rect SCRUB_RECT = { 120, LOGICAL_H - 96, LOGICAL_W - 240, 22 };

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
    size_t maxPages = lowMem_ ? 3 : 6;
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
        // Keep comfortable reading column width in landscape single-page mode
        if (state_.layout == PageLayout::Single) {
            pageW = std::min(pageW, 820.0f);
        }
    }

    doc_->layout(pageW, pageH, state_.epubFontSize, state_.epubMargin, state_.epubLineHeight);
    state_.totalPages = doc_->pageCount();
    if (preserveRatio && state_.totalPages > 0) {
        state_.page = std::clamp(static_cast<int>(ratio * (state_.totalPages - 1) + 0.5f),
                                 0, state_.totalPages - 1);
    } else if (state_.totalPages > 0) {
        state_.page = std::clamp(state_.page, 0, state_.totalPages - 1);
    }
    ++layoutEpoch_;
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
    clearPageCache();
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
}

void ReaderScreen::goToPage(int page) {
    if (!doc_ || state_.totalPages <= 0) return;
    int clamped = std::clamp(page, 0, state_.totalPages - 1);
    if (clamped != state_.page) {
        state_.page = clamped;
        panX_ = 0.0f;
        panY_ = 0.0f;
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
    if (doc_ && doc_->isReflowable()) {
        applyReflowLayout(true);
    } else {
        needPreload_ = true;
    }
    stateDirty_ = true;
    char buf[48];
    std::snprintf(buf, sizeof(buf), "Rotación: %d°", state_.rotation);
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
            setToast("Marcador eliminado");
            return;
        }
    }
    Bookmark bm;
    bm.page = state_.page;
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Página %d", state_.page + 1);
    bm.label = buf;
    bm.createdAt = ConfigStore::currentTimestamp();
    state_.bookmarks.push_back(std::move(bm));
    std::sort(state_.bookmarks.begin(), state_.bookmarks.end(), [](const Bookmark& a, const Bookmark& b) {
        return a.page < b.page;
    });
    stateDirty_ = true;
    setToast("Marcador guardado");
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
        if (cp.zoomBucket == bucket && cp.theme == state_.readingTheme && cp.layoutEpoch == layoutEpoch_) {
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

    SDL_Texture* tex = renderer.createTextureFromRGBA(rp.rgba.data(), rp.width, rp.height);
    if (!tex) return nullptr;

    auto res = pageCache_.emplace(pageIndex, CachedPage{
        tex, rp.width, rp.height, bucket, state_.readingTheme, layoutEpoch_, frameTick_
    });
    prunePageCache();
    return &res.first->second;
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
    return (doc_ && doc_->isReflowable()) ? 14 : 11;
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
        if (reflow) applyReflowLayout(true);
    } else if (idx == 5) {
        zoom_ = std::clamp(zoom_ + step * 0.25f, 0.75f, 3.5f);
        if (zoom_ <= 1.0f) { panX_ = 0.0f; panY_ = 0.0f; }
    } else if (idx == 6) {
        config.settings.dimmerPercent = std::clamp(config.settings.dimmerPercent + step * 5, 0, 75);
    } else if (reflow && idx == 7) {
        state_.epubFontSize = std::clamp(state_.epubFontSize + step * 2.0f, 12.0f, 34.0f);
        applyReflowLayout(true);
    } else if (reflow && idx == 8) {
        state_.epubMargin = std::clamp(state_.epubMargin + step * 6, 10, 76);
        applyReflowLayout(true);
    } else if (reflow && idx == 9) {
        state_.epubLineHeight = std::clamp(state_.epubLineHeight + step * 0.1f, 1.15f, 2.05f);
        applyReflowLayout(true);
    } else {
        int base = reflow ? 10 : 7;
        if (idx == base + 0) {
            config.settings.showStatusBarInReader = !config.settings.showStatusBarInReader;
        } else if (idx == base + 1) {
            int n = static_cast<int>(AeroThemeId::Count);
            config.settings.aeroTheme = static_cast<AeroThemeId>((static_cast<int>(config.settings.aeroTheme) + step + n) % n);
            renderer.setTheme(config.settings.aeroTheme);
            action = ReaderAction::ThemeChanged;
        } else if (idx == base + 2) {
            state_.favorite = !state_.favorite;
            setToast(state_.favorite ? "Añadido a favoritos" : "Quitado de favoritos");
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
        setToast("Marcador eliminado");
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
        setToast("Zoom restablecido");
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
            Rect btnToc{ 48, LOGICAL_H - 58, 180, 42 };
            Rect btnBm{ 244, LOGICAL_H - 58, 210, 42 };
            Rect btnRot{ 470, LOGICAL_H - 58, 170, 42 };
            Rect btnSet{ 656, LOGICAL_H - 58, 200, 42 };
            Rect btnClose{ LOGICAL_W - 220, LOGICAL_H - 58, 172, 42 };
            Rect btnStar{ LOGICAL_W - 255, 16, 44, 42 };

            if (btnToc.contains(in.touchX, in.touchY)) { drawer_ = ReaderDrawer::Toc; return ReaderAction::None; }
            if (btnBm.contains(in.touchX, in.touchY)) { drawer_ = ReaderDrawer::Bookmarks; return ReaderAction::None; }
            if (btnRot.contains(in.touchX, in.touchY)) { rotateNext(); return ReaderAction::None; }
            if (btnSet.contains(in.touchX, in.touchY)) { drawer_ = ReaderDrawer::Settings; return ReaderAction::None; }
            if (btnClose.contains(in.touchX, in.touchY)) { return ReaderAction::Close; }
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

    // When HUD is visible, L/R open TOC/Bookmarks for effortless controller-only access
    if (hudVisible_) {
        if (in.isDown(Button::L)) { drawer_ = ReaderDrawer::Toc; return ReaderAction::None; }
        if (in.isDown(Button::R)) { drawer_ = ReaderDrawer::Bookmarks; return ReaderAction::None; }
    } else {
        // L/R page stepping when reading
        int rtlStep = state_.mangaMode ? -1 : 1;
        if (in.isDown(Button::R)) stepPage(rtlStep);
        if (in.isDown(Button::L)) stepPage(-rtlStep);
    }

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

    // Touch tap zones when HUD is hidden
    if (!hudVisible_ && in.tapped && config.settings.touchZonesEnabled) {
        if (in.touchX < LOGICAL_W * 0.28f) {
            stepPage(-rtl);
        } else if (in.touchX > LOGICAL_W * 0.72f) {
            stepPage(rtl);
        } else {
            hudVisible_ = true;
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
            SDL_Rect dst{ cx - dw / 2, cy - dh / 2, dw, dh };
            SDL_RenderCopyEx(renderer.raw(), cp->tex, nullptr, &dst,
                             static_cast<double>(state_.rotation), nullptr, SDL_FLIP_NONE);
        };

        auto pageOffsetToScreen = [&](float ox, float oy, int& sx, int& sy) {
            if (state_.rotation == 0)        { sx = static_cast<int>(ox); sy = static_cast<int>(oy); }
            else if (state_.rotation == 90)  { sx = static_cast<int>(-oy); sy = static_cast<int>(ox); }
            else if (state_.rotation == 180) { sx = static_cast<int>(-ox); sy = static_cast<int>(-oy); }
            else                             { sx = static_cast<int>(oy); sy = static_cast<int>(-ox); }
        };

        if (state_.layout == PageLayout::Double && state_.page + 1 < state_.totalPages) {
            int firstIdx = state_.page;
            int secondIdx = state_.page + 1;
            int leftIdx = state_.mangaMode ? secondIdx : firstIdx;
            int rightIdx = state_.mangaMode ? firstIdx : secondIdx;

            CachedPage* pL = getOrRenderPage(leftIdx, renderer);
            CachedPage* pR = getOrRenderPage(rightIdx, renderer);
            int lw = 0, lh = 0, rw = 0, rh = 0;
            if (pL) computeFittedRect(pL->w, pL->h, lw, lh);
            if (pR) computeFittedRect(pR->w, pR->h, rw, rh);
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
                computeFittedRect(p->w, p->h, dw, dh);
                clampPan(dw, dh);
                int sx, sy;
                pageOffsetToScreen(panX_, panY_, sx, sy);
                drawPageRotated(p, LOGICAL_W / 2 + sx, LOGICAL_H / 2 + sy, dw, dh);
            } else {
                renderer.drawText("No se pudo renderizar esta página.", LOGICAL_W / 2, LOGICAL_H / 2 - 14,
                                  24, {220, 80, 80, 255}, true, TextAlign::Center);
            }
        }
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
    std::string title = renderer.truncateText(displayTitle_, 780, 24, true);
    renderer.drawText(title, 38, 26, 24, {248, 253, 255, 255}, true, TextAlign::Left, true, {0, 12, 28, 180});

    if (state_.mangaMode) {
        renderer.drawBadge(840, 28, "MANGA RTL", {0, 156, 212, 255}, 14);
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
    std::snprintf(leftPg, sizeof(leftPg), "Pág %d", state_.page + 1);
    std::snprintf(rightPg, sizeof(rightPg), "%d (%d%%)", state_.totalPages, static_cast<int>(frac * 100.0f + 0.5f));
    renderer.drawText(leftPg, SCRUB_RECT.x - 16, SCRUB_RECT.y - 1, 18, {240, 252, 255, 255}, true, TextAlign::Right);
    renderer.drawText(rightPg, SCRUB_RECT.x + SCRUB_RECT.w + 16, SCRUB_RECT.y - 1, 18, {240, 252, 255, 255}, true, TextAlign::Left);

    renderer.drawPillButton({ 48, LOGICAL_H - 58, 180, 40 }, "Índice (L)", drawer_ == ReaderDrawer::Toc, false, 18, true);
    renderer.drawPillButton({ 244, LOGICAL_H - 58, 210, 40 }, "Marcadores (R)", drawer_ == ReaderDrawer::Bookmarks, false, 18, true);
    renderer.drawPillButton({ 470, LOGICAL_H - 58, 170, 40 }, "Rotar (L3)", false, false, 18, true);
    renderer.drawPillButton({ 656, LOGICAL_H - 58, 200, 40 }, "Ajustes (Y)", drawer_ == ReaderDrawer::Settings, false, 18, true);
    renderer.drawPillButton({ LOGICAL_W - 220, LOGICAL_H - 58, 172, 40 }, "Cerrar (B)", false, false, 18, true);
}

void ReaderScreen::renderSettingsDrawer(AeroRenderer& renderer, const AppSettings& settings) {
    Rect panel{ 750, 86, 510, 560 };
    renderer.drawGlassPanel(panel, 22, true, false, 0.85f);
    renderer.drawText("Ajustes de lectura", panel.x + 24, panel.y + 18, 24,
                      {255, 255, 255, 255}, true, TextAlign::Left, true, {0, 12, 28, 180});
    renderer.drawDivider(panel.x + 20, panel.y + 54, panel.w - 40, true);

    bool reflow = (doc_ && doc_->isReflowable());
    std::vector<std::pair<std::string, std::string>> rows;
    char buf[48];

    rows.emplace_back("Tema de lectura", readingThemeName(state_.readingTheme));
    rows.emplace_back("Ajuste de página", fitModeName(state_.fitMode));
    rows.emplace_back("Disposición", pageLayoutName(state_.layout));
    rows.emplace_back("Modo Manga (der → izq)", state_.mangaMode ? "Activado" : "Desactivado");
    std::snprintf(buf, sizeof(buf), "%d°", state_.rotation);
    rows.emplace_back("Rotación", buf);
    std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(zoom_ * 100.0f + 0.5f));
    rows.emplace_back("Zoom", buf);
    std::snprintf(buf, sizeof(buf), "%d%%", settings.dimmerPercent);
    rows.emplace_back("Atenuador nocturno", buf);

    if (reflow) {
        std::snprintf(buf, sizeof(buf), "%.0f pt", state_.epubFontSize);
        rows.emplace_back("Tamaño de letra", buf);
        std::snprintf(buf, sizeof(buf), "%d px", state_.epubMargin);
        rows.emplace_back("Márgenes", buf);
        std::snprintf(buf, sizeof(buf), "%.2f", state_.epubLineHeight);
        rows.emplace_back("Interlineado", buf);
    }

    rows.emplace_back("Barra mini en lectura", settings.showStatusBarInReader ? "Sí" : "No");
    rows.emplace_back("Tema Aero", aeroThemeName(settings.aeroTheme));
    rows.emplace_back("Favorito", state_.favorite ? "★ Sí" : "☆ No");
    rows.emplace_back("Marcador aquí", hasBookmarkOnCurrent() ? "Guardado (quitar)" : "Añadir");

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
        renderer.drawText(rows[idx].first, rr.x + 16, rr.y + 10, 18, {250, 254, 255, 255}, sel);
        renderer.drawText(rows[idx].second, rr.x + rr.w - 16, rr.y + 10, 18,
                          sel ? Color{255, 255, 255, 255} : Color{165, 238, 255, 255},
                          true, TextAlign::Right);
    }

    renderer.drawText("◀ ▶ cambiar   •   A alternar   •   B cerrar",
                      panel.x + panel.w / 2, panel.y + panel.h - 28, 15,
                      {195, 236, 255, 220}, false, TextAlign::Center);
}

void ReaderScreen::renderTocDrawer(AeroRenderer& renderer) {
    Rect panel{ 24, 86, 520, 560 };
    renderer.drawGlassPanel(panel, 22, true, false, 0.85f);
    renderer.drawText("Índice / Capítulos", panel.x + 24, panel.y + 18, 24,
                      {255, 255, 255, 255}, true, TextAlign::Left, true, {0, 12, 28, 180});
    renderer.drawDivider(panel.x + 20, panel.y + 54, panel.w - 40, true);

    if (toc_.empty()) {
        renderer.drawTextWrapped("Este documento no incluye un índice de capítulos.\n\nPuedes usar la barra inferior para saltar a cualquier página o crear marcadores.",
                                 {panel.x + 36, panel.y + 180, panel.w - 72, 200},
                                 19, {210, 238, 252, 230}, false, 8, TextAlign::Center);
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

    renderer.drawText("A ir al capítulo   •   B cerrar",
                      panel.x + panel.w / 2, panel.y + panel.h - 28, 15,
                      {195, 236, 255, 220}, false, TextAlign::Center);
}

void ReaderScreen::renderBookmarksDrawer(AeroRenderer& renderer) {
    Rect panel{ 24, 86, 500, 560 };
    renderer.drawGlassPanel(panel, 22, true, false, 0.85f);
    renderer.drawText("Marcadores", panel.x + 24, panel.y + 18, 24,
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
                ? "− Quitar marcador de esta página"
                : "+ Guardar marcador en esta página";
            renderer.drawText(txt, rr.x + rr.w / 2, rr.y + 9, 17, {255, 255, 255, 255}, true, TextAlign::Center);
        } else {
            const Bookmark& bm = state_.bookmarks[idx - 1];
            renderer.drawStar(rr.x + 24, rr.y + 20, 10, true);
            renderer.drawText(bm.label, rr.x + 44, rr.y + 9, 17, {248, 253, 255, 255}, sel);
            char pg[16];
            std::snprintf(pg, sizeof(pg), "Pág %d", bm.page + 1);
            renderer.drawText(pg, rr.x + rr.w - 14, rr.y + 9, 16, {170, 238, 255, 240}, true, TextAlign::Right);
        }
    }

    renderer.drawText("A abrir   •   X eliminar   •   B cerrar",
                      panel.x + panel.w / 2, panel.y + panel.h - 28, 15,
                      {195, 236, 255, 220}, false, TextAlign::Center);
}

} // namespace vimo
