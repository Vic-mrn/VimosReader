#pragma once

#include "config.hpp"
#include "input.hpp"
#include "library.hpp"
#include "reader.hpp"
#include "renderer.hpp"
#include "types.hpp"

#include <string>

namespace vimo {

enum class AppScreen {
    Library,
    Reader,
    Settings,
    Controls,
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
    bool running_ = true;

    int libCursor_ = 0;
    float libScrollY_ = 0.0f;
    float libTargetScrollY_ = 0.0f;

    int settingsCursor_ = 0;
    int settingsScroll_ = 0;

    std::string toastText_;
    float toastTimer_ = 0.0f;
    float sysPollTimer_ = 0.0f;

    void pollSystemInfo();
    void showToast(const std::string& msg, float duration = 2.6f);
    void rescanLibrary();
    void openSelectedBook(int visibleIdx);
    void toggleFavoriteSelected(int visibleIdx);
    void cycleAeroTheme();

    void updateLibrary(float dt, const InputState& in);
    void updateSettings(const InputState& in);
    void updateControls(const InputState& in);

    void renderLibrary();
    void renderSettingsOverlay();
    void renderControlsOverlay();
    void renderToast();

    void ensureCursorVisible();
};

} // namespace vimo
