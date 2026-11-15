// system.h
//
// Small Windows helpers: string conversions, the list of running programs,
// "start with Windows" and opening the keyboard's web configuration page.
#pragma once

#include <windows.h>

#include <set>
#include <string>
#include <vector>

namespace app {

// UTF-8 <-> UTF-16 conversions, and ASCII/Unicode lower-casing.
std::wstring toWide(const std::string& utf8);
std::string toUtf8(const std::wstring& text);
std::wstring toLowerCase(std::wstring text);

// Names (lower case) of the running executables. Only the process list is
// read: no process is opened and no process memory is touched.
std::set<std::wstring> runningProcessNames();

// Executables that own a visible window - what a user thinks of as "open
// programs" - sorted and without repeats.
std::vector<std::wstring> windowedProcessNames();

// Full path of this executable.
std::wstring executablePath();

// True if "start with Windows" is set up for THIS executable. If the entry
// points somewhere else (the program was moved), it counts as not enabled.
bool isAutostartEnabled();
bool setAutostart(bool enabled);

// Opens the keyboard's web configuration page, which needs WebHID (Chrome,
// Edge or another Chromium-based browser). It first warns the user in a dialog,
// then opens the page in Chrome if installed, otherwise in Edge, otherwise in
// the default browser. Only http:// and https:// addresses are opened.
// Returns false if the user cancels or the page could not be opened.
bool openKeyboardWebConfig(HWND owner, const std::wstring& url);

}  // namespace app
