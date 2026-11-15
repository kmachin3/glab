// main.cpp
//
// glab: a system tray application for the G-Lab Keyz Elite 400 HE keyboard.
//
// It watches which programs are running and applies the keyboard profile (and
// the lighting) that the user assigned to the game that is open. When no game
// is running it applies the idle profile.
#include <windows.h>
#include <shellapi.h>

#include <map>

#include "about.h"
#include "apply.h"
#include "config.h"
#include "i18n.h"
#include "import.h"
#include "settings.h"
#include "system.h"

namespace {

constexpr UINT kTrayCallbackMessage = WM_APP + 1;  // message the tray icon sends to our window
constexpr UINT_PTR kPollTimerId = 1;
const wchar_t* kTrayWindowClass = L"glab-tray-window";
const wchar_t* kSingleInstanceMutex = L"Local\\glab-single-instance";

// Identifiers of the tray menu items.
enum MenuId : int {
    kMenuStatus = 100,
    kMenuSettings,
    kMenuPause,
    kMenuWebConfig,
    kMenuAutostart,
    kMenuAbout,
    kMenuExit,
    kMenuApplyBase = 200,  // kMenuApplyBase + profile index
};

// Everything the application keeps while it runs.
struct AppState {
    HINSTANCE instance = nullptr;
    HWND window = nullptr;               // hidden window that owns the tray icon and the timer
    UINT taskbarCreatedMessage = 0;      // broadcast when Explorer restarts
    app::Config config;
    int currentProfile = -1;             // index of the profile applied last, or -1
    bool paused = false;
    bool applyFailureShown = false;      // an error balloon has been shown since the last success
    bool connectNoticeShown = false;     // the "connect the keyboard" balloon has been shown
    std::map<int, ULONGLONG> detectedAt; // profile index -> time its game was first seen running
    HICON trayIcon = nullptr;
} gApp;

// ---- Tray icon ---------------------------------------------------------------------

// Draws a small keyboard-shaped icon filled with `color`.
HICON createTrayIcon(uint32_t color) {
    const int size = 32;
    BITMAPINFO bitmapInfo = {};
    bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmapInfo.bmiHeader.biWidth = size;
    bitmapInfo.bmiHeader.biHeight = -size;  // negative height: rows are stored top to bottom
    bitmapInfo.bmiHeader.biPlanes = 1;
    bitmapInfo.bmiHeader.biBitCount = 32;
    bitmapInfo.bmiHeader.biCompression = BI_RGB;

    HDC screen = GetDC(nullptr);
    void* pixelData = nullptr;
    HBITMAP colorBitmap = CreateDIBSection(screen, &bitmapInfo, DIB_RGB_COLORS, &pixelData, nullptr, 0);
    ReleaseDC(nullptr, screen);
    if (!colorBitmap) return nullptr;

    auto* pixels = static_cast<uint32_t*>(pixelData);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            // A rounded-off rectangle with a dark border and a grid of key gaps.
            const bool inside = x >= 2 && x < 30 && y >= 7 && y < 25;
            const bool border = inside && (x < 4 || x >= 28 || y < 9 || y >= 23);
            const bool keyGap = inside && !border && (y % 5 == 1 || x % 5 == 3);
            uint32_t argb = 0;  // fully transparent outside the keyboard
            if (inside) argb = border ? 0xFF202020u : keyGap ? 0xFF303030u : (0xFF000000u | color);
            pixels[y * size + x] = argb;
        }
    }

    HBITMAP maskBitmap = CreateBitmap(size, size, 1, 1, nullptr);  // required by CreateIconIndirect
    ICONINFO iconInfo = {TRUE, 0, 0, maskBitmap, colorBitmap};
    HICON icon = CreateIconIndirect(&iconInfo);
    DeleteObject(maskBitmap);
    DeleteObject(colorBitmap);
    return icon;
}

// The color shown in the tray icon for a profile: its first highlighted key,
// or its base color.
uint32_t iconColorFor(int profileIndex) {
    if (profileIndex < 0 || profileIndex >= static_cast<int>(gApp.config.profiles.size())) return 0x888888;
    const app::Profile& profile = gApp.config.profiles[profileIndex];
    return profile.keyColors.empty() ? profile.defaultColor : profile.keyColors.begin()->second;
}

