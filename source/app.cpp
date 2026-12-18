#include "app.hpp"
#include "document.hpp"

#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <utility>
#include <vector>

#ifdef __SWITCH__
#include <switch.h>
#endif

namespace vimo {

namespace fs = std::filesystem;

static constexpr int GRID_COLS = 5;
static constexpr int CARD_W = 222;
static constexpr int CARD_H = 266;
static constexpr int CARD_GAP_X = 22;
static constexpr int CARD_GAP_Y = 22;
static constexpr int LIST_ROW_H = 66;
static constexpr int HEADER_CY = 46;
static constexpr int SUB_CY = 112;
static constexpr Rect CONTENT_AREA = { 24, 146, LOGICAL_W - 48, 508 };

static constexpr Rect BTN_SORT = { 1054, SUB_CY - 17, 134, 34 };
static constexpr Rect BTN_VIEW = { 1198, SUB_CY - 17, 48, 34 };

static constexpr Rect SETTINGS_SIDEBAR = { 24, 96, 248, 558 };
static constexpr Rect SETTINGS_PANEL   = { 288, 96, LOGICAL_W - 312, 558 };
static constexpr int SETTINGS_VISIBLE_ROWS = 9;
static constexpr int SETTINGS_ROW_STEP = 50;

static Rect tabRect(int i) {
    // 6 icon-only tabs centered horizontally in top bar (6*56 + 5*12 = 396)
    constexpr int w = 56;
    constexpr int h = 40;
    constexpr int gap = 12;
    constexpr int total = static_cast<int>(LibraryTab::Count) * w + (static_cast<int>(LibraryTab::Count) - 1) * gap;
    constexpr int startX = (LOGICAL_W - total) / 2;
    return { startX + i * (w + gap), HEADER_CY - h / 2, w, h };
}

static IconId tabIcon(LibraryTab t) {
    switch (t) {
        case LibraryTab::All:       return IconId::Grid;
        case LibraryTab::Recent:    return IconId::Clock;
        case LibraryTab::Favorites: return IconId::Star;
        case LibraryTab::Comics:    return IconId::Comic;
        case LibraryTab::Books:     return IconId::Book;
        case LibraryTab::Settings:  return IconId::Gear;
        default:                    return IconId::Grid;
    }
}

static const char* settingsCatName(SettingsCategory c) {
    switch (c) {
        case SettingsCategory::Appearance: return tr("Appearance", "Apariencia", "Aparência");
        case SettingsCategory::Library:    return tr("Library", "Biblioteca", "Biblioteca");
        case SettingsCategory::Reading:    return tr("Reading", "Lectura", "Leitura");
        case SettingsCategory::Epub:       return "EPUB";
        case SettingsCategory::Info:       return "Info";
        default:                           return tr("Appearance", "Apariencia", "Aparência");
    }
}

static IconId settingsCatIcon(SettingsCategory c) {
    switch (c) {
        case SettingsCategory::Appearance: return IconId::Palette;
        case SettingsCategory::Library:    return IconId::Book;
        case SettingsCategory::Reading:    return IconId::Sliders;
        case SettingsCategory::Epub:       return IconId::SinglePage;
        case SettingsCategory::Info:       return IconId::Info;
        default:                           return IconId::Gear;
    }
}

static Rect settingsCatRect(int i) {
    return { SETTINGS_SIDEBAR.x + 16, SETTINGS_SIDEBAR.y + 66 + i * 56, SETTINGS_SIDEBAR.w - 32, 44 };
}

void App::scanFonts() {
    fontFiles_.clear();
    std::error_code ec;
    if (!fs::exists(FONTS_DIR, ec)) return;
    for (const auto& entry : fs::directory_iterator(FONTS_DIR, ec)) {
        if (!entry.is_regular_file(ec)) continue;
        std::string ext = toLowerAscii(entry.path().extension().string());
        if (ext == ".ttf" || ext == ".otf") {
            fontFiles_.push_back(entry.path().filename().string());
        }
    }
    std::sort(fontFiles_.begin(), fontFiles_.end(), naturalLess);
}

bool App::init() {
#ifdef __SWITCH__
    psmInitialize();
    timeInitialize();
    romfsInit();
    AppletType at = appletGetAppletType();
    sys_.appletMode = (at != AppletType_Application && at != AppletType_SystemApplication);
#endif

    config_.load();
    setAppLanguage(config_.settings.language);

    if (config_.settings.rememberLastTab) {
        int lt = std::clamp(config_.settings.lastTab, 0, static_cast<int>(LibraryTab::Settings) - 1);
        activeTab_ = static_cast<LibraryTab>(lt);
        lastLibraryTab_ = activeTab_;
    }

    if (!renderer_.init()) {
        return false;
    }
    renderer_.setAccentColor(config_.settings.accentColor);
    renderer_.setTheme(config_.settings.aeroTheme);
    renderer_.setBackgroundStyle(config_.settings.backgroundStyle);
    input_.init();
    pollSystemInfo();
    scanFonts();

    rescanLibrary();

    if (config_.settings.autoOpenLastBook && !config_.settings.lastBookPath.empty()) {
        std::error_code ec;
        if (fs::exists(config_.settings.lastBookPath, ec)) {
            std::string err;
            if (reader_.open(config_.settings.lastBookPath, config_, renderer_, sys_.appletMode, err)) {
                screen_ = AppScreen::Reader;
            }
        }
    }
    return true;
}

void App::shutdown() {
    reader_.close(config_);
    library_.shutdown();
    config_.save();
    renderer_.shutdown();

#ifdef __SWITCH__
    appletSetAutoSleepDisabled(false);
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

void App::selectTab(LibraryTab tab) {
    if (tab == activeTab_) return;
    if (activeTab_ == LibraryTab::Settings) {
        config_.save();
    } else if (tab == LibraryTab::Settings) {
        lastLibraryTab_ = activeTab_;
        scanFonts();
    }
    activeTab_ = tab;
    if (activeTab_ != LibraryTab::Settings) {
        if (config_.settings.rememberLastTab) {
            config_.settings.lastTab = static_cast<int>(activeTab_);
            config_.save();
        }
        library_.rebuildView(activeTab_, config_.settings.sortMode, config_);
        libCursor_ = 0;
        libScrollY_ = libTargetScrollY_ = 0.0f;
    }
}

void App::rescanLibrary() {
    library_.scan(config_);
    LibraryTab target = (activeTab_ == LibraryTab::Settings) ? lastLibraryTab_ : activeTab_;
    library_.rebuildView(target, config_.settings.sortMode, config_);
    libCursor_ = std::clamp(libCursor_, 0, std::max(0, library_.visibleCount() - 1));
    libScrollY_ = libTargetScrollY_ = 0.0f;
}

void App::cycleAeroTheme() {
    int next = (static_cast<int>(config_.settings.aeroTheme) + 1) % static_cast<int>(AeroThemeId::Count);
    config_.settings.aeroTheme = static_cast<AeroThemeId>(next);
    renderer_.setTheme(config_.settings.aeroTheme);
    config_.save();
    showToast(aeroThemeName(config_.settings.aeroTheme));
}

void App::openSelectedBook(int visibleIdx) {
    if (visibleIdx < 0 || visibleIdx >= library_.visibleCount()) return;
    const BookEntry& b = library_.visibleBook(visibleIdx);

    std::string err;
    if (reader_.open(b.path, config_, renderer_, sys_.appletMode, err)) {
        screen_ = AppScreen::Reader;
    } else {
        showToast(err.empty() ? tr("Could not open file.", "No se pudo abrir el archivo.", "Não foi possível abrir o arquivo.") : err, 3.6f);
    }
}

void App::toggleFavoriteSelected(int visibleIdx) {
    if (visibleIdx < 0 || visibleIdx >= library_.visibleCount()) return;
    const BookEntry& b = library_.visibleBook(visibleIdx);
    BookState& st = config_.getOrCreateBook(b.path, b.format);
    st.favorite = !st.favorite;
    config_.save();
    showToast(st.favorite ? tr("Added to favorites", "Añadido a favoritos", "Adicionado aos favoritos")
                          : tr("Removed from favorites", "Quitado de favoritos", "Removido dos favoritos"));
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

int App::settingsRowCount(SettingsCategory cat) const {
    switch (cat) {
        case SettingsCategory::Appearance:
            return themeSupportsAccent(config_.settings.aeroTheme) ? 5 : 4;
        case SettingsCategory::Library:    return 6;
        case SettingsCategory::Reading:    return 14;
        case SettingsCategory::Epub:       return 4;
        case SettingsCategory::Info:
        default:                           return 0;
    }
}

void App::updateSettingsTab(const InputState& in) {
    if (in.isDown(Button::B) || in.isDown(Button::X)) {
        selectTab(lastLibraryTab_);
        return;
    }

    if (in.isDown(Button::ZL) || in.isDown(Button::ZR)) {
        int dir = in.isDown(Button::ZR) ? 1 : -1;
        int n = static_cast<int>(SettingsCategory::Count);
        settingsCat_ = static_cast<SettingsCategory>((static_cast<int>(settingsCat_) + dir + n) % n);
        settingsCursor_ = 0;
        settingsScroll_ = 0;
        return;
    }

    if (in.tapped) {
        for (int i = 0; i < static_cast<int>(SettingsCategory::Count); ++i) {
            if (settingsCatRect(i).contains(in.touchX, in.touchY)) {
                settingsCat_ = static_cast<SettingsCategory>(i);
                settingsCursor_ = 0;
                settingsScroll_ = 0;
                return;
            }
        }
    }

    int count = settingsRowCount(settingsCat_);
    if (count == 0) return;

    if (in.isRepeat(Button::Up)) settingsCursor_ = (settingsCursor_ + count - 1) % count;
    if (in.isRepeat(Button::Down)) settingsCursor_ = (settingsCursor_ + 1) % count;

    int dir = 0;
    bool act = in.isDown(Button::A);
    if (in.isRepeat(Button::Left)) dir = -1;
    if (in.isRepeat(Button::Right)) dir = 1;

    const int rowY0 = SETTINGS_PANEL.y + 68;
    if (in.tapped && SETTINGS_PANEL.contains(in.touchX, in.touchY)) {
        int row = (in.touchY - rowY0) / SETTINGS_ROW_STEP + settingsScroll_;
        if (row >= 0 && row < count && in.touchY >= rowY0 && in.touchY < rowY0 + SETTINGS_VISIBLE_ROWS * SETTINGS_ROW_STEP) {
            settingsCursor_ = row;
            dir = (in.touchX < SETTINGS_PANEL.x + SETTINGS_PANEL.w / 2) ? -1 : 1;
            act = true;
        }
    }

    // Touch swipe scroll for long categories (e.g. Lectura)
    if (count > SETTINGS_VISIBLE_ROWS && SETTINGS_PANEL.contains(in.touchStartX, in.touchStartY)) {
        if (in.swipeDirY < 0) settingsScroll_ = std::min(count - SETTINGS_VISIBLE_ROWS, settingsScroll_ + 3);
        if (in.swipeDirY > 0) settingsScroll_ = std::max(0, settingsScroll_ - 3);
    }

    if (settingsCursor_ < settingsScroll_) settingsScroll_ = settingsCursor_;
    if (settingsCursor_ >= settingsScroll_ + SETTINGS_VISIBLE_ROWS) {
        settingsScroll_ = settingsCursor_ - SETTINGS_VISIBLE_ROWS + 1;
    }

    if (dir == 0 && !act) return;
    int step = (dir != 0) ? dir : 1;
    auto& s = config_.settings;

    if (settingsCat_ == SettingsCategory::Appearance) {
        bool hasAccent = themeSupportsAccent(s.aeroTheme);
        if (settingsCursor_ == 0) {
            int n = static_cast<int>(Language::Count);
            s.language = static_cast<Language>((static_cast<int>(s.language) + step + n) % n);
            setAppLanguage(s.language);
        } else if (settingsCursor_ == 1) {
            int n = static_cast<int>(AeroThemeId::Count);
            s.aeroTheme = static_cast<AeroThemeId>((static_cast<int>(s.aeroTheme) + step + n) % n);
            renderer_.setTheme(s.aeroTheme);
        } else if (hasAccent && settingsCursor_ == 2) {
            int n = static_cast<int>(AccentColor::Count);
            s.accentColor = static_cast<AccentColor>((static_cast<int>(s.accentColor) + step + n) % n);
            renderer_.setAccentColor(s.accentColor);
        } else if (settingsCursor_ == (hasAccent ? 3 : 2)) {
            int n = static_cast<int>(BackgroundStyle::Count);
            s.backgroundStyle = static_cast<BackgroundStyle>((static_cast<int>(s.backgroundStyle) + step + n) % n);
            renderer_.setBackgroundStyle(s.backgroundStyle);
            if (s.backgroundStyle == BackgroundStyle::Custom) {
                renderer_.reloadWallpaper();
            }
        } else if (settingsCursor_ == (hasAccent ? 4 : 3)) {
            s.animateBubbles = !s.animateBubbles;
        }
    } else if (settingsCat_ == SettingsCategory::Library) {
        if (settingsCursor_ == 0) {
            s.viewMode = (s.viewMode == LibraryViewMode::Grid) ? LibraryViewMode::List : LibraryViewMode::Grid;
        } else if (settingsCursor_ == 1) {
            int n = static_cast<int>(SortMode::Count);
            s.sortMode = static_cast<SortMode>((static_cast<int>(s.sortMode) + step + n) % n);
            library_.rebuildView(lastLibraryTab_, s.sortMode, config_);
        } else if (settingsCursor_ == 2) {
            s.rememberLastTab = !s.rememberLastTab;
            if (s.rememberLastTab) s.lastTab = static_cast<int>(lastLibraryTab_);
        } else if (settingsCursor_ == 3) {
            s.autoOpenLastBook = !s.autoOpenLastBook;
        } else if (settingsCursor_ == 4) {
            rescanLibrary();
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%s: %d", tr("Library", "Biblioteca", "Biblioteca"), library_.totalScanned());
            showToast(buf);
        } else if (settingsCursor_ == 5) {
            library_.clearCoverCache();
            showToast(tr("Cover cache cleared", "Caché de portadas limpiada", "Cache de capas limpo"));
        }
    } else if (settingsCat_ == SettingsCategory::Reading) {
        if (settingsCursor_ == 0) {
            int n = static_cast<int>(PageLayout::Count);
            s.defaultPageLayout = static_cast<PageLayout>((static_cast<int>(s.defaultPageLayout) + step + n) % n);
        } else if (settingsCursor_ == 1) {
            static constexpr int kRots[3] = { 0, 90, 270 };
            int cur = (s.defaultRotation == 90) ? 1 : (s.defaultRotation == 270 ? 2 : 0);
            s.defaultRotation = kRots[(cur + step + 3) % 3];
        } else if (settingsCursor_ == 2) {
            int n = static_cast<int>(ReadingTheme::Count);
            s.defaultReadingTheme = static_cast<ReadingTheme>((static_cast<int>(s.defaultReadingTheme) + step + n) % n);
        } else if (settingsCursor_ == 3) {
            int n = static_cast<int>(FitMode::Count);
            s.defaultFitMode = static_cast<FitMode>((static_cast<int>(s.defaultFitMode) + step + n) % n);
        } else if (settingsCursor_ == 4) {
            s.dimmerPercent = std::clamp(s.dimmerPercent + step * 5, 0, 75);
        } else if (settingsCursor_ == 5) {
            s.warmthPercent = std::clamp(s.warmthPercent + step * 5, 0, 70);
        } else if (settingsCursor_ == 6) {
            s.verticalScrollSpeed = std::clamp(s.verticalScrollSpeed + step * 100, 400, 1200);
        } else if (settingsCursor_ == 7) {
            static constexpr int kGaps[5] = { 0, 6, 12, 20, 32 };
            int cur = 2;
            for (int i = 0; i < 5; ++i) {
                if (kGaps[i] == s.verticalPageGap) { cur = i; break; }
            }
            s.verticalPageGap = kGaps[(cur + step + 5) % 5];
        } else if (settingsCursor_ == 8) {
            s.keepAwake = !s.keepAwake;
        } else if (settingsCursor_ == 9) {
            s.defaultMangaForComics = !s.defaultMangaForComics;
        } else if (settingsCursor_ == 10) {
            s.invertLR = !s.invertLR;
        } else if (settingsCursor_ == 11) {
            s.invertVerticalControls = !s.invertVerticalControls;
        } else if (settingsCursor_ == 12) {
            s.touchZonesEnabled = !s.touchZonesEnabled;
        } else if (settingsCursor_ == 13) {
            s.showStatusBarInReader = !s.showStatusBarInReader;
        }
    } else if (settingsCat_ == SettingsCategory::Epub) {
        if (settingsCursor_ == 0) {
            int total = static_cast<int>(fontFiles_.size()) + 1; // 0 = Sistema
            int cur = 0;
            for (int i = 0; i < static_cast<int>(fontFiles_.size()); ++i) {
                if (fontFiles_[i] == s.epubFontFile) { cur = i + 1; break; }
            }
            int next = (cur + step + total) % total;
            s.epubFontFile = (next == 0) ? "" : fontFiles_[next - 1];
        } else if (settingsCursor_ == 1) {
            s.defaultEpubFontSize = std::clamp(s.defaultEpubFontSize + step * 2.0f, 12.0f, 34.0f);
        } else if (settingsCursor_ == 2) {
            s.defaultEpubMargin = std::clamp(s.defaultEpubMargin + step * 6, 10, 76);
        } else if (settingsCursor_ == 3) {
            s.defaultEpubLineHeight = std::clamp(s.defaultEpubLineHeight + step * 0.1f, 1.15f, 2.05f);
        }
    }

    config_.save();
}

void App::updateLibrary(float dt, const InputState& in) {
    if (in.isDown(Button::Plus)) {
        running_ = false;
        return;
    }

    // Tabs via L / R or touch (available on all tabs including Settings)
    if (in.isDown(Button::L) || in.isDown(Button::R)) {
        int dir = in.isDown(Button::R) ? 1 : -1;
        int n = static_cast<int>(LibraryTab::Count);
        selectTab(static_cast<LibraryTab>((static_cast<int>(activeTab_) + dir + n) % n));
        return;
    }
    if (in.tapped) {
        for (int i = 0; i < static_cast<int>(LibraryTab::Count); ++i) {
            if (tabRect(i).contains(in.touchX, in.touchY)) {
                selectTab(static_cast<LibraryTab>(i));
                return;
            }
        }
    }

    if (activeTab_ == LibraryTab::Settings) {
        updateSettingsTab(in);
        return;
    }

    if (in.isDown(Button::X)) {
        selectTab(LibraryTab::Settings);
        return;
    }
    if (in.isDown(Button::Minus)) {
        cycleAeroTheme();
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
        showToast(sortModeName(config_.settings.sortMode));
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
        if (BTN_SORT.contains(in.touchX, in.touchY)) {
            int n = static_cast<int>(SortMode::Count);
            config_.settings.sortMode = static_cast<SortMode>((static_cast<int>(config_.settings.sortMode) + 1) % n);
            library_.rebuildView(activeTab_, config_.settings.sortMode, config_);
            config_.save();
            return;
        }
        if (BTN_VIEW.contains(in.touchX, in.touchY)) {
            config_.settings.viewMode = (config_.settings.viewMode == LibraryViewMode::Grid)
                ? LibraryViewMode::List : LibraryViewMode::Grid;
            config_.save();
            ensureCursorVisible();
            return;
        }

        if (count == 0) {
            Rect emptyScan{ LOGICAL_W / 2 - 110, 444, 220, 46 };
            if (emptyScan.contains(in.touchX, in.touchY)) {
                rescanLibrary();
                char buf[64];
                std::snprintf(buf, sizeof(buf), "%s: %d", tr("Found", "Encontrados", "Encontrados"), library_.totalScanned());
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
            std::snprintf(buf, sizeof(buf), "%s: %d", tr("Found", "Encontrados", "Encontrados"), library_.totalScanned());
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

    float alpha = 1.0f - std::exp(-16.0f * dt);
    libScrollY_ += (libTargetScrollY_ - libScrollY_) * alpha;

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

void App::renderSettingsTab() {
    const AeroPalette& p = renderer_.palette();

    // Left grouped category sidebar
    renderer_.drawGlassPanel(SETTINGS_SIDEBAR, 22, false, true, 0.92f);
    int sideHeadCY = SETTINGS_SIDEBAR.y + 30;
    renderer_.drawIcon(IconId::Gear, SETTINGS_SIDEBAR.x + 30, sideHeadCY, 20, p.textPrimary);
    renderer_.drawTextCenteredY(tr("Settings", "Ajustes", "Ajustes"), SETTINGS_SIDEBAR.x + 48, sideHeadCY, 21,
                                p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);
    renderer_.drawDivider(SETTINGS_SIDEBAR.x + 18, SETTINGS_SIDEBAR.y + 54, SETTINGS_SIDEBAR.w - 36, false);

    for (int i = 0; i < static_cast<int>(SettingsCategory::Count); ++i) {
        auto cat = static_cast<SettingsCategory>(i);
        bool active = (cat == settingsCat_);
        renderer_.drawIconPillButton(settingsCatRect(i), settingsCatIcon(cat),
                                     settingsCatName(cat), false, active, 16, false);
    }

    // Subtle ZL / ZR hint at bottom of sidebar
    int sy = SETTINGS_SIDEBAR.y + SETTINGS_SIDEBAR.h - 26;
    int sx = SETTINGS_SIDEBAR.x + 58;
    sx += renderer_.drawButtonGlyph(sx, sy, "ZL", false) + 6;
    renderer_.drawTextCenteredY("/", sx, sy, 14, p.textSecondary, true);
    sx += 12;
    sx += renderer_.drawButtonGlyph(sx, sy, "ZR", false) + 8;
    renderer_.drawTextCenteredY(tr("Section", "Sección", "Seção"), sx, sy, 14, p.textSecondary, true);

    // Right options panel
    renderer_.drawGlassPanel(SETTINGS_PANEL, 22, false, true, 0.94f);
    int panHeadCY = SETTINGS_PANEL.y + 30;
    renderer_.drawIcon(settingsCatIcon(settingsCat_), SETTINGS_PANEL.x + 32, panHeadCY, 21, p.textPrimary);
    renderer_.drawTextCenteredY(settingsCatName(settingsCat_), SETTINGS_PANEL.x + 52, panHeadCY, 22,
                                p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);
    renderer_.drawDivider(SETTINGS_PANEL.x + 22, SETTINGS_PANEL.y + 54, SETTINGS_PANEL.w - 44, false);

    if (settingsCat_ == SettingsCategory::Info) {
        int col1 = SETTINGS_PANEL.x + 36;
        int col2 = SETTINGS_PANEL.x + SETTINGS_PANEL.w / 2 + 12;
        int y0 = SETTINGS_PANEL.y + 78;

        auto drawBinding = [&](int x, int y, const char* key, const char* desc) {
            int kw = renderer_.drawButtonGlyph(x, y + 12, key, false);
            renderer_.drawTextCenteredY(desc, x + kw + 12, y + 12, 16, p.textPrimary, false);
        };

        renderer_.drawText(tr("Library", "Biblioteca", "Biblioteca"), col1, y0, 19, p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);
        drawBinding(col1, y0 + 38, "A", tr("Open book", "Abrir libro", "Abrir livro"));
        drawBinding(col1, y0 + 78, "Y", tr("Favorite", "Favorito", "Favorito"));
        drawBinding(col1, y0 + 118, "L/R", tr("Tabs", "Pestañas", "Abas"));
        drawBinding(col1, y0 + 158, "ZL", tr("Grid / List", "Cuadrícula / Lista", "Grade / Lista"));
        drawBinding(col1, y0 + 198, "ZR", tr("Sort", "Ordenar", "Ordenar"));
        drawBinding(col1, y0 + 238, "X", tr("Settings", "Ajustes", "Ajustes"));
        drawBinding(col1, y0 + 278, "−", tr("Switch theme", "Cambiar tema", "Trocar tema"));
        drawBinding(col1, y0 + 318, "+", tr("Exit", "Salir", "Sair"));

        renderer_.drawText(tr("Reader", "Lector", "Leitor"), col2, y0, 19, p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);
        drawBinding(col2, y0 + 38, "◀▶", tr("Turn page", "Pasar página", "Virar página"));
        drawBinding(col2, y0 + 78, "▲▼", tr("Scroll (vertical)", "Desplazar (vertical)", "Rolar (vertical)"));
        drawBinding(col2, y0 + 118, "L/R", tr("Page / Index & Marks", "Página / Índice y Marc.", "Página / Índice e Marc."));
        drawBinding(col2, y0 + 158, "A/X", tr("Toggle HUD", "Mostrar barra", "Mostrar barra"));
        drawBinding(col2, y0 + 198, "Y", tr("Reading settings", "Ajustes de lectura", "Ajustes de leitura"));
        drawBinding(col2, y0 + 238, "ZL/ZR", "Zoom");
        drawBinding(col2, y0 + 278, "L3", tr("Rotate 90°", "Rotar 90°", "Girar 90°"));
        drawBinding(col2, y0 + 318, "R3", tr("Reset zoom", "Restablecer zoom", "Redefinir zoom"));
        drawBinding(col2, y0 + 358, "−", tr("Quick bookmark", "Marcador rápido", "Marcador rápido"));

        int fy = SETTINGS_PANEL.y + SETTINGS_PANEL.h - 68;
        renderer_.drawDivider(SETTINGS_PANEL.x + 22, fy, SETTINGS_PANEL.w - 44, false);
        char ver[128];
        std::snprintf(ver, sizeof(ver), "%s v%s   ·   EPUB · PDF · CBZ · CBR · CB7 · CBT · XPS · FB2",
                      APP_NAME, APP_VERSION);
        renderer_.drawText(ver, SETTINGS_PANEL.x + 32, fy + 14, 15, p.textSecondary, true);
        renderer_.drawText(tr("Folders: sdmc:/Books/  ·  /switch/VimosReader/books/  ·  /comics  ·  /manga",
                              "Carpetas: sdmc:/Books/  ·  /switch/VimosReader/books/  ·  /comics  ·  /manga",
                              "Pastas: sdmc:/Books/  ·  /switch/VimosReader/books/  ·  /comics  ·  /manga"),
                           SETTINGS_PANEL.x + 32, fy + 38, 14, p.textSecondary, false);
        return;
    }

    struct SettingRow {
        IconId icon;
        std::string label;
        std::string value;
        bool hasSwatch = false;
        Color swatchTop{};
        Color swatchBot{};
        bool isAction = false;
    };
    std::vector<SettingRow> rows;
    const auto& s = config_.settings;
    char buf[48];
    const char* yes = tr("Yes", "Sí", "Sim");
    const char* no  = tr("No", "No", "Não");

    if (settingsCat_ == SettingsCategory::Appearance) {
        rows.push_back({IconId::Info, tr("Language", "Idioma", "Idioma"), languageName(s.language)});
        rows.push_back({IconId::Palette, tr("Theme", "Tema", "Tema"), aeroThemeName(s.aeroTheme), true, p.accentTop, p.accentBottom, false});
        if (themeSupportsAccent(s.aeroTheme)) {
            Color ac = getAccentColorValue(s.accentColor);
            rows.push_back({IconId::Star, tr("Accent color", "Acento de color", "Cor de destaque"), accentColorName(s.accentColor), true, ac, ac, false});
        }
        rows.push_back({IconId::Image, tr("Background", "Fondo", "Fundo"), backgroundStyleName(s.backgroundStyle)});
        rows.push_back({IconId::Bubble, tr("Bubbles", "Burbujas", "Bolhas"), s.animateBubbles ? yes : no});
    } else if (settingsCat_ == SettingsCategory::Library) {
        rows.push_back({s.viewMode == LibraryViewMode::Grid ? IconId::Grid : IconId::List,
                        tr("View", "Vista", "Visualização"),
                        s.viewMode == LibraryViewMode::Grid ? tr("Grid", "Cuadrícula", "Grade") : tr("List", "Lista", "Lista")});
        rows.push_back({IconId::Sort, tr("Sort", "Orden", "Ordenar"), sortModeName(s.sortMode)});
        rows.push_back({IconId::Clock, tr("Remember tab", "Recordar pestaña", "Lembrar aba"), s.rememberLastTab ? yes : no});
        rows.push_back({IconId::Book, tr("Auto-open last book", "Abrir último libro", "Abrir último livro"), s.autoOpenLastBook ? yes : no});
        rows.push_back({IconId::Refresh, tr("Scan library", "Escanear librería", "Escanear biblioteca"), tr("Run", "Ejecutar", "Executar"), false, {}, {}, true});
        rows.push_back({IconId::Trash, tr("Cover cache", "Caché de portadas", "Cache de capas"), tr("Clear", "Limpiar", "Limpar"), false, {}, {}, true});
    } else if (settingsCat_ == SettingsCategory::Reading) {
        rows.push_back({s.defaultPageLayout == PageLayout::Vertical ? IconId::ScrollVertical : IconId::SinglePage,
                        tr("Default view", "Vista inicial", "Modo inicial"), pageLayoutName(s.defaultPageLayout)});
        rows.push_back({IconId::Rotate, tr("Default orientation", "Orientación inicial", "Orientação inicial"), rotationLabel(s.defaultRotation)});
        rows.push_back({IconId::Palette, tr("Reading theme", "Tema de lectura", "Tema de leitura"), readingThemeName(s.defaultReadingTheme)});
        rows.push_back({IconId::Image, tr("Page fit", "Ajuste de página", "Ajuste de página"), fitModeName(s.defaultFitMode)});
        std::snprintf(buf, sizeof(buf), "%d%%", s.dimmerPercent);
        rows.push_back({IconId::Clock, tr("Dimmer", "Atenuador", "Escurecer"), buf});
        std::snprintf(buf, sizeof(buf), "%d%%", s.warmthPercent);
        rows.push_back({IconId::Palette, tr("Warm light", "Luz cálida", "Luz quente"), buf});
        std::snprintf(buf, sizeof(buf), "%d px/s", s.verticalScrollSpeed);
        rows.push_back({IconId::ScrollVertical, tr("Vertical speed", "Vel. vertical", "Vel. vertical"), buf});
        std::snprintf(buf, sizeof(buf), "%d px", s.verticalPageGap);
        rows.push_back({IconId::Grid, tr("Page gap", "Separación págs.", "Espaço págs."), buf});
        rows.push_back({IconId::Star, tr("Keep screen awake", "Mantener encendida", "Manter tela ligada"), s.keepAwake ? yes : no});
        rows.push_back({IconId::Comic, tr("Manga in comics", "Manga en cómics", "Mangá em HQs"), s.defaultMangaForComics ? yes : no});
        rows.push_back({IconId::Sort, tr("Invert L / R", "Invertir L / R", "Inverter L / R"), s.invertLR ? yes : no});
        rows.push_back({IconId::Rotate, tr("Invert vertical", "Invertir vertical", "Inverter vertical"), s.invertVerticalControls ? yes : no});
        rows.push_back({IconId::Sliders, tr("Touch zones", "Zonas táctiles", "Zonas de toque"), s.touchZonesEnabled ? yes : no});
        rows.push_back({IconId::Info, tr("Mini bar", "Barra mini", "Barra mini"), s.showStatusBarInReader ? yes : no});
    } else if (settingsCat_ == SettingsCategory::Epub) {
        std::string fontLabel = s.epubFontFile.empty()
            ? tr("System", "Sistema", "Sistema")
            : renderer_.truncateText(s.epubFontFile, 280, 17, true);
        rows.push_back({IconId::SinglePage, tr("Font", "Fuente", "Fonte"), fontLabel});
        std::snprintf(buf, sizeof(buf), "%.0f pt", s.defaultEpubFontSize);
        rows.push_back({IconId::Book, tr("Font size", "Tamaño de letra", "Tamanho da fonte"), buf});
        std::snprintf(buf, sizeof(buf), "%d px", s.defaultEpubMargin);
        rows.push_back({IconId::Grid, tr("Margins", "Márgenes", "Margens"), buf});
        std::snprintf(buf, sizeof(buf), "%.2f", s.defaultEpubLineHeight);
        rows.push_back({IconId::List, tr("Line height", "Interlineado", "Entrelinhas"), buf});
    }

    const int rowY0 = SETTINGS_PANEL.y + 68;
    const int totalRows = static_cast<int>(rows.size());
    const bool hasScroll = (totalRows > SETTINGS_VISIBLE_ROWS);
    const int rowW = SETTINGS_PANEL.w - (hasScroll ? 64 : 48);

    for (int i = 0; i < SETTINGS_VISIBLE_ROWS; ++i) {
        int idx = settingsScroll_ + i;
        if (idx >= totalRows) break;
        Rect rr{ SETTINGS_PANEL.x + 24, rowY0 + i * SETTINGS_ROW_STEP, rowW, 42 };
        int rcy = rr.y + rr.h / 2;
        bool sel = (idx == settingsCursor_);
        if (sel) {
            renderer_.drawFocusGlow(rr, 14, 0.7f);
            renderer_.drawGlossyBox(rr, 14, p.accentTop, p.accentBottom, p.accentBorder, 0.95f, false);
        } else {
            renderer_.drawGlossyBox(rr, 14, p.pillTop, p.pillBottom, p.pillBorder, 0.78f, false);
        }

        Color lc = sel ? p.textOnAccent : p.textPrimary;
        Color vc = sel ? p.textOnAccent : (rows[idx].isAction ? (p.isDark ? p.accentTop : p.accentBottom) : p.textSecondary);

        renderer_.drawIcon(rows[idx].icon, rr.x + 24, rcy, 18, lc);
        renderer_.drawTextCenteredY(rows[idx].label, rr.x + 44, rcy, 17, lc, sel);

        int valRight = rr.x + rr.w - 18;
        if (rows[idx].hasSwatch) {
            renderer_.drawColorSwatch(valRight - 10, rcy, 10, rows[idx].swatchTop, rows[idx].swatchBot);
            valRight -= 30;
        }
        renderer_.drawTextCenteredY(rows[idx].value, valRight, rcy, 17, vc, true, TextAlign::Right);
    }

    // Sleek vertical scrollbar when more than 9 rows
    if (hasScroll) {
        int trackX = SETTINGS_PANEL.x + SETTINGS_PANEL.w - 22;
        int trackY = rowY0 + 2;
        int trackH = SETTINGS_VISIBLE_ROWS * SETTINGS_ROW_STEP - 12;
        renderer_.drawGlossyBox({trackX, trackY, 6, trackH}, 3, p.progressTrack, p.progressTrack, {0, 0, 0, 0}, 0.0f, false);
        int thumbH = std::max(36, trackH * SETTINGS_VISIBLE_ROWS / totalRows);
        int maxScroll = totalRows - SETTINGS_VISIBLE_ROWS;
        int thumbY = trackY + (trackH - thumbH) * settingsScroll_ / std::max(1, maxScroll);
        renderer_.drawGlossyBox({trackX, thumbY, 6, thumbH}, 3, p.accentTop, p.accentBottom, {0, 0, 0, 0}, 0.6f, false);
    }

    // Contextual footer note inside Settings panel
    int noteY = SETTINGS_PANEL.y + SETTINGS_PANEL.h - 24;
    if (settingsCat_ == SettingsCategory::Appearance && s.backgroundStyle == BackgroundStyle::Custom) {
        const char* msg = renderer_.hasCustomWallpaper()
            ? tr("Custom wallpaper loaded from sdmc:/switch/VimosReader/",
                 "Fondo personalizado cargado desde sdmc:/switch/VimosReader/",
                 "Papel de parede carregado de sdmc:/switch/VimosReader/")
            : tr("Place wallpaper.jpg or wallpaper.png in sdmc:/switch/VimosReader/",
                 "Coloca wallpaper.jpg o wallpaper.png en sdmc:/switch/VimosReader/",
                 "Coloque wallpaper.jpg ou wallpaper.png em sdmc:/switch/VimosReader/");
        renderer_.drawTextCenteredY(msg, SETTINGS_PANEL.x + 30, noteY, 14, p.textSecondary, false);
    } else if (settingsCat_ == SettingsCategory::Library) {
        char info[128];
        std::snprintf(info, sizeof(info), "%d %s   ·   sdmc:/Books/",
                      library_.totalScanned(), tr("indexed files", "archivos indexados", "arquivos indexados"));
        renderer_.drawTextCenteredY(info, SETTINGS_PANEL.x + 30, noteY, 14, p.textSecondary, false);
    } else if (settingsCat_ == SettingsCategory::Epub) {
        char info[144];
        std::snprintf(info, sizeof(info), "%d %s sdmc:/switch/VimosReader/fonts/ (.ttf / .otf)",
                      static_cast<int>(fontFiles_.size()),
                      tr("font(s) in", "fuente(s) en", "fonte(s) em"));
        renderer_.drawTextCenteredY(info, SETTINGS_PANEL.x + 30, noteY, 14, p.textSecondary, false);
    }
}

void App::renderFooter(bool isSettings) {
    const AeroPalette& p = renderer_.palette();
    Rect bar{ 16, LOGICAL_H - 54, LOGICAL_W - 32, 42 };
    renderer_.drawGlassPanel(bar, 18, false, true, 0.9f);

    struct Hint { const char* key; const char* text; };
    Hint settingsHints[5] = {
        {"ZL/ZR", tr("Section", "Sección", "Seção")},
        {"◀▶", tr("Change", "Cambiar", "Alterar")},
        {"A", tr("Apply", "Aplicar", "Aplicar")},
        {"L/R", tr("Tabs", "Pestañas", "Abas")},
        {"B", tr("Back", "Volver", "Voltar")},
    };
    Hint libraryHints[7] = {
        {"A", tr("Open", "Abrir", "Abrir")},
        {"Y", "Fav"},
        {"X", tr("Settings", "Ajustes", "Ajustes")},
        {"L/R", tr("Tabs", "Pestañas", "Abas")},
        {"ZL", tr("View", "Vista", "Modo")},
        {"ZR", tr("Sort", "Orden", "Ordenar")},
        {"+", tr("Exit", "Salir", "Sair")},
    };
    const Hint* hints = isSettings ? settingsHints : libraryHints;
    const size_t hintCount = isSettings ? 5u : 7u;

    int totalW = 0;
    const int itemGap = 24;
    for (size_t i = 0; i < hintCount; ++i) {
        int len = static_cast<int>(std::strlen(hints[i].key));
        int gw = (len <= 1) ? 24 : std::max(28, renderer_.measureTextWidth(hints[i].key, 11, true) + 14);
        int tw = renderer_.measureTextWidth(hints[i].text, 15, true);
        totalW += gw + 7 + tw;
        if (i + 1 < hintCount) totalW += itemGap;
    }

    int x = (LOGICAL_W - totalW) / 2;
    int cy = bar.y + bar.h / 2;
    for (size_t i = 0; i < hintCount; ++i) {
        x += renderer_.drawButtonGlyph(x, cy, hints[i].key, false) + 7;
        renderer_.drawTextCenteredY(hints[i].text, x, cy, 15, p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);
        x += renderer_.measureTextWidth(hints[i].text, 15, true) + itemGap;
    }
}

void App::renderLibrary() {
    const AeroPalette& p = renderer_.palette();
    renderer_.drawAeroBackground(config_.settings.animateBubbles);

    // Top Frutiger Aero glass header (everything vertically centered on HEADER_CY)
    renderer_.drawGlassPanel({ 16, 12, LOGICAL_W - 32, 68 }, 22, false, true, 1.0f);

    // Glossy emblem orb + app title
    renderer_.drawGlossyBox({ 28, HEADER_CY - 20, 40, 40 }, 20, p.accentTop, p.accentBottom, p.accentBorder, 1.0f, true, 2);
    renderer_.drawIcon(IconId::Book, 48, HEADER_CY, 20, {255, 255, 255, 255});
    renderer_.drawTextCenteredY(APP_NAME, 78, HEADER_CY, 21, p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);

    // Icon-only category tabs centered in header
    for (int i = 0; i < static_cast<int>(LibraryTab::Count); ++i) {
        auto tab = static_cast<LibraryTab>(i);
        bool active = (activeTab_ == tab);
        renderer_.drawIconButton(tabRect(i), tabIcon(tab), false, active, false, 20);
    }

    // Clock + battery
    renderer_.drawSystemStatus(LOGICAL_W - 34, HEADER_CY, sys_, false);

    if (activeTab_ == LibraryTab::Settings) {
        renderSettingsTab();
        renderFooter(true);
        return;
    }

    // Sub-toolbar strip: active tab title + count pill + optional applet badge + sort & view
    renderer_.drawGlassPanel({ 16, 88, LOGICAL_W - 32, 48 }, 18, false, true, 0.85f);
    Color accentIc = p.isDark ? p.accentTop : p.accentBottom;
    renderer_.drawIcon(tabIcon(activeTab_), 38, SUB_CY, 19, accentIc);

    const char* tabTitle = libraryTabName(activeTab_);
    renderer_.drawTextCenteredY(tabTitle, 56, SUB_CY, 19, p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);
    int titleW = renderer_.measureTextWidth(tabTitle, 19, true);

    char countBuf[24];
    std::snprintf(countBuf, sizeof(countBuf), "%d", library_.visibleCount());
    int cntTW = renderer_.measureTextWidth(countBuf, 14, true);
    int cntW = std::max(30, cntTW + 16);
    Rect cntPill{ 56 + titleW + 12, SUB_CY - 12, cntW, 24 };
    renderer_.drawGlossyBox(cntPill, 12, p.pillTop, p.pillBottom, p.pillBorder, 0.7f, false);
    renderer_.drawTextCenteredY(countBuf, cntPill.x + cntPill.w / 2, SUB_CY, 14, p.textSecondary, true, TextAlign::Center);

    if (sys_.appletMode) {
        Rect warn{ cntPill.x + cntPill.w + 14, SUB_CY - 13, 178, 26 };
        renderer_.drawGlossyBox(warn, 13, {222, 142, 18, 235}, {176, 98, 4, 240}, {255, 236, 190, 220}, 0.8f, false);
        renderer_.drawIcon(IconId::Alert, warn.x + 16, SUB_CY, 14, {255, 255, 255, 255});
        renderer_.drawTextCenteredY(tr("Album (hold R)", "Álbum (mantén R)", "Álbum (segure R)"), warn.x + 29, SUB_CY, 13, {255, 255, 255, 255}, true);
    }

    renderer_.drawIconPillButton(BTN_SORT, IconId::Sort, sortModeShortName(config_.settings.sortMode), false, false, 15, false);
    renderer_.drawIconButton(BTN_VIEW,
                             config_.settings.viewMode == LibraryViewMode::Grid ? IconId::Grid : IconId::List,
                             false, false, false, 17);

    // Main content
    int count = library_.visibleCount();
    if (count == 0) {
        Rect card{ LOGICAL_W / 2 - 230, 248, 460, 274 };
        renderer_.drawGlassPanel(card, 26, false, true, 0.95f);
        renderer_.drawIcon(IconId::Book, LOGICAL_W / 2, card.y + 68, 56, accentIc);
        std::string heading = (activeTab_ == LibraryTab::All)
            ? tr("No books", "Sin libros", "Sem livros")
            : tr("Empty section", "Sección vacía", "Seção vazia");
        renderer_.drawText(heading, LOGICAL_W / 2, card.y + 110, 26, p.textPrimary, true,
                           TextAlign::Center, true, p.textShadowLight);
        std::string hint = (activeTab_ == LibraryTab::All)
            ? "sdmc:/Books/"
            : tr("Switch with L / R", "Cambia con L / R", "Troque com L / R");
        renderer_.drawText(hint, LOGICAL_W / 2, card.y + 150, 17, p.textSecondary, true, TextAlign::Center);
        renderer_.drawIconPillButton({ LOGICAL_W / 2 - 110, 444, 220, 46 }, IconId::Refresh,
                                     tr("Scan", "Escanear", "Escanear"), true, false, 18, false, "A");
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
                    Color covBg = p.isDark ? Color{36, 44, 58, 220} : Color{220, 238, 248, 180};
                    Color covBrd = p.isDark ? Color{92, 110, 140, 180} : Color{255, 255, 255, 210};
                    renderer_.drawRectFilled(coverR, covBg);
                    SDL_Rect dst{ coverR.x + (coverR.w - dw) / 2, coverR.y + (coverR.h - dh) / 2, dw, dh };
                    SDL_RenderCopy(renderer_.raw(), cov, nullptr, &dst);
                    renderer_.drawRectOutline(coverR, covBrd, 2);
                } else {
                    renderer_.drawBookPlaceholder(coverR, b);
                }

                renderer_.drawBadge(coverR.x + 6, coverR.y + 6, formatLabel(b.format), getFormatBadgeColor(b.format), 12);

                if (st && st->favorite) {
                    renderer_.drawStar(coverR.x + coverR.w - 18, coverR.y + 18, 13, true);
                }

                std::string t = renderer_.truncateText(b.title, CARD_W - 24, 16, true);
                renderer_.drawText(t, x + 12, y + 195, 16, p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);

                int totalPg = (st && st->totalPages > 0) ? st->totalPages : b.totalPages;
                float frac = 0.0f;
                char sub[48];
                if (st && totalPg > 1 && st->lastOpened > 0) {
                    frac = static_cast<float>(st->page) / static_cast<float>(totalPg - 1);
                    std::snprintf(sub, sizeof(sub), "%d/%d · %d%%",
                                  st->page + 1, totalPg, static_cast<int>(frac * 100.0f + 0.5f));
                } else if (totalPg > 0) {
                    std::snprintf(sub, sizeof(sub), "%d %s", totalPg, tr("pg.", "pág.", "pág."));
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

                renderer_.drawBadge(rowR.x + 18, rowR.y + (rowR.h - 22) / 2, formatLabel(b.format), getFormatBadgeColor(b.format), 14);
                std::string t = renderer_.truncateText(b.title, 700, 20, true);
                renderer_.drawText(t, rowR.x + 102, rowR.y + 11, 20, p.textPrimary, true, TextAlign::Left, true, p.textShadowLight);

                std::string sub = b.author.empty() ? b.folder : b.author;
                if (sub.empty()) sub = b.filename;
                renderer_.drawText(renderer_.truncateText(sub, 680, 14, false),
                                   rowR.x + 102, rowR.y + 39, 14, p.textSecondary, false);

                if (st && st->favorite) {
                    renderer_.drawStar(rowR.x + rowR.w - 236, rowR.y + rowR.h / 2, 13, true);
                }

                float frac = 0.0f;
                int totalPg = (st && st->totalPages > 0) ? st->totalPages : b.totalPages;
                if (st && totalPg > 1 && st->lastOpened > 0) {
                    frac = static_cast<float>(st->page) / static_cast<float>(totalPg - 1);
                }
                renderer_.drawProgressBar({ rowR.x + rowR.w - 208, rowR.y + (rowR.h - 12) / 2, 128, 12 }, frac);
                char pct[16];
                std::snprintf(pct, sizeof(pct), "%d%%", static_cast<int>(frac * 100.0f + 0.5f));
                renderer_.drawTextCenteredY(pct, rowR.x + rowR.w - 20, rowR.y + rowR.h / 2, 16, p.textPrimary, true, TextAlign::Right);
            }
        }
        renderer_.setClip(nullptr);
    }

    renderFooter(false);
}

void App::renderToast() {
    if (toastTimer_ <= 0.0f || toastText_.empty()) return;
    int tw = renderer_.measureTextWidth(toastText_, 18, true);
    int w = std::min(LOGICAL_W - 100, tw + 48);
    Rect r{ (LOGICAL_W - w) / 2, LOGICAL_H - 108, w, 42 };
    renderer_.drawGlossyBox(r, 21, {12, 68, 118, 232}, {6, 36, 70, 240}, {165, 240, 255, 245}, 0.9f, true, 4);
    renderer_.drawTextCenteredY(renderer_.truncateText(toastText_, w - 32, 18, true),
                                r.x + r.w / 2, r.y + r.h / 2, 18, {255, 255, 255, 255}, true,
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
        }
        renderToast();
        renderer_.endFrame();
    }
}

} // namespace vimo
