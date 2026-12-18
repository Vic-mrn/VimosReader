#pragma once

#include "config.hpp"
#include "input.hpp"
#include "library.hpp"
#include "reader.hpp"
#include "renderer.hpp"
#include "types.hpp"

#include <string>
#include <vector>

namespace vimo {

enum class AppScreen {
    Library,
    Reader,
};

enum class SettingsCategory : int {
    Appearance = 0,
    Library = 1,
    Reading = 2,
    Epub = 3,
    Info = 4,
    Count = 5,
};

class App {
public:
    bool init();
    void shutdown();
    void run();

private:
    ConfigStore config_;
    AeroRenderer renderer_;
    InputManager input_;
    Library library_;
    ReaderScreen reader_;
    SystemInfo sys_{};

    AppScreen screen_ = AppScreen::Library;
    LibraryTab activeTab_ = LibraryTab::All;
    LibraryTab lastLibraryTab_ = LibraryTab::All;
    bool running_ = true;

    int libCursor_ = 0;
    float libScrollY_ = 0.0f;
    float libTargetScrollY_ = 0.0f;

    SettingsCategory settingsCat_ = SettingsCategory::Appearance;
    int settingsCursor_ = 0;
    int settingsScroll_ = 0;
    std::vector<std::string> fontFiles_;

    std::string toastText_;
    float toastTimer_ = 0.0f;
    float sysPollTimer_ = 0.0f;

    void pollSystemInfo();
    void scanFonts();
    void showToast(const std::string& msg, float duration = 2.6f);
    void selectTab(LibraryTab tab);
    void rescanLibrary();
    void openSelectedBook(int visibleIdx);
    void toggleFavoriteSelected(int visibleIdx);
    void cycleAeroTheme();

    int settingsRowCount(SettingsCategory cat) const;
    void updateLibrary(float dt, const InputState& in);
    void updateSettingsTab(const InputState& in);

    void renderLibrary();
    void renderSettingsTab();
    void renderFooter(bool isSettings);
    void renderToast();

    void ensureCursorVisible();
};

} // namespace vimo
