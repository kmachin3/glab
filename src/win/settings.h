// settings.h
//
// The settings window: profiles, games, lighting, the clickable keyboard, and
// general options. It edits a copy of the configuration and reports back
// through callbacks.
#pragma once

#include <windows.h>

#include <functional>

#include "config.h"

namespace app {

struct SettingsCallbacks {
    // The user pressed Save; receives the edited configuration.
    std::function<void(const Config&)> onSave;
    // The window was closed, whether or not it was saved.
    std::function<void()> onClosed;
};

// Opens the settings window, or brings it to the front if it is already open.
// `selectedProfile` is the profile shown first.
void showSettings(HINSTANCE instance, const Config& current, int selectedProfile, SettingsCallbacks callbacks);

// The settings window if it is open, otherwise null. The main message loop
// uses it to give the window keyboard (Tab) navigation.
HWND settingsWindow();

}  // namespace app
