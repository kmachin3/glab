// settings.cpp
//
// The settings window and its helper dialogs (running-program picker and
// keyboard picker). Everything is built with plain Win32 controls so the
// executable stays small and needs no extra libraries.
//
// Layout values are written in "design pixels" (96 DPI); scaled() converts them
// to the screen's real DPI.
#include "settings.h"

#include <commctrl.h>
#include <commdlg.h>
#include <windowsx.h>

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <map>
#include <set>
#include <vector>

#include "apply.h"
#include "glab_layout.h"
#include "i18n.h"
#include "import.h"
#include "system.h"

namespace app {
namespace {

// Identifiers of the controls, used in WM_COMMAND messages.
enum ControlId : int {
    kIdProfileCombo = 100,
    kIdGamesGroup,
    kIdGamesList,
    kIdAddGame,
    kIdBrowseGame,
    kIdRemoveGame,
    kIdBrightness = 120,
    kIdBrightnessText,
    kIdSpeed,
    kIdSpeedText,
    kIdModeCombo,
    kIdBaseColorButton = 130,
    kIdBaseColorSwatch,
    kIdBrushColorButton,
    kIdBrushColorSwatch,
    kIdKeyboardCanvas = 140,
    kIdPaintAll,
    kIdClearAll,
    kIdTest,
    kIdWebConfig,
    kIdPollEdit = 150,
    kIdUrlEdit,
    kIdUrlDefault,
    kIdDeviceLabel,
    kIdChooseDevice,
    kIdNameEdit,
    kIdPerKeyCheck,
    kIdReadLighting,
    kIdReadNames,
    kIdLanguageCombo,
    // Running-program picker.
    kIdProcessList = 200,
    kIdProcessShowAll,
    kIdProcessRefresh,
    // Keyboard picker.
    kIdDeviceList = 210,
    kIdDeviceShowAll,
    kIdDeviceRefresh,
    kIdDeviceCheck,
};

// Posted to the settings window to rebuild its controls (see onCommand()).
constexpr UINT kMessageRebuildControls = WM_APP + 1;

constexpr float kKeyUnitPixels = 30.0f;  // size of a 1u key on the clickable keyboard (design pixels)
constexpr uint32_t kDisabledKeyColor = 0xD8D8D8;

const wchar_t* kSettingsClass = L"glab-settings";
const wchar_t* kKeyboardClass = L"glab-keyboard";
const wchar_t* kProcessPickerClass = L"glab-process-picker";
const wchar_t* kDevicePickerClass = L"glab-device-picker";

// Everything the settings window keeps while it is open.
struct SettingsState {
    HINSTANCE instance = nullptr;
    HWND window = nullptr;

    // Controls that have to be read or updated after creation.
    HWND profileCombo = nullptr;
    HWND nameEdit = nullptr;
    HWND pollEdit = nullptr;
    HWND gamesGroup = nullptr;
    HWND gamesList = nullptr;
    HWND addGameButton = nullptr;
    HWND browseGameButton = nullptr;
    HWND removeGameButton = nullptr;
    HWND brightnessSlider = nullptr;
    HWND brightnessText = nullptr;
    HWND speedSlider = nullptr;
    HWND speedText = nullptr;
    HWND modeCombo = nullptr;
    HWND perKeyCheck = nullptr;
    HWND keyboardCanvas = nullptr;
    HWND urlEdit = nullptr;
    HWND deviceLabel = nullptr;
    HWND languageCombo = nullptr;

    // Text of the free-text fields, kept while the controls are rebuilt after
    // a language change.
    std::wstring pollText;
    std::wstring urlText;

    bool filling = false;      // true while controls are being filled in code, so their notifications are ignored
    Config edit;               // the configuration being edited
    int selectedProfile = 0;   // index into edit.profiles
    uint32_t brushColor = 0x00FF00;  // color used when painting keys

