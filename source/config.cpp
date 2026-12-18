#include "config.hpp"
#include "json_lite.hpp"

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <filesystem>

#ifdef __SWITCH__
#include <switch.h>
#endif

namespace vimo {

namespace fs = std::filesystem;

static void makeDirSafe(const char* path) {
    std::error_code ec;
    fs::create_directories(path, ec);
}

void ConfigStore::ensureDirectories() const {
    makeDirSafe(DATA_DIR);
    makeDirSafe(DEFAULT_BOOKS);
    makeDirSafe(ALT_BOOKS);
    makeDirSafe(COVERS_DIR);
    makeDirSafe(FONTS_DIR);
}

int64_t ConfigStore::currentTimestamp() {
#ifdef __SWITCH__
    u64 ts = 0;
    if (R_SUCCEEDED(timeGetCurrentTime(TimeType_LocalSystemClock, &ts))) {
        return static_cast<int64_t>(ts);
    }
#endif
    return static_cast<int64_t>(std::time(nullptr));
}

template <typename EnumT>
static EnumT clampEnum(int val, EnumT count, EnumT def) {
    if (val < 0 || val >= static_cast<int>(count)) return def;
    return static_cast<EnumT>(val);
}

bool ConfigStore::load() {
    ensureDirectories();

    FILE* f = std::fopen(CONFIG_PATH, "rb");
    if (!f) return false;

    std::fseek(f, 0, SEEK_END);
    long len = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    if (len <= 0 || len > 16 * 1024 * 1024) {
        std::fclose(f);
        return false;
    }

    std::string content(static_cast<size_t>(len), '\0');
    size_t readBytes = std::fread(&content[0], 1, content.size(), f);
    std::fclose(f);
    content.resize(readBytes);

    JsonValue root;
    if (!JsonParser::parse(content, root) || !root.isObject()) {
        return false;
    }

    if (const auto* s = root.get("settings"); s && s->isObject()) {
        settings.language = clampEnum(s->getInt("language", 0), Language::Count, Language::English);
        settings.aeroTheme = clampEnum(s->getInt("aeroTheme", 0), AeroThemeId::Count, AeroThemeId::AquaCielo);
        settings.accentColor = clampEnum(s->getInt("accentColor", 0), AccentColor::Count, AccentColor::Blue);
        settings.backgroundStyle = clampEnum(s->getInt("backgroundStyle", 0), BackgroundStyle::Count, BackgroundStyle::Classic);
        settings.viewMode = (s->getInt("viewMode", 0) == 1) ? LibraryViewMode::List : LibraryViewMode::Grid;
        settings.sortMode = clampEnum(s->getInt("sortMode", 0), SortMode::Count, SortMode::TitleAsc);
        settings.defaultReadingTheme = clampEnum(s->getInt("defaultReadingTheme", 0), ReadingTheme::Count, ReadingTheme::Light);
        settings.defaultFitMode = clampEnum(s->getInt("defaultFitMode", 0), FitMode::Count, FitMode::FitPage);
        settings.defaultPageLayout = clampEnum(s->getInt("defaultPageLayout", 0), PageLayout::Count, PageLayout::Single);
        {
            int drot = s->getInt("defaultRotation", 0);
            settings.defaultRotation = (drot == 90 || drot == 270) ? drot : 0;
        }
        settings.defaultEpubFontSize = std::clamp(s->getFloat("defaultEpubFontSize", 18.0f), 11.0f, 38.0f);
        settings.defaultEpubMargin = std::clamp(s->getInt("defaultEpubMargin", 28), 8, 96);
        settings.defaultEpubLineHeight = std::clamp(s->getFloat("defaultEpubLineHeight", 1.45f), 1.1f, 2.2f);
        settings.epubFontFile = s->getString("epubFontFile");
        settings.dimmerPercent = std::clamp(s->getInt("dimmerPercent", 0), 0, 75);
        settings.warmthPercent = std::clamp(s->getInt("warmthPercent", 0), 0, 70);
        settings.verticalScrollSpeed = std::clamp(s->getInt("verticalScrollSpeed", 700), 400, 1200);
        {
            int gap = s->getInt("verticalPageGap", 12);
            settings.verticalPageGap = std::clamp(gap, 0, 40);
        }
        settings.keepAwake = s->getBool("keepAwake", true);
        settings.invertLR = s->getBool("invertLR", false);
        settings.invertVerticalControls = s->getBool("invertVerticalControls", false);
        settings.showStatusBarInReader = s->getBool("showStatusBarInReader", true);
        settings.animateBubbles = s->getBool("animateBubbles", true);
        settings.defaultMangaForComics = s->getBool("defaultMangaForComics", false);
        settings.touchZonesEnabled = s->getBool("touchZonesEnabled", true);
        settings.rememberLastTab = s->getBool("rememberLastTab", true);
        settings.lastTab = std::clamp(s->getInt("lastTab", 0), 0, static_cast<int>(LibraryTab::Settings) - 1);
        settings.autoOpenLastBook = s->getBool("autoOpenLastBook", false);
        settings.lastBookPath = s->getString("lastBookPath");
    }

    books.clear();
    if (const auto* arr = root.get("books"); arr && arr->isArray()) {
        for (const auto& item : arr->arrVal) {
            if (!item.isObject()) continue;
            BookState st;
            st.path = item.getString("path");
            if (st.path.empty()) continue;
            st.page = std::max(0, item.getInt("page", 0));
            st.totalPages = std::max(0, item.getInt("totalPages", 0));
            st.favorite = item.getBool("favorite", false);
            st.lastOpened = item.getInt64("lastOpened", 0);
            st.readSeconds = std::max<int64_t>(0, item.getInt64("readSeconds", 0));
            int rot = item.getInt("rotation", 0) % 360;
            if (rot < 0) rot += 360;
            st.rotation = (rot / 90) * 90;
            st.mangaMode = item.getBool("mangaMode", false);
            st.fitMode = clampEnum(item.getInt("fitMode", 0), FitMode::Count, FitMode::FitPage);
            st.layout = clampEnum(item.getInt("layout", 0), PageLayout::Count, PageLayout::Single);
            st.readingTheme = clampEnum(item.getInt("readingTheme", 0), ReadingTheme::Count, ReadingTheme::Light);
            st.epubFontSize = std::clamp(item.getFloat("epubFontSize", 18.0f), 11.0f, 38.0f);
            st.epubMargin = std::clamp(item.getInt("epubMargin", 28), 8, 96);
            st.epubLineHeight = std::clamp(item.getFloat("epubLineHeight", 1.45f), 1.1f, 2.2f);

            if (const auto* bms = item.get("bookmarks"); bms && bms->isArray()) {
                for (const auto& bm : bms->arrVal) {
                    if (!bm.isObject()) continue;
                    Bookmark b;
                    b.page = std::max(0, bm.getInt("page", 0));
                    b.label = bm.getString("label");
                    b.createdAt = bm.getInt64("createdAt", 0);
                    st.bookmarks.push_back(std::move(b));
                }
            }
            books[st.path] = std::move(st);
        }
    }

    return true;
}

bool ConfigStore::save() const {
    ensureDirectories();

    JsonValue root = JsonValue::makeObject();

    JsonValue s = JsonValue::makeObject();
    s.set("language", JsonValue(static_cast<int>(settings.language)));
    s.set("aeroTheme", JsonValue(static_cast<int>(settings.aeroTheme)));
    s.set("accentColor", JsonValue(static_cast<int>(settings.accentColor)));
    s.set("backgroundStyle", JsonValue(static_cast<int>(settings.backgroundStyle)));
    s.set("viewMode", JsonValue(static_cast<int>(settings.viewMode)));
    s.set("sortMode", JsonValue(static_cast<int>(settings.sortMode)));
    s.set("defaultReadingTheme", JsonValue(static_cast<int>(settings.defaultReadingTheme)));
    s.set("defaultFitMode", JsonValue(static_cast<int>(settings.defaultFitMode)));
    s.set("defaultPageLayout", JsonValue(static_cast<int>(settings.defaultPageLayout)));
    s.set("defaultRotation", JsonValue(settings.defaultRotation));
    s.set("defaultEpubFontSize", JsonValue(settings.defaultEpubFontSize));
    s.set("defaultEpubMargin", JsonValue(settings.defaultEpubMargin));
    s.set("defaultEpubLineHeight", JsonValue(settings.defaultEpubLineHeight));
    s.set("epubFontFile", JsonValue(settings.epubFontFile));
    s.set("dimmerPercent", JsonValue(settings.dimmerPercent));
    s.set("warmthPercent", JsonValue(settings.warmthPercent));
    s.set("verticalScrollSpeed", JsonValue(settings.verticalScrollSpeed));
    s.set("verticalPageGap", JsonValue(settings.verticalPageGap));
    s.set("keepAwake", JsonValue(settings.keepAwake));
    s.set("invertLR", JsonValue(settings.invertLR));
    s.set("invertVerticalControls", JsonValue(settings.invertVerticalControls));
    s.set("showStatusBarInReader", JsonValue(settings.showStatusBarInReader));
    s.set("animateBubbles", JsonValue(settings.animateBubbles));
    s.set("defaultMangaForComics", JsonValue(settings.defaultMangaForComics));
    s.set("touchZonesEnabled", JsonValue(settings.touchZonesEnabled));
    s.set("rememberLastTab", JsonValue(settings.rememberLastTab));
    s.set("lastTab", JsonValue(settings.lastTab));
    s.set("autoOpenLastBook", JsonValue(settings.autoOpenLastBook));
    s.set("lastBookPath", JsonValue(settings.lastBookPath));
    root.set("settings", std::move(s));

    JsonValue arr = JsonValue::makeArray();
    for (const auto& kv : books) {
        const auto& st = kv.second;
        JsonValue item = JsonValue::makeObject();
        item.set("path", JsonValue(st.path));
        item.set("page", JsonValue(st.page));
        item.set("totalPages", JsonValue(st.totalPages));
        item.set("favorite", JsonValue(st.favorite));
        item.set("lastOpened", JsonValue(st.lastOpened));
        item.set("readSeconds", JsonValue(st.readSeconds));
        item.set("rotation", JsonValue(st.rotation));
        item.set("mangaMode", JsonValue(st.mangaMode));
        item.set("fitMode", JsonValue(static_cast<int>(st.fitMode)));
        item.set("layout", JsonValue(static_cast<int>(st.layout)));
        item.set("readingTheme", JsonValue(static_cast<int>(st.readingTheme)));
        item.set("epubFontSize", JsonValue(st.epubFontSize));
        item.set("epubMargin", JsonValue(st.epubMargin));
        item.set("epubLineHeight", JsonValue(st.epubLineHeight));

        JsonValue bms = JsonValue::makeArray();
        for (const auto& bm : st.bookmarks) {
            JsonValue b = JsonValue::makeObject();
            b.set("page", JsonValue(bm.page));
            b.set("label", JsonValue(bm.label));
            b.set("createdAt", JsonValue(bm.createdAt));
            bms.push(std::move(b));
        }
        item.set("bookmarks", std::move(bms));
        arr.push(std::move(item));
    }
    root.set("books", std::move(arr));

    std::string serialized = root.dump(2);
    std::string tmpPath = std::string(CONFIG_PATH) + ".tmp";

    FILE* f = std::fopen(tmpPath.c_str(), "wb");
    if (!f) return false;
    size_t written = std::fwrite(serialized.data(), 1, serialized.size(), f);
    std::fclose(f);
    if (written != serialized.size()) return false;

    std::error_code ec;
    fs::rename(tmpPath, CONFIG_PATH, ec);
    if (ec) {
        std::remove(CONFIG_PATH);
        std::rename(tmpPath.c_str(), CONFIG_PATH);
    }
    return true;
}

BookState& ConfigStore::getOrCreateBook(const std::string& path, BookFormat format) {
    auto it = books.find(path);
    if (it != books.end()) return it->second;

    BookState st;
    st.path = path;
    st.fitMode = settings.defaultFitMode;
    st.layout = settings.defaultPageLayout;
    st.rotation = settings.defaultRotation;
    st.readingTheme = isComicFormat(format) ? ReadingTheme::Light : settings.defaultReadingTheme;
    st.mangaMode = isComicFormat(format) && settings.defaultMangaForComics;
    st.epubFontSize = settings.defaultEpubFontSize;
    st.epubMargin = settings.defaultEpubMargin;
    st.epubLineHeight = settings.defaultEpubLineHeight;
    auto res = books.emplace(path, std::move(st));
    return res.first->second;
}

const BookState* ConfigStore::findBook(const std::string& path) const {
    auto it = books.find(path);
    return (it != books.end()) ? &it->second : nullptr;
}

} // namespace vimo
