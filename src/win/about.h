// about.h
//
// The "About glab" window.
#pragma once

#include <windows.h>

namespace app {

// Shows the About window as a modal dialog over `owner` (which may be null).
void showAboutWindow(HINSTANCE instance, HWND owner);

}  // namespace app