    HFONT font = nullptr;
    HFONT keyFont = nullptr;
    HBRUSH baseColorBrush = nullptr;   // paints the "base color" swatch
    HBRUSH brushColorBrush = nullptr;  // paints the "brush color" swatch
    float dpiScale = 1.0f;
    COLORREF customColors[16] = {};    // remembered by the color chooser dialog
    SettingsCallbacks callbacks;
} gState;

// ---- Small helpers --------------------------------------------------------------

// Converts a design-pixel size to real pixels.
int scaled(int value) { return static_cast<int>(std::lround(value * gState.dpiScale)); }

Profile& currentProfile() { return gState.edit.profiles[gState.selectedProfile]; }

COLORREF toColorRef(uint32_t color) { return RGB((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF); }

// Formats a number as four upper-case hex digits (for vendor/product ids).
std::wstring hex4(unsigned value) {
    wchar_t text[16];
    swprintf(text, 16, L"%04X", value);
    return text;
}

// Reads a control's text.
std::wstring readWindowText(HWND control) {
    wchar_t text[1024] = {};
    GetWindowTextW(control, text, 1024);
    return text;
}

// Reads the web address field, without leading or trailing spaces.
std::wstring readUrlField() {
    std::wstring url = readWindowText(gState.urlEdit);
    while (!url.empty() && url.front() == L' ') url.erase(0, 1);
    while (!url.empty() && url.back() == L' ') url.pop_back();
    return url;
}

// Creates a child control of the settings window, in design pixels.
HWND createChild(const wchar_t* className, const wchar_t* text, DWORD style, int x, int y, int width, int height,
                 int id, DWORD exStyle = 0) {
    HWND control = CreateWindowExW(exStyle, className, text, WS_CHILD | WS_VISIBLE | style, scaled(x), scaled(y),
                                   scaled(width), scaled(height), gState.window,
                                   reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), gState.instance, nullptr);
    SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(gState.font), TRUE);
    return control;
}

// Text drawn on a key of the on-screen keyboard.
std::wstring keyLabel(const std::string& name) {
    // Keys whose label is a symbol, the same in every language.
    static const std::map<std::string, const wchar_t*> kSymbols = {
        {"Grave", L"`"},   {"Minus", L"-"},    {"Equal", L"="},    {"LBracket", L"["}, {"RBracket", L"]"},
        {"Semicolon", L";"}, {"Quote", L"'"},  {"Backslash", L"\\"}, {"Comma", L","},   {"Period", L"."},
        {"Slash", L"/"},   {"Up", L"↑"},  {"Down", L"↓"}, {"Left", L"←"}, {"Right", L"→"},
        {"NumLock", L"Num"}, {"NumDiv", L"/"}, {"NumMul", L"*"},   {"NumSub", L"-"},   {"NumAdd", L"+"},
        {"NumDot", L"."},  {"Nubs", L"<"},     {"LCtrl", L"Ctrl"}, {"RCtrl", L"Ctrl"}, {"LAlt", L"Alt"},
        {"RAlt", L"Alt Gr"}, {"LGui", L"Win"},
    };
    // Keys whose label is a word that depends on the language.
    static const std::map<std::string, Text> kWords = {
        {"Space", Text::kKeySpace}, {"Backspace", Text::kKeyBackspace}, {"Delete", Text::kKeyDelete},
        {"Insert", Text::kKeyInsert}, {"Enter", Text::kKeyEnter},       {"NumEnter", Text::kKeyEnter},
        {"LShift", Text::kKeyShift},  {"RShift", Text::kKeyShift},      {"Caps", Text::kKeyCaps},
    };
    const auto symbol = kSymbols.find(name);
    if (symbol != kSymbols.end()) return symbol->second;
    const auto word = kWords.find(name);
    if (word != kWords.end()) return tr(word->second);
    // Keypad digits are named "Num0".."Num9": show just the digit.
    if (name.size() == 4 && name.compare(0, 3, "Num") == 0) return toWide(name.substr(3));
    return toWide(name);
}

// The color a key currently has in the profile being edited.
uint32_t colorOfKey(const std::string& name) {
    const Profile& profile = currentProfile();
    const auto it = profile.keyColors.find(name);
    return it == profile.keyColors.end() ? profile.defaultColor : it->second;
}

bool hasOwnColor(const std::string& name) { return currentProfile().keyColors.count(name) != 0; }

// Shows the system color chooser. Returns true if the user picked a color.
bool chooseColor(HWND owner, uint32_t* color) {
    CHOOSECOLORW chooser = {};
    chooser.lStructSize = sizeof(chooser);
    chooser.hwndOwner = owner;
    chooser.rgbResult = toColorRef(*color);
    chooser.lpCustColors = gState.customColors;
    chooser.Flags = CC_RGBINIT | CC_FULLOPEN;
    if (!ChooseColorW(&chooser)) return false;
    *color = (static_cast<uint32_t>(GetRValue(chooser.rgbResult)) << 16) |
             (static_cast<uint32_t>(GetGValue(chooser.rgbResult)) << 8) | GetBValue(chooser.rgbResult);
    return true;
}

// ---- Keeping the controls in sync with the profile being edited --------------------

// Recreates the brushes that paint the two color swatches.
void refreshSwatches() {
    if (gState.baseColorBrush) DeleteObject(gState.baseColorBrush);
    if (gState.brushColorBrush) DeleteObject(gState.brushColorBrush);
    gState.baseColorBrush = CreateSolidBrush(toColorRef(currentProfile().defaultColor));
    gState.brushColorBrush = CreateSolidBrush(toColorRef(gState.brushColor));
    InvalidateRect(GetDlgItem(gState.window, kIdBaseColorSwatch), nullptr, TRUE);
    InvalidateRect(GetDlgItem(gState.window, kIdBrushColorSwatch), nullptr, TRUE);
    InvalidateRect(gState.keyboardCanvas, nullptr, FALSE);
}

void refreshGamesList() {
    SendMessageW(gState.gamesList, LB_RESETCONTENT, 0, 0);
    for (const std::wstring& process : currentProfile().processes) {
        SendMessageW(gState.gamesList, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(process.c_str()));
    }
}

void updateSliderTexts() {
    SetWindowTextW(gState.brightnessText, (std::to_wstring(currentProfile().lighting.brightness) + L" %").c_str());
    SetWindowTextW(gState.speedText, std::to_wstring(currentProfile().lighting.speed).c_str());
}

// With per-key colors turned off, glab leaves the keyboard's colors alone, so
// everything that edits them is disabled and the drawing turns grey.
void updatePerKeyState() {
    const bool enabled = currentProfile().customColors;
    SendMessageW(gState.perKeyCheck, BM_SETCHECK, enabled ? BST_CHECKED : BST_UNCHECKED, 0);
    for (int id : {kIdBaseColorButton, kIdBrushColorButton, kIdPaintAll, kIdClearAll}) {
        EnableWindow(GetDlgItem(gState.window, id), enabled);
    }
    EnableWindow(gState.keyboardCanvas, enabled);
    InvalidateRect(gState.keyboardCanvas, nullptr, FALSE);
}

// Fills every control from the profile selected in the combo box.
void loadProfileIntoControls() {
    gState.filling = true;
    SetWindowTextW(gState.nameEdit, currentProfile().name.c_str());
    gState.filling = false;

    const Profile& profile = currentProfile();
    // The idle profile has no games: it is what runs when none is open.
    SetWindowTextW(gState.gamesGroup, profile.isIdle() ? tr(Text::kGroupIdle) : tr(Text::kGroupGames));
    for (HWND control : {gState.gamesList, gState.addGameButton, gState.browseGameButton, gState.removeGameButton}) {
        EnableWindow(control, !profile.isIdle());
    }
    refreshGamesList();
    SendMessageW(gState.brightnessSlider, TBM_SETPOS, TRUE, profile.lighting.brightness);
    SendMessageW(gState.speedSlider, TBM_SETPOS, TRUE, profile.lighting.speed);
    SendMessageW(gState.modeCombo, CB_SETCURSEL, profile.lighting.mode - 1, 0);
    updateSliderTexts();
    refreshSwatches();
    updatePerKeyState();
}

void updateDeviceLabel() {
    const glab::DeviceId& id = gState.edit.device;
    const std::wstring text = format(tr(Text::kLabelKeyboard), {gState.edit.deviceName, hex4(id.vendorId),
                                                                hex4(id.productId), hex4(id.usagePage)});
    SetWindowTextW(gState.deviceLabel, text.c_str());
}

// ---- The clickable keyboard ---------------------------------------------------------------

float keyUnit() { return kKeyUnitPixels * gState.dpiScale; }

// The key under a point of the canvas, or null.
const glab::KeyBox* keyAt(int pixelX, int pixelY) {
    const float unitX = pixelX / keyUnit();
    const float unitY = pixelY / keyUnit();
    for (const glab::KeyBox& key : glab::keyboardLayout()) {
        if (unitX >= key.x && unitX < key.x + key.w && unitY >= key.y && unitY < key.y + key.h) return &key;
    }
    return nullptr;
}

// Paints (or, with `erase`, clears) the key under the mouse.
void paintKeyAt(HWND canvas, LPARAM mousePosition, bool erase) {
    const glab::KeyBox* box = keyAt(GET_X_LPARAM(mousePosition), GET_Y_LPARAM(mousePosition));
    if (!box) return;
    const std::string name = glab::keyName(box->slot);
    if (name.empty()) return;

    auto& colors = currentProfile().keyColors;
    if (erase) {
        if (colors.erase(name) == 0) return;  // nothing changed
    } else {
        const auto it = colors.find(name);
        if (it != colors.end() && it->second == gState.brushColor) return;  // already that color
        colors[name] = gState.brushColor;
    }
    InvalidateRect(canvas, nullptr, FALSE);
}

// Draws every key with its color and label.
void drawKeyboard(HDC dc) {
    HGDIOBJ oldFont = SelectObject(dc, gState.keyFont);
    SetBkMode(dc, TRANSPARENT);
    const float unit = keyUnit();
    const bool perKeyColors = currentProfile().customColors;

    for (const glab::KeyBox& key : glab::keyboardLayout()) {
        const std::string name = glab::keyName(key.slot);
        const uint32_t color = perKeyColors ? colorOfKey(name) : kDisabledKeyColor;
        const int left = static_cast<int>(key.x * unit) + 1;
        const int top = static_cast<int>(key.y * unit) + 1;
        const int right = static_cast<int>((key.x + key.w) * unit) - 1;
        const int bottom = static_cast<int>((key.y + key.h) * unit) - 1;

        // A thick black border marks keys that have their own color.
        const bool own = perKeyColors && hasOwnColor(name);
        HBRUSH fill = CreateSolidBrush(toColorRef(color));
        HPEN pen = CreatePen(PS_SOLID, own ? 2 : 1, own ? RGB(0, 0, 0) : RGB(110, 110, 110));
        HGDIOBJ oldBrush = SelectObject(dc, fill);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        RoundRect(dc, left, top, right, bottom, 8, 8);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(fill);
        DeleteObject(pen);

        // Black text on light keys, white text on dark ones.
        const int luminance =
            (((color >> 16) & 0xFF) * 299 + ((color >> 8) & 0xFF) * 587 + (color & 0xFF) * 114) / 1000;
        SetTextColor(dc, luminance > 140 ? RGB(0, 0, 0) : RGB(255, 255, 255));
        RECT textRect = {left, top, right, bottom};
        const std::wstring label = keyLabel(name);
        DrawTextW(dc, label.c_str(), static_cast<int>(label.size()), &textRect,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    SelectObject(dc, oldFont);
}

LRESULT CALLBACK keyboardCanvasProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_ERASEBKGND:
            return 1;  // everything is painted in WM_PAINT, which avoids flicker
        case WM_PAINT: {
            // Draw into an off-screen bitmap first, then copy it in one go.
            PAINTSTRUCT paint;
            HDC dc = BeginPaint(window, &paint);
            RECT client;
            GetClientRect(window, &client);
            HDC memoryDc = CreateCompatibleDC(dc);
            HBITMAP bitmap = CreateCompatibleBitmap(dc, client.right, client.bottom);
            HGDIOBJ oldBitmap = SelectObject(memoryDc, bitmap);
            FillRect(memoryDc, &client, GetSysColorBrush(COLOR_BTNFACE));
            drawKeyboard(memoryDc);
            BitBlt(dc, 0, 0, client.right, client.bottom, memoryDc, 0, 0, SRCCOPY);
            SelectObject(memoryDc, oldBitmap);
            DeleteObject(bitmap);
            DeleteDC(memoryDc);
            EndPaint(window, &paint);
            return 0;
        }
        case WM_LBUTTONDOWN:  // paint
            SetCapture(window);
            paintKeyAt(window, lParam, false);
            return 0;
        case WM_RBUTTONDOWN:  // erase
            SetCapture(window);
            paintKeyAt(window, lParam, true);
            return 0;
        case WM_MOUSEMOVE:  // dragging paints or erases every key passed over
            if (wParam & MK_LBUTTON) paintKeyAt(window, lParam, false);
            else if (wParam & MK_RBUTTON) paintKeyAt(window, lParam, true);
            return 0;
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
            ReleaseCapture();
            return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

// ---- Dialog helpers shared by the two pickers ---------------------------------------------

// Creates a child control of a picker dialog, in design pixels.
HWND createPickerChild(HWND parent, const wchar_t* className, const std::wstring& text, DWORD style, int x, int y,
                       int width, int height, int id) {
    HWND control = CreateWindowExW(0, className, text.c_str(), WS_CHILD | WS_VISIBLE | style, scaled(x), scaled(y),
                                   scaled(width), scaled(height), parent,
                                   reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), gState.instance, nullptr);
    SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(gState.font), TRUE);
    return control;
}

// Creates a centered popup dialog over `owner`.
HWND createPickerWindow(HWND owner, const wchar_t* className, const wchar_t* title, int width, int height) {
    RECT ownerRect;
    GetWindowRect(owner, &ownerRect);
    const int w = scaled(width);
    const int h = scaled(height);
    const int x = ownerRect.left + (ownerRect.right - ownerRect.left - w) / 2;
    const int y = ownerRect.top + (ownerRect.bottom - ownerRect.top - h) / 2;
    return CreateWindowExW(WS_EX_DLGMODALFRAME, className, title, WS_POPUP | WS_CAPTION | WS_SYSMENU, x, y, w, h, owner,
                           nullptr, gState.instance, nullptr);
}

// ---- Running-program picker -----------------------------------------------------------------

struct ProcessPicker {
    HWND window = nullptr;
    HWND list = nullptr;
    HWND showAll = nullptr;
    bool finished = false;
    bool accepted = false;
    std::wstring chosen;
};
ProcessPicker* gProcessPicker = nullptr;

// Fills the list with windowed programs, or with every process if requested.
void fillProcessPicker() {
    SendMessageW(gProcessPicker->list, LB_RESETCONTENT, 0, 0);
    std::vector<std::wstring> names;
    if (SendMessageW(gProcessPicker->showAll, BM_GETCHECK, 0, 0) == BST_CHECKED) {
        const std::set<std::wstring> all = runningProcessNames();
        names.assign(all.begin(), all.end());
    } else {
        names = windowedProcessNames();
    }
    for (const std::wstring& name : names) {
        SendMessageW(gProcessPicker->list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name.c_str()));
    }
}

