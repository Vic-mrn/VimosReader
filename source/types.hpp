#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace vimo {

constexpr int LOGICAL_W = 1280;
constexpr int LOGICAL_H = 720;

constexpr const char* APP_NAME      = "Vimo's Reader";
constexpr const char* APP_VERSION   = "1.3.0";
constexpr const char* DATA_DIR      = "sdmc:/switch/VimosReader";
constexpr const char* DEFAULT_BOOKS = "sdmc:/Books";
constexpr const char* ALT_BOOKS     = "sdmc:/switch/VimosReader/books";
constexpr const char* COVERS_DIR    = "sdmc:/switch/VimosReader/covers";
constexpr const char* FONTS_DIR     = "sdmc:/switch/VimosReader/fonts";
constexpr const char* CONFIG_PATH   = "sdmc:/switch/VimosReader/state.json";

struct Color {
    uint8_t r = 255;
    uint8_t g = 255;
    uint8_t b = 255;
    uint8_t a = 255;
};

struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    bool contains(int px, int py) const {
        return px >= x && py >= y && px < x + w && py < y + h;
    }
};

enum class BookFormat : int {
    Unknown = 0,
    EPUB,
    PDF,
    CBZ,
    CBR,
    CB7,
    CBT,
    XPS,
    FB2,
};

inline const char* formatLabel(BookFormat f) {
    switch (f) {
        case BookFormat::EPUB: return "EPUB";
        case BookFormat::PDF:  return "PDF";
        case BookFormat::CBZ:  return "CBZ";
        case BookFormat::CBR:  return "CBR";
        case BookFormat::CB7:  return "CB7";
        case BookFormat::CBT:  return "CBT";
        case BookFormat::XPS:  return "XPS";
        case BookFormat::FB2:  return "FB2";
        default:               return "DOC";
    }
}

inline bool isComicFormat(BookFormat f) {
    return f == BookFormat::CBZ || f == BookFormat::CBR ||
           f == BookFormat::CB7 || f == BookFormat::CBT;
}

enum class AeroThemeId : int {
    AquaCielo = 0,
    AuroraVista = 1,
    Esmeralda = 2,
    ModoOscuro = 3,
    Minimalista = 4,
    LiquidGlass = 5,
    Count = 6,
};

inline const char* aeroThemeName(AeroThemeId t) {
    switch (t) {
        case AeroThemeId::AquaCielo:   return "Aqua Cielo";
        case AeroThemeId::AuroraVista: return "Aurora Vista";
        case AeroThemeId::Esmeralda:   return "Esmeralda";
        case AeroThemeId::ModoOscuro:  return "Oscuro";
        case AeroThemeId::Minimalista: return "Minimalista";
        case AeroThemeId::LiquidGlass: return "Liquid Glass";
        default:                       return "Aqua Cielo";
    }
}

enum class BackgroundStyle : int {
    Classic = 0,
    Aurora = 1,
    Waves = 2,
    Minimal = 3,
    DarkGlass = 4,
    Custom = 5,
    Count = 6,
};

inline const char* backgroundStyleName(BackgroundStyle b) {
    switch (b) {
        case BackgroundStyle::Classic:   return "Clásico";
        case BackgroundStyle::Aurora:    return "Aurora";
        case BackgroundStyle::Waves:     return "Olas";
        case BackgroundStyle::Minimal:   return "Minimal";
        case BackgroundStyle::DarkGlass: return "Noche";
        case BackgroundStyle::Custom:    return "Personalizado";
        default:                         return "Clásico";
    }
}

enum class ReadingTheme : int {
    Light = 0,
    Sepia = 1,
    Dark = 2,
    OLED = 3,
    HighContrast = 4,
    Count = 5,
};

inline const char* readingThemeName(ReadingTheme t) {
    switch (t) {
        case ReadingTheme::Light:        return "Claro";
        case ReadingTheme::Sepia:        return "Sepia";
        case ReadingTheme::Dark:         return "Noche";
        case ReadingTheme::OLED:         return "OLED";
        case ReadingTheme::HighContrast: return "Contraste";
        default:                         return "Claro";
    }
}

enum class FitMode : int {
    FitPage = 0,
    FitWidth = 1,
    FitHeight = 2,
    Original = 3,
    Count = 4,
};

inline const char* fitModeName(FitMode m) {
    switch (m) {
        case FitMode::FitPage:   return "Página";
        case FitMode::FitWidth:  return "Ancho";
        case FitMode::FitHeight: return "Alto";
        case FitMode::Original:  return "Real";
        default:                 return "Página";
    }
}

enum class PageLayout : int {
    Single = 0,
    Double = 1,
    Vertical = 2,
    Count = 3,
};