// Adds (NIM_ADD) or updates (NIM_MODIFY) the tray icon and its tooltip.
void updateTrayIcon(DWORD message) {
    NOTIFYICONDATAW data = {};
    data.cbSize = sizeof(data);
    data.hWnd = gApp.window;
    data.uID = 1;
    data.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    data.uCallbackMessage = kTrayCallbackMessage;

    HICON newIcon = createTrayIcon(iconColorFor(gApp.currentProfile));
    data.hIcon = newIcon ? newIcon : LoadIconW(nullptr, IDI_APPLICATION);
    const std::wstring profileName =
        gApp.currentProfile >= 0 ? gApp.config.profiles[gApp.currentProfile].name : std::wstring(app::tr(app::Text::kProfileNone));
    lstrcpynW(data.szTip, app::format(app::tr(app::Text::kTrayTooltip), {profileName}).c_str(), ARRAYSIZE(data.szTip));
    Shell_NotifyIconW(message, &data);

    if (gApp.trayIcon) DestroyIcon(gApp.trayIcon);  // the shell has its own copy now
    gApp.trayIcon = newIcon;
}

// Shows a balloon notification from the tray icon.
void showBalloon(const wchar_t* text, bool isWarning) {
    NOTIFYICONDATAW data = {};
    data.cbSize = sizeof(data);
    data.hWnd = gApp.window;
    data.uID = 1;
    data.uFlags = NIF_INFO;
    data.dwInfoFlags = (isWarning ? NIIF_WARNING : NIIF_INFO) | NIIF_NOSOUND;
    lstrcpynW(data.szInfoTitle, L"glab", ARRAYSIZE(data.szInfoTitle));
    lstrcpynW(data.szInfo, text, ARRAYSIZE(data.szInfo));
    Shell_NotifyIconW(NIM_MODIFY, &data);
}

// ---- Profile switching -----------------------------------------------------------------

// Index of the idle profile (the one used when no game is running).
int idleProfileIndex() {
    for (size_t i = 0; i < gApp.config.profiles.size(); ++i) {
        if (gApp.config.profiles[i].isIdle()) return static_cast<int>(i);
    }
    return 0;
}

// Applies a profile. `manual` is true when the user asked for it from the menu,
// in which case errors are always reported.
void applyProfileByIndex(int index, bool manual) {
    const app::Profile& profile = gApp.config.profiles[index];
    std::wstring error;
    if (app::applyProfile(profile, gApp.config.device, &error)) {
        gApp.currentProfile = index;
        gApp.applyFailureShown = false;
        updateTrayIcon(NIM_MODIFY);
        if (manual || !profile.isIdle()) {
            showBalloon(app::format(app::tr(app::Text::kNotifyProfile), {profile.name}).c_str(), false);
        }
    } else if (!gApp.applyFailureShown || manual) {
        // Report a failure once; later polls keep retrying silently.
        gApp.applyFailureShown = true;
        showBalloon(error.c_str(), true);
    }
}

// The first time glab runs it copies the keyboard's own profile names and
// lighting into every profile. Until that succeeds no profile is applied, so
// the user's current lighting is never overwritten. Returns true on success.
bool importFromKeyboard() {
    // Read the lighting once, using the first profile as scratch space.
    app::Profile sample = gApp.config.profiles[0];
    std::wstring error;
    if (!app::readLightingInto(sample, gApp.config.device, &error)) return false;

    for (app::Profile& profile : gApp.config.profiles) {
        profile.lighting = sample.lighting;
        profile.customColors = sample.customColors;
        profile.defaultColor = sample.defaultColor;
        profile.keyColors = sample.keyColors;
    }

    // Use the profile names stored in the keyboard.
    std::vector<std::wstring> names;
    if (app::readProfileNames(gApp.config.device, &names)) {
        for (size_t i = 0; i < names.size() && i < gApp.config.profiles.size(); ++i) {
            if (!names[i].empty()) gApp.config.profiles[i].name = names[i];
        }
    }

    gApp.config.imported = true;
    app::saveConfig(gApp.config);
    showBalloon(app::tr(app::Text::kNotifyImported), false);
    return true;
}