LRESULT CALLBACK processPickerProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_COMMAND: {
            const int id = LOWORD(wParam);
            const int code = HIWORD(wParam);
            if (id == kIdProcessRefresh || id == kIdProcessShowAll) {
                fillProcessPicker();
                return 0;
            }
            // "Add" or a double click accepts the selected program.
            if (id == IDOK || (id == kIdProcessList && code == LBN_DBLCLK)) {
                const int index = static_cast<int>(SendMessageW(gProcessPicker->list, LB_GETCURSEL, 0, 0));
                if (index >= 0) {
                    wchar_t text[512];
                    SendMessageW(gProcessPicker->list, LB_GETTEXT, index, reinterpret_cast<LPARAM>(text));
                    gProcessPicker->chosen = text;
                    gProcessPicker->accepted = true;
                    DestroyWindow(window);
                }
                return 0;
            }
            if (id == IDCANCEL) {
                DestroyWindow(window);
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            gProcessPicker->finished = true;
            return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

// Shows the picker as a modal dialog. Returns true and the program name if the
// user chose one.
bool pickRunningProcess(HWND owner, std::wstring* chosen) {
    ProcessPicker picker;
    gProcessPicker = &picker;
    picker.window = createPickerWindow(owner, kProcessPickerClass, tr(Text::kPickerTitle), 380, 470);

    createPickerChild(picker.window, L"STATIC", tr(Text::kPickerHelp), SS_LEFT, 12, 10, 350, 34, 0);
    picker.list = createPickerChild(picker.window, L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP,
                                    12, 50, 350, 290, kIdProcessList);
    picker.showAll = createPickerChild(picker.window, L"BUTTON", tr(Text::kPickerShowAll),
                                       BS_AUTOCHECKBOX | WS_TABSTOP, 12, 348, 250, 22, kIdProcessShowAll);
    createPickerChild(picker.window, L"BUTTON", tr(Text::kButtonRefresh), BS_PUSHBUTTON | WS_TABSTOP, 12, 384, 100, 28,
                      kIdProcessRefresh);
    createPickerChild(picker.window, L"BUTTON", tr(Text::kButtonAdd), BS_DEFPUSHBUTTON | WS_TABSTOP, 190, 384, 84, 28,
                      IDOK);
    createPickerChild(picker.window, L"BUTTON", tr(Text::kButtonCancel), BS_PUSHBUTTON | WS_TABSTOP, 280, 384, 82, 28,
                      IDCANCEL);
    fillProcessPicker();

    // Modal loop: the settings window is disabled until the picker closes.
    EnableWindow(owner, FALSE);
    ShowWindow(picker.window, SW_SHOW);
    MSG message;
    while (!picker.finished && GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(picker.window, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    EnableWindow(owner, TRUE);
    SetForegroundWindow(owner);
    gProcessPicker = nullptr;

    if (picker.accepted) *chosen = picker.chosen;
    return picker.accepted;
}

// ---- Keyboard picker ----------------------------------------------------------------------------

struct DevicePicker {
    HWND window = nullptr;
    HWND list = nullptr;
    HWND showAll = nullptr;
    HWND checkButton = nullptr;
    HWND useButton = nullptr;
    std::vector<glab::DeviceInfo> devices;  // what the list shows, in the same order
    std::set<size_t> verified;              // list rows that passed the compatibility check
    bool warned = false;                    // the one-time warning has been shown
    bool finished = false;
    bool accepted = false;
    glab::DeviceId chosenId;
    std::wstring chosenName;
};
DevicePicker* gDevicePicker = nullptr;

// One line of the list: "Name - Manufacturer   [VID:PID, interface PAGE]".
std::wstring describeDevice(const glab::DeviceInfo& device) {
    std::wstring name = device.product.empty() ? std::wstring(tr(Text::kDeviceUnnamed)) : device.product;
    if (!device.manufacturer.empty()) name += L" — " + device.manufacturer;
    return format(tr(Text::kDeviceRow), {name, hex4(device.id.vendorId), hex4(device.id.productId),
                                         hex4(device.id.usagePage)});
}

// The selected row, or -1.
int selectedDeviceRow() {
    const int row = static_cast<int>(SendMessageW(gDevicePicker->list, LB_GETCURSEL, 0, 0));
    return (row >= 0 && row < static_cast<int>(gDevicePicker->devices.size())) ? row : -1;
}

// The reference keyboard can always be used; any other device only after it
// has passed the compatibility check.
bool isDeviceUsable(int row) {
    return gDevicePicker->devices[row].id == glab::DeviceId() ||
           gDevicePicker->verified.count(static_cast<size_t>(row)) != 0;
}

void updateDevicePickerButtons() {
    const int row = selectedDeviceRow();
    EnableWindow(gDevicePicker->checkButton, row >= 0);
    EnableWindow(gDevicePicker->useButton, row >= 0 && isDeviceUsable(row));
}

void fillDevicePicker() {
    const bool anyDevice = SendMessageW(gDevicePicker->showAll, BM_GETCHECK, 0, 0) == BST_CHECKED;
    gDevicePicker->devices = glab::listCandidateDevices(anyDevice);
    gDevicePicker->verified.clear();
    SendMessageW(gDevicePicker->list, LB_RESETCONTENT, 0, 0);
    for (const glab::DeviceInfo& device : gDevicePicker->devices) {
        SendMessageW(gDevicePicker->list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(describeDevice(device).c_str()));
    }
    updateDevicePickerButtons();
}

// Localized reason shown when the compatibility check fails.
const wchar_t* probeFailureReason(glab::ProbeResult result) {
    switch (result) {
        case glab::ProbeResult::kNotFound:
            return tr(Text::kProbeReasonNotFound);
        case glab::ProbeResult::kBusy:
            return tr(Text::kProbeReasonBusy);
        case glab::ProbeResult::kNoResponse:
        case glab::ProbeResult::kCompatible:
            break;
    }
    return tr(Text::kProbeReasonNoResponse);
}

// Sends the single read packet to the selected device and reports the result.
void checkSelectedDevice(HWND dialog) {
    const int row = selectedDeviceRow();
    if (row < 0) return;

    // Warn once: a device with another protocol might act on the packet.
    if (!gDevicePicker->warned) {
        const int answer = MessageBoxW(dialog, tr(Text::kProbeWarning), L"glab",
                                       MB_OKCANCEL | MB_ICONWARNING | MB_DEFBUTTON2);
        if (answer != IDOK) return;
        gDevicePicker->warned = true;
    }

    HCURSOR previousCursor = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    const glab::ProbeResult result = glab::probeDevice(gDevicePicker->devices[row].id);
    SetCursor(previousCursor);

    if (result == glab::ProbeResult::kCompatible) {
        gDevicePicker->verified.insert(static_cast<size_t>(row));
        MessageBoxW(dialog, tr(Text::kProbeCompatible), L"glab", MB_OK | MB_ICONINFORMATION);
    } else {
        const std::wstring message = format(tr(Text::kProbeFailed), {probeFailureReason(result)});
        MessageBoxW(dialog, message.c_str(), L"glab", MB_OK | MB_ICONWARNING);
    }
    updateDevicePickerButtons();
}

LRESULT CALLBACK devicePickerProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_COMMAND: {
            const int id = LOWORD(wParam);
            const int code = HIWORD(wParam);
            if (id == kIdDeviceRefresh || id == kIdDeviceShowAll) {
                fillDevicePicker();
                return 0;
            }
            if (id == kIdDeviceList && code == LBN_SELCHANGE) {
                updateDevicePickerButtons();
                return 0;
            }
            if (id == kIdDeviceCheck) {
                checkSelectedDevice(window);
                return 0;
            }
            // "Use this" or a double click accepts the selected device, if allowed.
            if (id == IDOK || (id == kIdDeviceList && code == LBN_DBLCLK)) {
                const int row = selectedDeviceRow();
                if (row >= 0 && isDeviceUsable(row)) {
                    const glab::DeviceInfo& device = gDevicePicker->devices[row];
                    gDevicePicker->chosenId = device.id;
                    gDevicePicker->chosenName =
                        device.product.empty() ? std::wstring(tr(Text::kDeviceUnnamedKeyboard)) : device.product;
                    gDevicePicker->accepted = true;
                    DestroyWindow(window);
                }
                return 0;
            }
            if (id == IDCANCEL) {
                DestroyWindow(window);
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            gDevicePicker->finished = true;
            return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

// Shows the keyboard picker as a modal dialog.
bool pickKeyboard(HWND owner, glab::DeviceId* id, std::wstring* name) {
    DevicePicker picker;
    gDevicePicker = &picker;
    picker.window = createPickerWindow(owner, kDevicePickerClass, tr(Text::kDevicePickerTitle), 620, 480);

    createPickerChild(picker.window, L"STATIC", tr(Text::kDevicePickerHelp), SS_LEFT, 12, 10, 590, 40, 0);
    picker.list = createPickerChild(picker.window, L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP,
                                    12, 56, 590, 250, kIdDeviceList);
    picker.showAll = createPickerChild(picker.window, L"BUTTON", tr(Text::kDeviceShowAll),
                                       BS_AUTOCHECKBOX | WS_TABSTOP, 12, 314, 420, 22, kIdDeviceShowAll);
    createPickerChild(picker.window, L"STATIC", tr(Text::kDeviceHint), SS_LEFT, 12, 344, 590, 40, 0);
    createPickerChild(picker.window, L"BUTTON", tr(Text::kButtonRefresh), BS_PUSHBUTTON | WS_TABSTOP, 12, 400, 100, 30,
                      kIdDeviceRefresh);
    picker.checkButton = createPickerChild(picker.window, L"BUTTON", tr(Text::kButtonCheckCompat),
                                           BS_PUSHBUTTON | WS_TABSTOP, 120, 400, 200, 30, kIdDeviceCheck);
    picker.useButton = createPickerChild(picker.window, L"BUTTON", tr(Text::kButtonUseThis),
                                         BS_DEFPUSHBUTTON | WS_TABSTOP, 420, 400, 90, 30, IDOK);
    createPickerChild(picker.window, L"BUTTON", tr(Text::kButtonCancel), BS_PUSHBUTTON | WS_TABSTOP, 516, 400, 86, 30,
                      IDCANCEL);
    fillDevicePicker();

    EnableWindow(owner, FALSE);
    ShowWindow(picker.window, SW_SHOW);
    MSG message;
    while (!picker.finished && GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(picker.window, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    EnableWindow(owner, TRUE);
    SetForegroundWindow(owner);
    gDevicePicker = nullptr;

    if (picker.accepted) {
        *id = picker.chosenId;
        *name = picker.chosenName;
    }
    return picker.accepted;
}

// ---- Actions behind the buttons ---------------------------------------------------------------------

// Adds a program to the current profile's games (lower case, no repeats).
void addGame(const std::wstring& processName) {
    const std::wstring lower = toLowerCase(processName);
    std::vector<std::wstring>& games = currentProfile().processes;
    if (lower.empty() || std::find(games.begin(), games.end(), lower) != games.end()) return;
    games.push_back(lower);
    refreshGamesList();
}

// Lets the user pick an .exe file and adds its file name.
void browseForGame() {
    wchar_t file[MAX_PATH] = {};
    // The filter is a double-null-terminated list of "description\0pattern\0".
    const std::wstring filter = std::wstring(tr(Text::kFilterPrograms)) + L'\0' + L"*.exe" + L'\0' + L'\0';

    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = gState.window;
    dialog.lpstrFilter = filter.c_str();
    dialog.lpstrFile = file;
    dialog.nMaxFile = MAX_PATH;
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&dialog)) return;

    const wchar_t* lastSlash = wcsrchr(file, L'\\');
    addGame(lastSlash ? lastSlash + 1 : file);
}

// Applies the profile being edited to the keyboard, so the user can see it.
void testCurrentProfile() {
    HCURSOR previousCursor = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    std::wstring error;
    const bool ok = applyProfile(currentProfile(), gState.edit.device, &error);
    SetCursor(previousCursor);
    if (!ok) MessageBoxW(gState.window, error.c_str(), L"glab", MB_OK | MB_ICONWARNING);
}

// Replaces the profile names with the ones stored in the keyboard.
void readNamesFromKeyboard() {
    std::vector<std::wstring> names;
    if (!readProfileNames(gState.edit.device, &names)) {
        MessageBoxW(gState.window, tr(Text::kErrReadNames), L"glab", MB_OK | MB_ICONWARNING);
        return;
    }
    SendMessageW(gState.profileCombo, CB_RESETCONTENT, 0, 0);
    for (size_t i = 0; i < gState.edit.profiles.size(); ++i) {
        if (i < names.size() && !names[i].empty()) gState.edit.profiles[i].name = names[i];
        SendMessageW(gState.profileCombo, CB_ADDSTRING, 0,
                     reinterpret_cast<LPARAM>(gState.edit.profiles[i].name.c_str()));
    }
    SendMessageW(gState.profileCombo, CB_SETCURSEL, gState.selectedProfile, 0);
    loadProfileIntoControls();
}

// Copies the keyboard's current lighting into the profile being edited.
void readLightingFromKeyboard() {
    HCURSOR previousCursor = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    std::wstring error;
    const bool ok = readLightingInto(currentProfile(), gState.edit.device, &error);
    SetCursor(previousCursor);
    if (ok) loadProfileIntoControls();
    else MessageBoxW(gState.window, error.c_str(), L"glab", MB_OK | MB_ICONWARNING);
}

// ---- Building the settings window ---------------------------------------------------------------------

void createControls() {
    // Top row: profile selection, name, and the polling interval.
    createChild(L"STATIC", tr(Text::kLabelProfile), SS_LEFT, 16, 18, 60, 20, 0);
    gState.profileCombo = createChild(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 80, 14, 150, 200,
                                      kIdProfileCombo);
    createChild(L"BUTTON", tr(Text::kButtonReadNames), BS_PUSHBUTTON | WS_TABSTOP, 236, 13, 90, 26, kIdReadNames);
    for (const Profile& profile : gState.edit.profiles) {
        SendMessageW(gState.profileCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(profile.name.c_str()));
    }
    SendMessageW(gState.profileCombo, CB_SETCURSEL, gState.selectedProfile, 0);

    createChild(L"STATIC", tr(Text::kLabelName), SS_RIGHT, 336, 18, 56, 20, 0);
    gState.nameEdit = createChild(L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 398, 14, 200, 24, kIdNameEdit,
                                  WS_EX_CLIENTEDGE);
    SendMessageW(gState.nameEdit, EM_LIMITTEXT, 40, 0);

    createChild(L"STATIC", tr(Text::kLabelPollInterval), SS_RIGHT, 612, 18, 168, 20, 0);
    gState.pollEdit = createChild(L"EDIT", L"", ES_NUMBER | ES_AUTOHSCROLL | WS_TABSTOP, 786, 14, 64, 24, kIdPollEdit,
                                  WS_EX_CLIENTEDGE);
    SendMessageW(gState.pollEdit, EM_LIMITTEXT, 5, 0);
    SetWindowTextW(gState.pollEdit, gState.pollText.c_str());
    createChild(L"STATIC", tr(Text::kUnitMilliseconds), SS_LEFT, 856, 18, 30, 20, 0);

    // Left column: games that activate the profile.
    gState.gamesGroup = createChild(L"BUTTON", tr(Text::kGroupGames), BS_GROUPBOX, 16, 52, 310, 200, kIdGamesGroup);
    gState.gamesList = createChild(L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP, 28, 74, 286, 110,
                                   kIdGamesList);
    gState.addGameButton = createChild(L"BUTTON", tr(Text::kButtonAddRunning), BS_PUSHBUTTON | WS_TABSTOP, 28, 192, 138,
                                       26, kIdAddGame);
    gState.browseGameButton = createChild(L"BUTTON", tr(Text::kButtonBrowse), BS_PUSHBUTTON | WS_TABSTOP, 172, 192, 142,
                                          26, kIdBrowseGame);
    gState.removeGameButton = createChild(L"BUTTON", tr(Text::kButtonRemove), BS_PUSHBUTTON | WS_TABSTOP, 28, 222, 138,
                                          26, kIdRemoveGame);

    // Left column: lighting.
    createChild(L"BUTTON", tr(Text::kGroupLighting), BS_GROUPBOX, 16, 262, 310, 250, 0);
    createChild(L"STATIC", tr(Text::kLabelBrightness), SS_LEFT, 28, 290, 60, 18, 0);
    gState.brightnessSlider =
        createChild(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 90, 284, 170, 28, kIdBrightness);
    SendMessageW(gState.brightnessSlider, TBM_SETRANGE, TRUE, MAKELONG(0, 100));
    gState.brightnessText = createChild(L"STATIC", L"", SS_RIGHT, 264, 290, 50, 18, kIdBrightnessText);
    createChild(L"STATIC", tr(Text::kLabelSpeed), SS_LEFT, 28, 326, 60, 18, 0);
    gState.speedSlider =
        createChild(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 90, 320, 170, 28, kIdSpeed);
    SendMessageW(gState.speedSlider, TBM_SETRANGE, TRUE, MAKELONG(0, 100));
    gState.speedText = createChild(L"STATIC", L"", SS_RIGHT, 264, 326, 50, 18, kIdSpeedText);
    createChild(L"STATIC", tr(Text::kLabelMode), SS_LEFT, 28, 366, 80, 18, 0);
    gState.modeCombo = createChild(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 112, 362, 120, 260,
                                   kIdModeCombo);
    for (int mode = 1; mode <= 21; ++mode) {
        const std::wstring text = L"L" + std::to_wstring(mode);
        SendMessageW(gState.modeCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str()));
    }
    createChild(L"BUTTON", tr(Text::kButtonBaseColor), BS_PUSHBUTTON | WS_TABSTOP, 28, 410, 138, 26, kIdBaseColorButton);
    createChild(L"STATIC", L"", SS_LEFT | WS_BORDER, 174, 410, 44, 26, kIdBaseColorSwatch);
    createChild(L"STATIC", tr(Text::kHintBaseColor), SS_LEFT, 226, 416, 96, 30, 0);
    createChild(L"BUTTON", tr(Text::kButtonBrushColor), BS_PUSHBUTTON | WS_TABSTOP, 28, 448, 138, 26,
                kIdBrushColorButton);
    createChild(L"STATIC", L"", SS_LEFT | WS_BORDER, 174, 448, 44, 26, kIdBrushColorSwatch);
    createChild(L"STATIC", tr(Text::kHintBrushColor), SS_LEFT, 226, 454, 96, 30, 0);
    gState.perKeyCheck = createChild(L"BUTTON", tr(Text::kCheckPerKeyColors), BS_AUTOCHECKBOX | WS_TABSTOP, 28, 484, 290,
                                     22, kIdPerKeyCheck);

    // Right column: the clickable keyboard and its buttons.
    const int canvasWidth = static_cast<int>(std::ceil(glab::layoutWidth() * kKeyUnitPixels)) + 2;
    const int canvasHeight = static_cast<int>(std::ceil(glab::layoutHeight() * kKeyUnitPixels)) + 2;
    gState.keyboardCanvas = createChild(kKeyboardClass, L"", 0, 344, 52, canvasWidth, canvasHeight, kIdKeyboardCanvas);
    const int belowCanvas = 52 + canvasHeight + 10;
    createChild(L"STATIC", tr(Text::kHintPainting), SS_LEFT, 344, belowCanvas, canvasWidth, 36, 0);
    createChild(L"BUTTON", tr(Text::kButtonPaintAll), BS_PUSHBUTTON | WS_TABSTOP, 344, belowCanvas + 44, 190, 28,
                kIdPaintAll);
    createChild(L"BUTTON", tr(Text::kButtonClearAll), BS_PUSHBUTTON | WS_TABSTOP, 542, belowCanvas + 44, 170, 28,
                kIdClearAll);
    createChild(L"BUTTON", tr(Text::kButtonReadLighting), BS_PUSHBUTTON | WS_TABSTOP, 720, belowCanvas + 44,
                canvasWidth - 376, 28, kIdReadLighting);

    // Right column: web configuration address and the keyboard in use.
    createChild(L"STATIC", tr(Text::kLabelWebUrl), SS_LEFT, 344, belowCanvas + 96, canvasWidth, 18, 0);
    gState.urlEdit = createChild(L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 344, belowCanvas + 118, canvasWidth - 124, 24,
                                 kIdUrlEdit, WS_EX_CLIENTEDGE);
    SendMessageW(gState.urlEdit, EM_LIMITTEXT, 500, 0);
    SetWindowTextW(gState.urlEdit, gState.urlText.c_str());
    createChild(L"BUTTON", tr(Text::kButtonDefault), BS_PUSHBUTTON | WS_TABSTOP, 344 + canvasWidth - 114,
                belowCanvas + 117, 114, 26, kIdUrlDefault);
    gState.deviceLabel = createChild(L"STATIC", L"", SS_LEFT, 344, belowCanvas + 160, canvasWidth, 20, kIdDeviceLabel);
    updateDeviceLabel();
    createChild(L"BUTTON", tr(Text::kButtonChooseKeyboard), BS_PUSHBUTTON | WS_TABSTOP, 344, belowCanvas + 184, 220, 28,
                kIdChooseDevice);

    // Bottom row.
    createChild(L"BUTTON", tr(Text::kButtonTest), BS_PUSHBUTTON | WS_TABSTOP, 16, 536, 170, 32, kIdTest);
    createChild(L"BUTTON", tr(Text::kButtonWebConfig), BS_PUSHBUTTON | WS_TABSTOP, 196, 536, 230, 32, kIdWebConfig);
    createChild(L"STATIC", tr(Text::kLabelLanguage), SS_RIGHT, 436, 545, 74, 20, 0);
    gState.languageCombo = createChild(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 516, 540, 172,
                                       120, kIdLanguageCombo);
    // The order matches the Language enum: automatic, English, Spanish.
    for (Text text : {Text::kLanguageAuto, Text::kLanguageEnglish, Text::kLanguageSpanish}) {
        SendMessageW(gState.languageCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(tr(text)));
    }
    SendMessageW(gState.languageCombo, CB_SETCURSEL, static_cast<int>(gState.edit.language), 0);
    createChild(L"BUTTON", tr(Text::kButtonSave), BS_DEFPUSHBUTTON | WS_TABSTOP, 704, 536, 120, 32, IDOK);
    createChild(L"BUTTON", tr(Text::kButtonCancel), BS_PUSHBUTTON | WS_TABSTOP, 832, 536, 112, 32, IDCANCEL);
}

BOOL CALLBACK collectChildWindow(HWND child, LPARAM parameter) {
    reinterpret_cast<std::vector<HWND>*>(parameter)->push_back(child);
    return TRUE;
}

// Recreates every control, so all texts pick up a newly selected language.
void rebuildControls() {
    // Free-text fields are recreated, so remember what has been typed.
    gState.pollText = readWindowText(gState.pollEdit);
    gState.urlText = readWindowText(gState.urlEdit);

    std::vector<HWND> children;
    EnumChildWindows(gState.window, collectChildWindow, reinterpret_cast<LPARAM>(&children));
    for (HWND child : children) DestroyWindow(child);

    createControls();
    loadProfileIntoControls();
    SetWindowTextW(gState.window, tr(Text::kSettingsTitle));
}

// Checks the general fields and, if valid, stores them in the edited config.
// Returns false after telling the user what is wrong.
bool applyGeneralFieldsToConfig(HWND dialog) {
    // Polling interval: a number within the allowed range.
    const std::wstring pollText = readWindowText(gState.pollEdit);
    wchar_t* end = nullptr;
    const long poll = wcstol(pollText.c_str(), &end, 10);
    if (end == pollText.c_str() || *end != L'\0' || poll < kMinPollMs || poll > kMaxPollMs) {
        const std::wstring message =
            format(tr(Text::kErrPollRange), {std::to_wstring(kMinPollMs), std::to_wstring(kMaxPollMs)});
        MessageBoxW(dialog, message.c_str(), L"glab", MB_OK | MB_ICONWARNING);
        SetFocus(gState.pollEdit);
        return false;
    }

    // Web address: empty means "use the default"; otherwise http(s) only.
    std::wstring url = readUrlField();
    if (url.empty()) url = kDefaultWebUrl;
    if (!isWebUrl(url)) {
        MessageBoxW(dialog, tr(Text::kErrUrlScheme), L"glab", MB_OK | MB_ICONWARNING);
        SetFocus(gState.urlEdit);
        return false;
    }

    gState.edit.pollMs = static_cast<int>(poll);
    gState.edit.webUrl = url;
    gState.edit.imported = true;  // whatever the user saves is now their own configuration
    // Never save a profile without a name.
    for (size_t i = 0; i < gState.edit.profiles.size(); ++i) {
        if (gState.edit.profiles[i].name.empty()) {
            gState.edit.profiles[i].name = format(tr(Text::kDefaultProfileName), {std::to_wstring(i + 1)});
        }
    }
    return true;
}

// Handles WM_COMMAND notifications of the settings window.
void onCommand(HWND window, int id, int code) {
    switch (id) {
        case kIdProfileCombo:
            if (code == CBN_SELCHANGE) {
                gState.selectedProfile = static_cast<int>(SendMessageW(gState.profileCombo, CB_GETCURSEL, 0, 0));
                loadProfileIntoControls();
            }
            break;
        case kIdNameEdit:
            // Renaming updates the profile and the matching entry of the combo box.
            if (code == EN_CHANGE && !gState.filling) {
                const std::wstring name = readWindowText(gState.nameEdit);
                currentProfile().name = name;
                const int selected = gState.selectedProfile;
                SendMessageW(gState.profileCombo, CB_DELETESTRING, selected, 0);
                SendMessageW(gState.profileCombo, CB_INSERTSTRING, selected, reinterpret_cast<LPARAM>(name.c_str()));
                SendMessageW(gState.profileCombo, CB_SETCURSEL, selected, 0);
            }
            break;
        case kIdReadNames:
            readNamesFromKeyboard();
            break;
        case kIdReadLighting:
            readLightingFromKeyboard();
            break;
        case kIdPerKeyCheck:
            if (code == BN_CLICKED) {
                currentProfile().customColors = SendMessageW(gState.perKeyCheck, BM_GETCHECK, 0, 0) == BST_CHECKED;
                updatePerKeyState();
            }
            break;
        case kIdModeCombo:
            if (code == CBN_SELCHANGE) {
                currentProfile().lighting.mode = static_cast<int>(SendMessageW(gState.modeCombo, CB_GETCURSEL, 0, 0)) + 1;
            }
            break;
        case kIdAddGame: {
            std::wstring name;
            if (pickRunningProcess(window, &name)) addGame(name);
            break;
        }
        case kIdBrowseGame:
            browseForGame();
            break;
        case kIdRemoveGame: {
            const int index = static_cast<int>(SendMessageW(gState.gamesList, LB_GETCURSEL, 0, 0));
            std::vector<std::wstring>& games = currentProfile().processes;
            if (index >= 0 && index < static_cast<int>(games.size())) {
                games.erase(games.begin() + index);
                refreshGamesList();
            }
            break;
        }
        case kIdBaseColorButton:
            if (chooseColor(window, &currentProfile().defaultColor)) refreshSwatches();
            break;
        case kIdBrushColorButton:
            if (chooseColor(window, &gState.brushColor)) refreshSwatches();
            break;
        case kIdPaintAll:
            for (const glab::KeyBox& key : glab::keyboardLayout()) {
                currentProfile().keyColors[glab::keyName(key.slot)] = gState.brushColor;
            }
            InvalidateRect(gState.keyboardCanvas, nullptr, FALSE);
            break;
        case kIdClearAll:
            currentProfile().keyColors.clear();
            InvalidateRect(gState.keyboardCanvas, nullptr, FALSE);
            break;
        case kIdTest:
            testCurrentProfile();
            break;
        case kIdWebConfig:
            openKeyboardWebConfig(window, readUrlField());
            break;
        case kIdUrlDefault:
            SetWindowTextW(gState.urlEdit, kDefaultWebUrl);
            break;
        case kIdChooseDevice: {
            glab::DeviceId deviceId;
            std::wstring deviceName;
            if (pickKeyboard(window, &deviceId, &deviceName)) {
                gState.edit.device = deviceId;
                gState.edit.deviceName = deviceName;
                updateDeviceLabel();
            }
            break;
        }
        case kIdLanguageCombo:
            if (code == CBN_SELCHANGE) {
                const int selected = static_cast<int>(SendMessageW(gState.languageCombo, CB_GETCURSEL, 0, 0));
                gState.edit.language = static_cast<Language>(selected);
                setLanguage(gState.edit.language);
                // The controls must NOT be destroyed from here: this code runs inside
                // the language combo box's own notification, and destroying a control
                // while it is still handling a message crashes comctl32. Post a
                // message instead, so the rebuild runs once the combo box is done.
                PostMessageW(window, kMessageRebuildControls, 0, 0);
            }
            break;
        case IDOK:  // Save
            if (applyGeneralFieldsToConfig(window)) {
                if (gState.callbacks.onSave) gState.callbacks.onSave(gState.edit);
                DestroyWindow(window);
            }
            break;
        case IDCANCEL:
            DestroyWindow(window);
            break;
    }
}

LRESULT CALLBACK settingsWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE:
            gState.window = window;
            createControls();
            loadProfileIntoControls();
            return 0;
        case WM_HSCROLL: {
            // The two sliders report through WM_HSCROLL.
            const HWND slider = reinterpret_cast<HWND>(lParam);
            if (slider == gState.brightnessSlider) {
                currentProfile().lighting.brightness = static_cast<int>(SendMessageW(slider, TBM_GETPOS, 0, 0));
            } else if (slider == gState.speedSlider) {
                currentProfile().lighting.speed = static_cast<int>(SendMessageW(slider, TBM_GETPOS, 0, 0));
            }
            updateSliderTexts();
            return 0;
        }
        case WM_CTLCOLORSTATIC: {
            // The two color swatches are static controls painted with a solid brush.
            const int id = GetDlgCtrlID(reinterpret_cast<HWND>(lParam));
            if (id == kIdBaseColorSwatch) return reinterpret_cast<LRESULT>(gState.baseColorBrush);
            if (id == kIdBrushColorSwatch) return reinterpret_cast<LRESULT>(gState.brushColorBrush);
            break;
        }
        case WM_COMMAND:
            onCommand(window, LOWORD(wParam), HIWORD(wParam));
            return 0;
        case kMessageRebuildControls:
            rebuildControls();
            return 0;
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            gState.window = nullptr;
            if (gState.font) DeleteObject(gState.font);
            if (gState.keyFont) DeleteObject(gState.keyFont);
            if (gState.baseColorBrush) DeleteObject(gState.baseColorBrush);
            if (gState.brushColorBrush) DeleteObject(gState.brushColorBrush);
            gState.font = gState.keyFont = nullptr;
            gState.baseColorBrush = gState.brushColorBrush = nullptr;
            if (gState.callbacks.onClosed) gState.callbacks.onClosed();
            return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

// Registers the window classes once, and the common controls (sliders).
void registerWindowClasses(HINSTANCE instance) {
    static bool registered = false;
    if (registered) return;
    registered = true;

    INITCOMMONCONTROLSEX controls = {sizeof(controls), ICC_BAR_CLASSES | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);

    WNDCLASSEXW windowClass = {};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);

    windowClass.lpfnWndProc = settingsWindowProc;
    windowClass.lpszClassName = kSettingsClass;
    RegisterClassExW(&windowClass);

    windowClass.lpfnWndProc = processPickerProc;
    windowClass.lpszClassName = kProcessPickerClass;
    RegisterClassExW(&windowClass);

    windowClass.lpfnWndProc = devicePickerProc;
    windowClass.lpszClassName = kDevicePickerClass;
    RegisterClassExW(&windowClass);

    windowClass.lpfnWndProc = keyboardCanvasProc;
    windowClass.hbrBackground = nullptr;  // the canvas paints its own background
    windowClass.lpszClassName = kKeyboardClass;
    RegisterClassExW(&windowClass);
}

}  // namespace

HWND settingsWindow() { return gState.window; }

void showSettings(HINSTANCE instance, const Config& current, int selectedProfile, SettingsCallbacks callbacks) {
    if (gState.window) {  // already open: just bring it forward
        if (IsIconic(gState.window)) ShowWindow(gState.window, SW_RESTORE);
        SetForegroundWindow(gState.window);
        return;
    }
    gState.instance = instance;
    registerWindowClasses(instance);

    HDC screen = GetDC(nullptr);
    gState.dpiScale = GetDeviceCaps(screen, LOGPIXELSX) / 96.0f;
    ReleaseDC(nullptr, screen);

    // Use the system message font, and a slightly smaller one for key labels.
    NONCLIENTMETRICSW metrics = {};
    metrics.cbSize = sizeof(metrics);
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0);
    gState.font = CreateFontIndirectW(&metrics.lfMessageFont);
    LOGFONTW smallFont = metrics.lfMessageFont;
    smallFont.lfHeight = static_cast<LONG>(smallFont.lfHeight * 0.85);
    gState.keyFont = CreateFontIndirectW(&smallFont);

    gState.edit = current;
    gState.selectedProfile = std::clamp(selectedProfile, 0, static_cast<int>(gState.edit.profiles.size()) - 1);
    gState.callbacks = std::move(callbacks);
    gState.pollText = std::to_wstring(gState.edit.pollMs);
    gState.urlText = gState.edit.webUrl;

    // The window's client area is 960 x 584 design pixels; grow the frame to fit.
    RECT frame = {0, 0, scaled(960), scaled(584)};
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&frame, style, FALSE);
    HWND window = CreateWindowExW(0, kSettingsClass, tr(Text::kSettingsTitle), style, CW_USEDEFAULT, CW_USEDEFAULT,
                                  frame.right - frame.left, frame.bottom - frame.top, nullptr, nullptr, instance,
                                  nullptr);
    ShowWindow(window, SW_SHOW);
    SetForegroundWindow(window);
}

}  // namespace app