inline const char* pageLayoutName(PageLayout l) {
    switch (l) {
        case PageLayout::Single:   return "Simple";
        case PageLayout::Double:   return "Doble";
        case PageLayout::Vertical: return "Vertical";
        default:                   return "Simple";
    }
}

inline const char* rotationLabel(int deg) {
    switch (deg) {
        case 90:  return "Vertical 90°";
        case 270: return "Vertical 270°";
        case 180: return "Invertida";
        default:  return "Horizontal";
    }
}

enum class LibraryTab : int {
    All = 0,
    Recent = 1,
    Favorites = 2,
    Comics = 3,
    Books = 4,
    Settings = 5,
    Count = 6,
};

inline const char* libraryTabName(LibraryTab t) {
    switch (t) {
        case LibraryTab::All:       return "Todos";
        case LibraryTab::Recent:    return "Recientes";
        case LibraryTab::Favorites: return "Favoritos";
        case LibraryTab::Comics:    return "Cómics";
        case LibraryTab::Books:     return "Libros";
        case LibraryTab::Settings:  return "Ajustes";
        default:                    return "Todos";
    }
}

enum class SortMode : int {
    TitleAsc = 0,
    TitleDesc = 1,
    Recent = 2,
    Format = 3,
    Count = 4,
};

inline const char* sortModeName(SortMode s) {
    switch (s) {
        case SortMode::TitleAsc:  return "Título A-Z";
        case SortMode::TitleDesc: return "Título Z-A";
        case SortMode::Recent:    return "Recientes";
        case SortMode::Format:    return "Formato";
        default:                  return "Título A-Z";
    }
}

inline const char* sortModeShortName(SortMode s) {
    switch (s) {
        case SortMode::TitleAsc:  return "A-Z";
        case SortMode::TitleDesc: return "Z-A";
        case SortMode::Recent:    return "Reciente";
        case SortMode::Format:    return "Tipo";
        default:                  return "A-Z";
    }
}

enum class LibraryViewMode : int {
    Grid = 0,
    List = 1,
};

struct Bookmark {
    int page = 0;
    std::string label;
    int64_t createdAt = 0;
};

struct BookState {
    std::string path;
    int page = 0;
    int totalPages = 0;
    bool favorite = false;
    int64_t lastOpened = 0;
    int64_t readSeconds = 0;
    int rotation = 0; // 0, 90, 180, 270
    bool mangaMode = false;
    FitMode fitMode = FitMode::FitPage;
    PageLayout layout = PageLayout::Single;
    ReadingTheme readingTheme = ReadingTheme::Light;
    float epubFontSize = 18.0f;
    int epubMargin = 28;
    float epubLineHeight = 1.45f;
    std::vector<Bookmark> bookmarks;
};

struct AppSettings {
    AeroThemeId aeroTheme = AeroThemeId::AquaCielo;
    BackgroundStyle backgroundStyle = BackgroundStyle::Classic;
    LibraryViewMode viewMode = LibraryViewMode::Grid;
    SortMode sortMode = SortMode::TitleAsc;
    ReadingTheme defaultReadingTheme = ReadingTheme::Light;
    FitMode defaultFitMode = FitMode::FitPage;
    PageLayout defaultPageLayout = PageLayout::Single;
    int defaultRotation = 0; // 0, 90, 270
    float defaultEpubFontSize = 18.0f;
    int defaultEpubMargin = 28;
    float defaultEpubLineHeight = 1.45f;
    std::string epubFontFile; // empty = Sistema
    int dimmerPercent = 0; // 0..75
    int warmthPercent = 0; // 0..70
    int verticalScrollSpeed = 700; // 400..1200 px/s
    int verticalPageGap = 12; // 0, 6, 12, 20, 32
    bool keepAwake = true;
    bool invertLR = false;
    bool invertVerticalControls = false;
    bool showStatusBarInReader = true;
    bool animateBubbles = true;
    bool defaultMangaForComics = false;
    bool touchZonesEnabled = true;
    bool rememberLastTab = true;
    int lastTab = 0;
    bool autoOpenLastBook = false;
    std::string lastBookPath;
};

struct TocEntry {
    std::string title;
    int page = 0;
    int depth = 0;
};

struct RenderedPage {
    int width = 0;
    int height = 0;
    std::vector<uint8_t> rgba; // tightly packed RGBA32
};

struct BookEntry {
    std::string path;
    std::string filename;
    std::string title;
    std::string author;
    std::string folder;
    BookFormat format = BookFormat::Unknown;
    uint64_t fileSize = 0;
    int totalPages = 0;
    std::string coverCachePath;
    bool metadataLoaded = false;
    bool coverAttempted = false;
};

struct SystemInfo {
    int batteryPercent = 100;
    bool charging = false;
    bool docked = false;
    bool appletMode = false;
    std::string clockText = "12:00";
};

} // namespace vimo