// Called on every timer tick: decides which profile should be active and applies it.
void pollRunningPrograms() {
    if (gApp.paused || gApp.config.profiles.empty()) return;

    if (!gApp.config.imported && !importFromKeyboard()) {
        // No keyboard yet: tell the user once why nothing is happening.
        if (!gApp.connectNoticeShown) {
            gApp.connectNoticeShown = true;
            showBalloon(app::tr(app::Text::kNotifyConnectKeyboard), false);
        }
        return;
    }

    const std::set<std::wstring> runningNames = app::runningProcessNames();
    const ULONGLONG now = GetTickCount64();

    // Default to the idle profile; any profile whose game is running overrides it.
    int wanted = idleProfileIndex();
    ULONGLONG newestDetection = 0;
    bool gameFound = false;
    for (size_t i = 0; i < gApp.config.profiles.size(); ++i) {
        const app::Profile& profile = gApp.config.profiles[i];
        if (profile.processes.empty()) continue;

        bool isRunning = false;
        for (const std::wstring& process : profile.processes) {
            if (runningNames.count(process)) {
                isRunning = true;
                break;
            }
        }
        const int profileIndex = static_cast<int>(i);
        if (!isRunning) {
            gApp.detectedAt.erase(profileIndex);
            continue;
        }
        if (!gApp.detectedAt.count(profileIndex)) gApp.detectedAt[profileIndex] = now;

        // If several games are open, the one that was started last wins.
        if (!gameFound || gApp.detectedAt[profileIndex] > newestDetection) {
            newestDetection = gApp.detectedAt[profileIndex];
            wanted = profileIndex;
            gameFound = true;
        }
    }
    if (wanted != gApp.currentProfile) applyProfileByIndex(wanted, false);
}

// ---- Settings window and menu ---------------------------------------------------------------

void openSettingsWindow() {
    app::SettingsCallbacks callbacks;
    callbacks.onSave = [](const app::Config& edited) {
        gApp.config = edited;
        app::saveConfig(gApp.config);
        gApp.detectedAt.clear();
        // Apply the new polling interval and language.
        SetTimer(gApp.window, kPollTimerId, static_cast<UINT>(gApp.config.pollMs), nullptr);
        app::setLanguage(gApp.config.language);
    };
    callbacks.onClosed = [] {
        // The window may have changed the language without saving; go back to the saved one.
        app::setLanguage(gApp.config.language);
        // Re-apply whatever profile is due, which also undoes any "Test" the user made.
        gApp.currentProfile = -1;
        updateTrayIcon(NIM_MODIFY);
        pollRunningPrograms();
    };
    app::showSettings(gApp.instance, gApp.config, gApp.currentProfile >= 0 ? gApp.currentProfile : 0, callbacks);
}

// Builds and shows the tray context menu.
void showTrayMenu() {
    using app::Text;
    HMENU menu = CreatePopupMenu();

    const std::wstring profileName =
        gApp.currentProfile >= 0 ? gApp.config.profiles[gApp.currentProfile].name : std::wstring(app::tr(Text::kProfileNone));
    const std::wstring status = app::format(app::tr(Text::kMenuCurrentProfile), {profileName});
    AppendMenuW(menu, MF_STRING | MF_DISABLED | MF_GRAYED, kMenuStatus, status.c_str());
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kMenuSettings, app::tr(Text::kMenuSettings));
    AppendMenuW(menu, MF_STRING | (gApp.paused ? MF_CHECKED : 0), kMenuPause, app::tr(Text::kMenuPause));

    // "Apply now" opens a submenu with one entry per profile.
    HMENU applyMenu = CreatePopupMenu();
    for (size_t i = 0; i < gApp.config.profiles.size(); ++i) {
        AppendMenuW(applyMenu, MF_STRING, kMenuApplyBase + static_cast<UINT>(i), gApp.config.profiles[i].name.c_str());
    }
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(applyMenu), app::tr(Text::kMenuApplyNow));

    AppendMenuW(menu, MF_STRING, kMenuWebConfig, app::tr(Text::kMenuWebConfig));
    AppendMenuW(menu, MF_STRING | (app::isAutostartEnabled() ? MF_CHECKED : 0), kMenuAutostart,
                app::tr(Text::kMenuAutostart));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kMenuAbout, app::tr(Text::kMenuAbout));
    AppendMenuW(menu, MF_STRING, kMenuExit, app::tr(Text::kMenuExit));

    POINT cursor;
    GetCursorPos(&cursor);
    // The window must be in the foreground, or the menu would not close when
    // the user clicks elsewhere (a well-known Win32 quirk for tray menus).
    SetForegroundWindow(gApp.window);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON, cursor.x, cursor.y, 0, gApp.window, nullptr);
    PostMessageW(gApp.window, WM_NULL, 0, 0);
    DestroyMenu(menu);  // also destroys the submenu
}

