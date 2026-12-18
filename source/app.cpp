#include "app.hpp"

#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>

#ifdef __SWITCH__
#include <switch.h>
#endif

namespace vimo {

static constexpr int GRID_COLS = 5;
static constexpr int CARD_W = 222;
static constexpr int CARD_H = 266;
static constexpr int CARD_GAP_X = 22;
static constexpr int CARD_GAP_Y = 22;
static constexpr int LIST_ROW_H = 68;
static constexpr Rect CONTENT_AREA = { 24, 152, LOGICAL_W - 48, 502 };

bool App::init() {
#ifdef __SWITCH__
    psmInitialize();
    timeInitialize();
    romfsInit();
    AppletType at = appletGetAppletType();
    sys_.appletMode = (at != AppletType_Application && at != AppletType_SystemApplication);
#endif

    config_.load();

    if (!renderer_.init()) {
        return false;
    }
    renderer_.setTheme(config_.settings.aeroTheme);
    input_.init();
    pollSystemInfo();

    rescanLibrary();
    showToast("Bienvenido a Vimo's Reader", 2.2f);
    return true;
}

void App::shutdown() {
    reader_.close(config_);
    library_.shutdown();
    config_.save();
    renderer_.shutdown();

#ifdef __SWITCH__
    romfsExit();
    timeExit();
    psmExit();
#endif
}

void App::pollSystemInfo() {
#ifdef __SWITCH__
    u32 pct = 100;
    if (R_SUCCEEDED(psmGetBatteryChargePercentage(&pct))) {
        sys_.batteryPercent = static_cast<int>(std::clamp<u32>(pct, 0, 100));
    }
    PsmChargerType ct = PsmChargerType_Unconnected;
    if (R_SUCCEEDED(psmGetChargerType(&ct))) {
        sys_.charging = (ct != PsmChargerType_Unconnected);
    }
    sys_.docked = (appletGetOperationMode() == AppletOperationMode_Console);

    u64 ts = 0;
    if (R_SUCCEEDED(timeGetCurrentTime(TimeType_LocalSystemClock, &ts))) {
        time_t t = static_cast<time_t>(ts);
        struct tm tmVal{};
        gmtime_r(&t, &tmVal);
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%02d:%02d", tmVal.tm_hour, tmVal.tm_min);
        sys_.clockText = buf;
    }
#else
    sys_.batteryPercent = 92;
    sys_.charging = false;
    sys_.docked = false;
    std::time_t now = std::time(nullptr);
    struct tm* tmVal = std::localtime(&now);
    if (tmVal) {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%02d:%02d", tmVal->tm_hour, tmVal->tm_min);
        sys_.clockText = buf;
    }
#endif
}

void App::showToast(const std::string& msg, float duration) {
    toastText_ = msg;
    toastTimer_ = duration;
}

void App::rescanLibrary() {
    library_.scan(config_);
    library_.rebuildView(activeTab_, config_.settings.sortMode, config_);
    libCursor_ = std::clamp(libCursor_, 0, std::max(0, library_.visibleCount() - 1));
    libScrollY_ = libTargetScrollY_ = 0.0f;
}

void App::cycleAeroTheme() {
    int next = (static_cast<int>(config_.settings.aeroTheme) + 1) % static_cast<int>(AeroThemeId::Count);
    config_.settings.aeroTheme = static_cast<AeroThemeId>(next);
    renderer_.setTheme(config_.settings.aeroTheme);
    config_.save();
    showToast(std::string("Tema: ") + aeroThemeName(config_.settings.aeroTheme));
}

void App::openSelectedBook(int visibleIdx) {
    if (visibleIdx < 0 || visibleIdx >= library_.visibleCount()) return;
    const BookEntry& b = library_.visibleBook(visibleIdx);

    std::string err;
    if (reader_.open(b.path, config_, renderer_, sys_.appletMode, err)) {
        screen_ = AppScreen::Reader;
    } else {
        showToast(err.empty() ? "No se pudo abrir el archivo." : err, 3.6f);
    }
}

void App::toggleFavoriteSelected(int visibleIdx) {
    if (visibleIdx < 0 || visibleIdx >= library_.visibleCount()) return;
    const BookEntry& b = library_.visibleBook(visibleIdx);
    BookState& st = config_.getOrCreateBook(b.path, b.format);
    st.favorite = !st.favorite;
    config_.save();
    showToast(st.favorite ? "Añadido a favoritos" : "Quitado de favoritos");
    if (activeTab_ == LibraryTab::Favorites) {
        library_.rebuildView(activeTab_, config_.settings.sortMode, config_);
        libCursor_ = std::clamp(libCursor_, 0, std::max(0, library_.visibleCount() - 1));
    }
}

void App::ensureCursorVisible() {
    int count = library_.visibleCount();
    if (count == 0) {
        libTargetScrollY_ = 0.0f;
        return;
    }
    libCursor_ = std::clamp(libCursor_, 0, count - 1);

    if (config_.settings.viewMode == LibraryViewMode::Grid) {
        int row = libCursor_ / GRID_COLS;
        int rowTop = row * (CARD_H + CARD_GAP_Y);
        int rowBot = rowTop + CARD_H + 16;
        if (rowTop < libTargetScrollY_) libTargetScrollY_ = static_cast<float>(rowTop);
        if (rowBot > libTargetScrollY_ + CONTENT_AREA.h) {
            libTargetScrollY_ = static_cast<float>(rowBot - CONTENT_AREA.h);
        }
        int totalRows = (count + GRID_COLS - 1) / GRID_COLS;
        float maxScroll = std::max(0.0f, static_cast<float>(totalRows * (CARD_H + CARD_GAP_Y) - CARD_GAP_Y - CONTENT_AREA.h + 24));
        libTargetScrollY_ = std::clamp(libTargetScrollY_, 0.0f, maxScroll);
    } else {
        int rowTop = libCursor_ * (LIST_ROW_H + 8);
        int rowBot = rowTop + LIST_ROW_H + 8;
        if (rowTop < libTargetScrollY_) libTargetScrollY_ = static_cast<float>(rowTop);
        if (rowBot > libTargetScrollY_ + CONTENT_AREA.h) {
            libTargetScrollY_ = static_cast<float>(rowBot - CONTENT_AREA.h);
        }
        float maxScroll = std::max(0.0f, static_cast<float>(count * (LIST_ROW_H + 8) - CONTENT_AREA.h + 16));
        libTargetScrollY_ = std::clamp(libTargetScrollY_, 0.0f, maxScroll);
    }
}

static Rect tabRect(int i) {
    return { 295 + i * 138, 28, 128, 38 };
}

void App::updateLibrary(float dt, const InputState& in) {
    if (in.isDown(Button::Plus)) {
        running_ = false;
        return;
    }
    if (in.isDown(Button::Minus)) {
        cycleAeroTheme();
        return;
    }
    if (in.isDown(Button::X)) {
        screen_ = AppScreen::Settings;
        return;
    }
    if (in.isDown(Button::ZL)) {
        config_.settings.viewMode = (config_.settings.viewMode == LibraryViewMode::Grid)
            ? LibraryViewMode::List : LibraryViewMode::Grid;
        config_.save();
        libScrollY_ = libTargetScrollY_ = 0.0f;
        ensureCursorVisible();
        return;
    }
    if (in.isDown(Button::ZR)) {
        int n = static_cast<int>(SortMode::Count);
        config_.settings.sortMode = static_cast<SortMode>((static_cast<int>(config_.settings.sortMode) + 1) % n);
        library_.rebuildView(activeTab_, config_.settings.sortMode, config_);
        config_.save();
        showToast(std::string("Orden: ") + sortModeName(config_.settings.sortMode));
        return;
    }

    // Tabs via L / R
    if (in.isDown(Button::L) || in.isDown(Button::R)) {
        int dir = in.isDown(Button::R) ? 1 : -1;
        int n = static_cast<int>(LibraryTab::Count);
        activeTab_ = static_cast<LibraryTab>((static_cast<int>(activeTab_) + dir + n) % n);
        library_.rebuildView(activeTab_, config_.settings.sortMode, config_);
        libCursor_ = 0;
        libScrollY_ = libTargetScrollY_ = 0.0f;
        return;
    }

    int count = library_.visibleCount();

    // Touch drag scroll in content area
    if (in.touching && CONTENT_AREA.contains(in.touchStartX, in.touchStartY) && std::abs(in.touchDeltaY) > 0) {
        libTargetScrollY_ -= static_cast<float>(in.touchDeltaY) * 1.15f;
        if (config_.settings.viewMode == LibraryViewMode::Grid) {
            int totalRows = (count + GRID_COLS - 1) / GRID_COLS;
            float maxScroll = std::max(0.0f, static_cast<float>(totalRows * (CARD_H + CARD_GAP_Y) - CARD_GAP_Y - CONTENT_AREA.h + 24));
            libTargetScrollY_ = std::clamp(libTargetScrollY_, 0.0f, maxScroll);
        } else {
            float maxScroll = std::max(0.0f, static_cast<float>(count * (LIST_ROW_H + 8) - CONTENT_AREA.h + 16));
            libTargetScrollY_ = std::clamp(libTargetScrollY_, 0.0f, maxScroll);
        }
    }

    // Touch taps
    if (in.tapped) {
        for (int i = 0; i < static_cast<int>(LibraryTab::Count); ++i) {
            if (tabRect(i).contains(in.touchX, in.touchY)) {
                activeTab_ = static_cast<LibraryTab>(i);
                library_.rebuildView(activeTab_, config_.settings.sortMode, config_);
                libCursor_ = 0;
                libScrollY_ = libTargetScrollY_ = 0.0f;
                return;
            }
        }
        // Toolbar buttons
        Rect btnSort{ 600, 96, 178, 36 };
        Rect btnView{ 790, 96, 150, 36 };
        Rect btnTheme{ 952, 96, 160, 36 };
        Rect btnScan{ 1124, 96, 128, 36 };
        if (btnSort.contains(in.touchX, in.touchY)) {
            int n = static_cast<int>(SortMode::Count);
            config_.settings.sortMode = static_cast<SortMode>((static_cast<int>(config_.settings.sortMode) + 1) % n);
            library_.rebuildView(activeTab_, config_.settings.sortMode, config_);
            config_.save();
            return;
        }
        if (btnView.contains(in.touchX, in.touchY)) {
            config_.settings.viewMode = (config_.settings.viewMode == LibraryViewMode::Grid)
                ? LibraryViewMode::List : LibraryViewMode::Grid;
            config_.save();
            ensureCursorVisible();
            return;
        }
        if (btnTheme.contains(in.touchX, in.touchY)) {
            cycleAeroTheme();
            return;
        }
        if (btnScan.contains(in.touchX, in.touchY)) {
            rescanLibrary();
            char buf[64];
            std::snprintf(buf, sizeof(buf), "Biblioteca actualizada: %d archivos", library_.totalScanned());
            showToast(buf);
            return;
        }

        if (count == 0) {
            Rect emptyScan{ LOGICAL_W / 2 - 140, 470, 280, 48 };
            if (emptyScan.contains(in.touchX, in.touchY)) {
                rescanLibrary();
                char buf[64];
                std::snprintf(buf, sizeof(buf), "Encontrados: %d archivos", library_.totalScanned());
                showToast(buf);
                return;
            }
        } else if (CONTENT_AREA.contains(in.touchX, in.touchY)) {
            if (config_.settings.viewMode == LibraryViewMode::Grid) {
                int startX = (LOGICAL_W - (GRID_COLS * CARD_W + (GRID_COLS - 1) * CARD_GAP_X)) / 2;
                int relX = in.touchX - startX;
                int relY = in.touchY - (CONTENT_AREA.y + 12) + static_cast<int>(libScrollY_);
                if (relX >= 0 && relY >= 0) {
                    int col = relX / (CARD_W + CARD_GAP_X);
                    int row = relY / (CARD_H + CARD_GAP_Y);
                    if (col < GRID_COLS && (relX % (CARD_W + CARD_GAP_X)) < CARD_W &&
                        (relY % (CARD_H + CARD_GAP_Y)) < CARD_H) {
                        int idx = row * GRID_COLS + col;
                        if (idx >= 0 && idx < count) {
                            libCursor_ = idx;
                            openSelectedBook(idx);
                            return;
                        }
                    }
                }
            } else {
                int relY = in.touchY - (CONTENT_AREA.y + 8) + static_cast<int>(libScrollY_);
                int idx = relY / (LIST_ROW_H + 8);
                if (idx >= 0 && idx < count) {
                    libCursor_ = idx;
                    openSelectedBook(idx);
                    return;
                }
            }
        }
    }

    if (count == 0) {
        if (in.isDown(Button::A)) {
            rescanLibrary();
            char buf[64];
            std::snprintf(buf, sizeof(buf), "Encontrados: %d archivos", library_.totalScanned());
            showToast(buf);
        }
        return;
    }

    bool moved = false;
    if (config_.settings.viewMode == LibraryViewMode::Grid) {
        if (in.isRepeat(Button::Left) && libCursor_ > 0) { --libCursor_; moved = true; }
        if (in.isRepeat(Button::Right) && libCursor_ + 1 < count) { ++libCursor_; moved = true; }
        if (in.isRepeat(Button::Up) && libCursor_ - GRID_COLS >= 0) { libCursor_ -= GRID_COLS; moved = true; }
        if (in.isRepeat(Button::Down)) {
            int next = std::min(count - 1, libCursor_ + GRID_COLS);
            if (next != libCursor_) { libCursor_ = next; moved = true; }
        }
    } else {
        if (in.isRepeat(Button::Up) && libCursor_ > 0) { --libCursor_; moved = true; }
        if (in.isRepeat(Button::Down) && libCursor_ + 1 < count) { ++libCursor_; moved = true; }
    }
    if (moved) ensureCursorVisible();

    if (in.isDown(Button::A)) openSelectedBook(libCursor_);
    if (in.isDown(Button::Y)) toggleFavoriteSelected(libCursor_);

    // Smooth scroll interpolation
    float alpha = 1.0f - std::exp(-16.0f * dt);
    libScrollY_ += (libTargetScrollY_ - libScrollY_) * alpha;

    // Pump cover thumbnails for currently visible range
    int firstVis = 0, lastVis = count - 1;
    if (config_.settings.viewMode == LibraryViewMode::Grid) {
        int topRow = std::max(0, static_cast<int>(libScrollY_) / (CARD_H + CARD_GAP_Y) - 1);
        firstVis = topRow * GRID_COLS;
        lastVis = firstVis + GRID_COLS * 4 - 1;
    } else {
        firstVis = std::max(0, static_cast<int>(libScrollY_) / (LIST_ROW_H + 8) - 1);
        lastVis = firstVis + 11;
    }
    library_.pumpCovers(renderer_, firstVis, lastVis, sys_.appletMode);
}

void App::updateSettings(const InputState& in) {
    const int count = 12;
    const int visibleRows = 9;
    if (in.isDown(Button::B) || in.isDown(Button::X)) {
        config_.save();
        screen_ = AppScreen::Library;
        return;
    }
    if (in.isRepeat(Button::Up)) settingsCursor_ = (settingsCursor_ + count - 1) % count;
    if (in.isRepeat(Button::Down)) settingsCursor_ = (settingsCursor_ + 1) % count;

    int dir = 0;
    bool act = in.isDown(Button::A);
    if (in.isRepeat(Button::Left)) dir = -1;
    if (in.isRepeat(Button::Right)) dir = 1;

    Rect panel{ 260, 74, 760, 572 };
    if (in.tapped) {
        if (!panel.contains(in.touchX, in.touchY)) {
            config_.save();
            screen_ = AppScreen::Library;
            return;
        }
        int row = (in.touchY - 144) / 52 + settingsScroll_;
        if (row >= 0 && row < count && in.touchY >= 144 && in.touchY < 144 + visibleRows * 52) {
            settingsCursor_ = row;
            dir = (in.touchX < panel.x + panel.w / 2) ? -1 : 1;
            act = true;
        }
    }

    if (settingsCursor_ < settingsScroll_) settingsScroll_ = settingsCursor_;
    if (settingsCursor_ >= settingsScroll_ + visibleRows) settingsScroll_ = settingsCursor_ - visibleRows + 1;

    if (dir == 0 && !act) return;
    int step = (dir != 0) ? dir : 1;
    auto& s = config_.settings;

    switch (settingsCursor_) {
        case 0: {
            int n = static_cast<int>(AeroThemeId::Count);
            s.aeroTheme = static_cast<AeroThemeId>((static_cast<int>(s.aeroTheme) + step + n) % n);
            renderer_.setTheme(s.aeroTheme);
            break;
        }
        case 1: s.animateBubbles = !s.animateBubbles; break;
        case 2:
            s.viewMode = (s.viewMode == LibraryViewMode::Grid) ? LibraryViewMode::List : LibraryViewMode::Grid;
            libScrollY_ = libTargetScrollY_ = 0.0f;
            break;
        case 3: {
            int n = static_cast<int>(SortMode::Count);
            s.sortMode = static_cast<SortMode>((static_cast<int>(s.sortMode) + step + n) % n);
            library_.rebuildView(activeTab_, s.sortMode, config_);
            break;
        }
        case 4: {
            int n = static_cast<int>(ReadingTheme::Count);
            s.defaultReadingTheme = static_cast<ReadingTheme>((static_cast<int>(s.defaultReadingTheme) + step + n) % n);
            break;
        }
        case 5: {
            int n = static_cast<int>(FitMode::Count);
            s.defaultFitMode = static_cast<FitMode>((static_cast<int>(s.defaultFitMode) + step + n) % n);
            break;
        }
        case 6: s.defaultEpubFontSize = std::clamp(s.defaultEpubFontSize + step * 2.0f, 12.0f, 34.0f); break;
        case 7: s.defaultMangaForComics = !s.defaultMangaForComics; break;
        case 8: s.touchZonesEnabled = !s.touchZonesEnabled; break;
        case 9: s.showStatusBarInReader = !s.showStatusBarInReader; break;
        case 10:
            rescanLibrary();
            {
                char buf[64];
                std::snprintf(buf, sizeof(buf), "Biblioteca actualizada: %d archivos", library_.totalScanned());
                showToast(buf);
            }
            screen_ = AppScreen::Library;
            break;
        case 11:
            screen_ = AppScreen::Controls;
            break;
    }
    config_.save();
}

void App::updateControls(const InputState& in) {
    if (in.isDown(Button::B) || in.isDown(Button::A) || in.isDown(Button::X) || in.tapped) {
        screen_ = AppScreen::Settings;
    }
}

void App::renderLibrary() {
    const AeroPalette& p = renderer_.palette();
    renderer_.drawAeroBackground(true);

    // Top Frutiger Aero glass header
    renderer_.drawGlassPanel({ 16, 12, LOGICAL_W - 32, 68 }, 22, false, true, 1.0f);

    // Glossy emblem orb + app title
    renderer_.drawGlossyBox({ 30, 24, 44, 44 }, 22, p.accentTop, p.accentBottom, p.accentBorder, 1.0f, true, 2);
    renderer_.drawText("V", 52, 31, 24, {255, 255, 255, 255}, true, TextAlign::Center, true, {0, 42, 84, 180});
    renderer_.drawText("Vimo's Reader", 86, 29, 25, p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);

    // Category tabs
    for (int i = 0; i < static_cast<int>(LibraryTab::Count); ++i) {
        bool active = (static_cast<int>(activeTab_) == i);
        renderer_.drawPillButton(tabRect(i), libraryTabName(static_cast<LibraryTab>(i)), false, active, 18, false);
    }

    // Clock + battery
    renderer_.drawSystemStatus(LOGICAL_W - 34, 46, sys_, false);

    // Sub-toolbar frosted strip
    renderer_.drawGlassPanel({ 16, 88, LOGICAL_W - 32, 52 }, 18, false, true, 0.85f);
    char countBuf[64];
    std::snprintf(countBuf, sizeof(countBuf), "%d %s",
                  library_.visibleCount(), library_.visibleCount() == 1 ? "título" : "títulos");
    renderer_.drawText(countBuf, 36, 103, 19, p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);

    if (sys_.appletMode) {
        renderer_.drawBadge(168, 101, "Modo Álbum: mantén R al abrir un juego para más RAM", {198, 122, 8, 255}, 13);
    } else {
        renderer_.drawText("EPUB  •  PDF  •  CBZ  •  CBR", 168, 105, 16, p.textSecondary, true);
    }

    renderer_.drawPillButton({ 600, 96, 178, 36 }, sortModeName(config_.settings.sortMode), false, false, 16, false);
    renderer_.drawPillButton({ 790, 96, 150, 36 },
                             config_.settings.viewMode == LibraryViewMode::Grid ? "Cuadrícula" : "Lista",
                             false, false, 16, false);
    renderer_.drawPillButton({ 952, 96, 160, 36 }, aeroThemeName(config_.settings.aeroTheme), false, false, 16, false);
    renderer_.drawPillButton({ 1124, 96, 128, 36 }, "Escanear", false, false, 16, false);

    // Main content
    int count = library_.visibleCount();
    if (count == 0) {
        Rect card{ LOGICAL_W / 2 - 360, 220, 720, 326 };
        renderer_.drawGlassPanel(card, 26, false, true, 0.95f);
        std::string heading = (activeTab_ == LibraryTab::All)
            ? "Tu biblioteca está vacía"
            : "No hay elementos en esta sección";
        renderer_.drawText(heading, LOGICAL_W / 2, card.y + 42, 28, p.textPrimary, true,
                           TextAlign::Center, true, p.textShadowLight);

        std::string body = (activeTab_ == LibraryTab::All)
            ? "Copia tus archivos EPUB, PDF, CBZ, CBR, CB7, CBT, XPS o FB2 en tu tarjeta microSD dentro de:\n\n"
              "sdmc:/Books/\n"
              "sdmc:/switch/VimosReader/books/\n\n"
              "También se escanean /ebooks, /comics y /manga automáticamente."
            : "Cambia de pestaña con L / R o marca libros como favoritos con Y para verlos aquí.";
        renderer_.drawTextWrapped(body, {card.x + 48, card.y + 98, card.w - 96, 145},
                                  18, p.textSecondary, true, 6, TextAlign::Center);
        renderer_.drawPillButton({ LOGICAL_W / 2 - 140, 470, 280, 48 }, "Reescanear (A)", true, false, 20, false);
    } else {
        renderer_.setClip(&CONTENT_AREA);
        if (config_.settings.viewMode == LibraryViewMode::Grid) {
            int startX = (LOGICAL_W - (GRID_COLS * CARD_W + (GRID_COLS - 1) * CARD_GAP_X)) / 2;
            for (int i = 0; i < count; ++i) {
                int col = i % GRID_COLS;
                int row = i / GRID_COLS;
                int x = startX + col * (CARD_W + CARD_GAP_X);
                int y = CONTENT_AREA.y + 12 + row * (CARD_H + CARD_GAP_Y) - static_cast<int>(libScrollY_);
                if (y + CARD_H < CONTENT_AREA.y - 20 || y > CONTENT_AREA.y + CONTENT_AREA.h + 20) continue;

                bool focused = (i == libCursor_);
                if (focused) y -= 5;
                Rect card{ x, y, CARD_W, CARD_H };

                if (focused) renderer_.drawFocusGlow(card, 18, 1.0f);
                renderer_.drawGlossyBox(card, 18, p.cardTop, p.cardBottom,
                                        focused ? p.accentBorder : p.cardBorder, 0.92f, true, focused ? 8 : 4);

                const BookEntry& b = library_.visibleBook(i);
                const BookState* st = config_.findBook(b.path);
                int bookIdx = library_.visibleIndices()[i];

                Rect coverR{ x + 12, y + 12, CARD_W - 24, 174 };
                SDL_Texture* cov = library_.getCoverTexture(bookIdx);
                if (cov) {
                    int cw = 0, ch = 0;
                    SDL_QueryTexture(cov, nullptr, nullptr, &cw, &ch);
                    float s = std::min(static_cast<float>(coverR.w) / std::max(1, cw),
                                       static_cast<float>(coverR.h) / std::max(1, ch));
                    int dw = static_cast<int>(cw * s);
                    int dh = static_cast<int>(ch * s);
                    renderer_.drawRectFilled(coverR, {220, 238, 248, 180});
                    SDL_Rect dst{ coverR.x + (coverR.w - dw) / 2, coverR.y + (coverR.h - dh) / 2, dw, dh };
                    SDL_RenderCopy(renderer_.raw(), cov, nullptr, &dst);
                    renderer_.drawRectOutline(coverR, {255, 255, 255, 210}, 2);
                } else {
                    renderer_.drawBookPlaceholder(coverR, b);
                }

                // Format badge
                renderer_.drawBadge(coverR.x + 6, coverR.y + 6, formatLabel(b.format), getFormatBadgeColor(b.format), 13);

                // Favorite star
                if (st && st->favorite) {
                    renderer_.drawStar(coverR.x + coverR.w - 18, coverR.y + 18, 13, true);
                }

                // Title
                std::string t = renderer_.truncateText(b.title, CARD_W - 24, 16, true);
                renderer_.drawText(t, x + 12, y + 195, 16, p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);

                // Subtitle / progress
                int totalPg = (st && st->totalPages > 0) ? st->totalPages : b.totalPages;
                float frac = 0.0f;
                char sub[48];
                if (st && totalPg > 1 && st->lastOpened > 0) {
                    frac = static_cast<float>(st->page) / static_cast<float>(totalPg - 1);
                    std::snprintf(sub, sizeof(sub), "Pág %d/%d  •  %d%%",
                                  st->page + 1, totalPg, static_cast<int>(frac * 100.0f + 0.5f));
                } else if (totalPg > 0) {
                    std::snprintf(sub, sizeof(sub), "%d páginas", totalPg);
                } else {
                    std::snprintf(sub, sizeof(sub), "%s", b.folder.empty() ? formatLabel(b.format) : b.folder.c_str());
                }
                renderer_.drawText(renderer_.truncateText(sub, CARD_W - 24, 13, false),
                                   x + 12, y + 219, 13, p.textSecondary, true);

                renderer_.drawProgressBar({ x + 12, y + 242, CARD_W - 24, 10 }, frac);
            }
        } else {
            for (int i = 0; i < count; ++i) {
                int y = CONTENT_AREA.y + 8 + i * (LIST_ROW_H + 8) - static_cast<int>(libScrollY_);
                if (y + LIST_ROW_H < CONTENT_AREA.y || y > CONTENT_AREA.y + CONTENT_AREA.h) continue;

                bool focused = (i == libCursor_);
                Rect rowR{ 36, y, LOGICAL_W - 72, LIST_ROW_H };
                if (focused) renderer_.drawFocusGlow(rowR, 16, 0.85f);
                renderer_.drawGlossyBox(rowR, 16, p.cardTop, p.cardBottom,
                                        focused ? p.accentBorder : p.cardBorder, 0.88f, true, 3);

                const BookEntry& b = library_.visibleBook(i);
                const BookState* st = config_.findBook(b.path);

                renderer_.drawBadge(rowR.x + 18, rowR.y + 22, formatLabel(b.format), getFormatBadgeColor(b.format), 15);
                std::string t = renderer_.truncateText(b.title, 700, 21, true);
                renderer_.drawText(t, rowR.x + 106, rowR.y + 12, 21, p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);

                std::string sub = b.author.empty() ? b.folder : b.author;
                if (sub.empty()) sub = b.filename;
                renderer_.drawText(renderer_.truncateText(sub, 680, 15, false),
                                   rowR.x + 106, rowR.y + 40, 15, p.textSecondary, false);

                if (st && st->favorite) {
                    renderer_.drawStar(rowR.x + rowR.w - 236, rowR.y + rowR.h / 2, 13, true);
                }

                float frac = 0.0f;
                int totalPg = (st && st->totalPages > 0) ? st->totalPages : b.totalPages;
                if (st && totalPg > 1 && st->lastOpened > 0) {
                    frac = static_cast<float>(st->page) / static_cast<float>(totalPg - 1);
                }
                renderer_.drawProgressBar({ rowR.x + rowR.w - 208, rowR.y + 28, 128, 12 }, frac);
                char pct[16];
                std::snprintf(pct, sizeof(pct), "%d%%", static_cast<int>(frac * 100.0f + 0.5f));
                renderer_.drawText(pct, rowR.x + rowR.w - 20, rowR.y + 23, 17, p.textPrimary, true, TextAlign::Right);
            }
        }
        renderer_.setClip(nullptr);
    }

    // Bottom Frutiger Aero glass dock
    renderer_.drawGlassPanel({ 16, LOGICAL_H - 54, LOGICAL_W - 32, 42 }, 18, false, true, 0.9f);
    renderer_.drawText("A Abrir   •   Y Favorito   •   X Ajustes   •   L / R Pestañas   •   ZL Vista   •   ZR Orden   •   − Tema Aero   •   + Salir",
                       LOGICAL_W / 2, LOGICAL_H - 42, 16, p.textPrimary, true,
                       TextAlign::Center, true, p.textShadowLight);
}

void App::renderSettingsOverlay() {
    renderer_.drawRectFilled({0, 0, LOGICAL_W, LOGICAL_H}, {4, 24, 48, 115});
    Rect panel{ 260, 74, 760, 572 };
    renderer_.drawGlassPanel(panel, 24, false, true, 0.95f);

    const AeroPalette& p = renderer_.palette();
    renderer_.drawText("Ajustes de Vimo's Reader", panel.x + 30, panel.y + 22, 26,
                       p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);
    renderer_.drawDivider(panel.x + 24, panel.y + 60, panel.w - 48, false);

    const auto& s = config_.settings;
    char buf[32];
    std::vector<std::pair<std::string, std::string>> rows;
    rows.emplace_back("Tema Frutiger Aero", aeroThemeName(s.aeroTheme));
    rows.emplace_back("Burbujas animadas", s.animateBubbles ? "Activadas" : "Desactivadas");
    rows.emplace_back("Vista de biblioteca", s.viewMode == LibraryViewMode::Grid ? "Cuadrícula" : "Lista");
    rows.emplace_back("Ordenar biblioteca", sortModeName(s.sortMode));
    rows.emplace_back("Tema de lectura predeterminado", readingThemeName(s.defaultReadingTheme));
    rows.emplace_back("Ajuste de página predeterminado", fitModeName(s.defaultFitMode));
    std::snprintf(buf, sizeof(buf), "%.0f pt", s.defaultEpubFontSize);
    rows.emplace_back("Tamaño de letra EPUB", buf);
    rows.emplace_back("Modo Manga en cómics (der → izq)", s.defaultMangaForComics ? "Sí" : "No");
    rows.emplace_back("Zonas táctiles en lectura", s.touchZonesEnabled ? "Activadas" : "Desactivadas");
    rows.emplace_back("Barra mini durante lectura", s.showStatusBarInReader ? "Sí" : "No");
    rows.emplace_back("Reescanear biblioteca ahora", "Ejecutar ▶");
    rows.emplace_back("Controles y acerca de", "Ver ▶");

    const int visibleRows = 9;
    for (int i = 0; i < visibleRows; ++i) {
        int idx = settingsScroll_ + i;
        if (idx >= static_cast<int>(rows.size())) break;
        Rect rr{ panel.x + 26, 144 + i * 52, panel.w - 52, 44 };
        bool sel = (idx == settingsCursor_);
        if (sel) {
            renderer_.drawFocusGlow(rr, 14, 0.7f);
            renderer_.drawGlossyBox(rr, 14, p.accentTop, p.accentBottom, p.accentBorder, 0.95f, false);
        } else {
            renderer_.drawGlossyBox(rr, 14, p.pillTop, p.pillBottom, p.pillBorder, 0.75f, false);
        }
        renderer_.drawText(rows[idx].first, rr.x + 18, rr.y + 10, 18,
                           sel ? p.textOnAccent : p.textPrimary, sel);
        renderer_.drawText(rows[idx].second, rr.x + rr.w - 18, rr.y + 10, 18,
                           sel ? p.textOnAccent : p.textSecondary, true, TextAlign::Right);
    }

    renderer_.drawText("◀ ▶ cambiar   •   A seleccionar   •   B volver",
                       panel.x + panel.w / 2, panel.y + panel.h - 28, 15,
                       p.textSecondary, true, TextAlign::Center);
}

void App::renderControlsOverlay() {
    renderer_.drawRectFilled({0, 0, LOGICAL_W, LOGICAL_H}, {4, 24, 48, 125});
    Rect panel{ 240, 88, 800, 544 };
    renderer_.drawGlassPanel(panel, 24, false, true, 0.95f);

    const AeroPalette& p = renderer_.palette();
    renderer_.drawText("Controles  •  Vimo's Reader v1.0.0", panel.x + 32, panel.y + 24, 26,
                       p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);
    renderer_.drawDivider(panel.x + 24, panel.y + 62, panel.w - 48, false);

    const char* guide =
        "EN LA BIBLIOTECA\n"
        "• Cruceta / Stick izq.: navegar     • A: abrir libro\n"
        "• Y: marcar favorito                • L / R: cambiar pestaña\n"
        "• ZL: cuadrícula / lista            • ZR: cambiar orden\n"
        "• − : cambiar tema Frutiger Aero    • X: ajustes   • + : salir\n\n"
        "EN EL LECTOR\n"
        "• ◀ / ▶ / L / R / deslizar: pasar página (respeta modo manga y rotación)\n"
        "• A / X / tocar centro: mostrar u ocultar barra de controles\n"
        "• Y: ajustes de lectura (tema, letra EPUB, doble página, manga, atenuador)\n"
        "• Con barra visible: L abre Índice   • R abre Marcadores\n"
        "• ZL / ZR o pellizcar: zoom          • Stick der. / arrastrar: mover página\n"
        "• L3 (pulsar stick izq.): rotar 90°  • R3: restablecer zoom\n"
        "• − : guardar/quitar marcador        • B: ocultar barra / volver a biblioteca\n\n"
        "Formatos: EPUB, PDF, CBZ, CBR (RAR/RAR5), CB7, CBT, XPS, FB2.";

    renderer_.drawTextWrapped(guide, {panel.x + 34, panel.y + 84, panel.w - 68, 410},
                              17, p.textPrimary, false, 6, TextAlign::Left);

    renderer_.drawPillButton({ LOGICAL_W / 2 - 110, panel.y + panel.h - 58, 220, 40 },
                             "Entendido (B)", true, false, 18, false);
}

void App::renderToast() {
    if (toastTimer_ <= 0.0f || toastText_.empty()) return;
    int tw = renderer_.measureTextWidth(toastText_, 18, true);
    int w = std::min(LOGICAL_W - 100, tw + 48);
    Rect r{ (LOGICAL_W - w) / 2, LOGICAL_H - 108, w, 42 };
    renderer_.drawGlossyBox(r, 21, {12, 68, 118, 232}, {6, 36, 70, 240}, {165, 240, 255, 245}, 0.9f, true, 4);
    renderer_.drawText(renderer_.truncateText(toastText_, w - 32, 18, true),
                       r.x + r.w / 2, r.y + 10, 18, {255, 255, 255, 255}, true,
                       TextAlign::Center, true, {0, 12, 28, 180});
}

void App::run() {
    uint64_t lastTicks = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

    while (running_
#ifdef __SWITCH__
           && appletMainLoop()
#endif
    ) {
        uint64_t now = SDL_GetPerformanceCounter();
        float dt = static_cast<float>((now - lastTicks) / freq);
        lastTicks = now;
        dt = std::clamp(dt, 0.001f, 0.05f);

        sysPollTimer_ += dt;
        if (sysPollTimer_ >= 1.0f) {
            sysPollTimer_ = 0.0f;
            pollSystemInfo();
        }
        if (toastTimer_ > 0.0f) {
            toastTimer_ -= dt;
        }

        input_.update(dt);
        const InputState& in = input_.state();
        if (in.quitRequested) {
            running_ = false;
            break;
        }

        renderer_.update(dt, config_.settings.animateBubbles);

        if (screen_ == AppScreen::Library) {
            updateLibrary(dt, in);
        } else if (screen_ == AppScreen::Settings) {
            updateSettings(in);
        } else if (screen_ == AppScreen::Controls) {
            updateControls(in);
        } else if (screen_ == AppScreen::Reader) {
            ReaderAction act = reader_.update(dt, in, config_, renderer_);
            std::string rToast;
            if (reader_.consumeToast(rToast)) showToast(rToast, 2.0f);
            if (act == ReaderAction::Close) {
                reader_.close(config_);
                library_.rebuildView(activeTab_, config_.settings.sortMode, config_);
                screen_ = AppScreen::Library;
            }
        }

        renderer_.beginFrame({10, 48, 88, 255});
        if (screen_ == AppScreen::Reader) {
            reader_.render(renderer_, config_.settings, sys_);
        } else {
            renderLibrary();
            if (screen_ == AppScreen::Settings) renderSettingsOverlay();
            if (screen_ == AppScreen::Controls) renderControlsOverlay();
        }
        renderToast();
        renderer_.endFrame();
    }
}

} // namespace vimo