LRESULT CALLBACK trayWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    // Explorer restarted (for example after a crash): the icon must be added again.
    if (message == gApp.taskbarCreatedMessage && gApp.taskbarCreatedMessage != 0) {
        updateTrayIcon(NIM_ADD);
        return 0;
    }

    switch (message) {
        case kTrayCallbackMessage:
            if (lParam == WM_RBUTTONUP || lParam == WM_CONTEXTMENU) showTrayMenu();
            else if (lParam == WM_LBUTTONDBLCLK) openSettingsWindow();
            return 0;

        case WM_TIMER:
            if (wParam == kPollTimerId) pollRunningPrograms();
            return 0;

        case WM_COMMAND: {
            const int id = LOWORD(wParam);
            if (id == kMenuSettings) {
                openSettingsWindow();
            } else if (id == kMenuPause) {
                gApp.paused = !gApp.paused;
                if (!gApp.paused) pollRunningPrograms();
            } else if (id == kMenuWebConfig) {
                app::openKeyboardWebConfig(nullptr, gApp.config.webUrl);
            } else if (id == kMenuAutostart) {
                app::setAutostart(!app::isAutostartEnabled());
            } else if (id == kMenuAbout) {
                app::showAboutWindow(gApp.instance, nullptr);
            } else if (id == kMenuExit) {
                DestroyWindow(window);
            } else if (id >= kMenuApplyBase && id < kMenuApplyBase + static_cast<int>(gApp.config.profiles.size())) {
                applyProfileByIndex(id - kMenuApplyBase, true);
            }
            return 0;
        }

        case WM_DESTROY: {
            // Remove the tray icon and end the message loop.
            NOTIFYICONDATAW data = {};
            data.cbSize = sizeof(data);
            data.hWnd = window;
            data.uID = 1;
            Shell_NotifyIconW(NIM_DELETE, &data);
            if (gApp.trayIcon) DestroyIcon(gApp.trayIcon);
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR commandLine, int) {
    // Only one copy may run at a time; a second one exits silently.
    HANDLE mutex = CreateMutexW(nullptr, TRUE, kSingleInstanceMutex);
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;

    gApp.instance = instance;
    app::setLanguage(app::Language::kAuto);  // the system language, until the saved one is known
    gApp.config = app::loadConfig();
    app::setLanguage(gApp.config.language);
    gApp.taskbarCreatedMessage = RegisterWindowMessageW(L"TaskbarCreated");

    // A hidden window receives the tray icon's messages and the timer.
    WNDCLASSEXW windowClass = {};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = trayWindowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = kTrayWindowClass;
    RegisterClassExW(&windowClass);
    gApp.window = CreateWindowExW(WS_EX_TOOLWINDOW, kTrayWindowClass, L"glab", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr,
                                  instance, nullptr);
    if (!gApp.window) return 1;

    updateTrayIcon(NIM_ADD);
    SetTimer(gApp.window, kPollTimerId, static_cast<UINT>(gApp.config.pollMs), nullptr);
    pollRunningPrograms();  // do not wait for the first timer tick

    // "glab.exe --settings" opens the settings window right away.
    if (wcsstr(commandLine, L"--settings") != nullptr) openSettingsWindow();

    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        // Let the settings window handle Tab navigation between its controls.
        HWND settings = app::settingsWindow();
        if (settings && IsDialogMessageW(settings, &message)) continue;
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    if (mutex) CloseHandle(mutex);
    return static_cast<int>(message.wParam);
}
