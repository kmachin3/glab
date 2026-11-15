// system.cpp
#include "system.h"

#include <shellapi.h>
#include <tlhelp32.h>

#include <map>

#include "config.h"
#include "i18n.h"

namespace app {
namespace {

// Per-user "run at logon" registry key and the value glab writes there.
const wchar_t* kRunKeyPath = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
const wchar_t* kRunValueName = L"glab";

// Finds an installed program through the registry's "App Paths" entries, which
// installers create. Returns an empty string if it is not installed.
std::wstring findInstalledProgram(const wchar_t* exeName) {
    const std::wstring keyPath = std::wstring(L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\") + exeName;
    // Installers register per user or per machine, in the 64- or 32-bit view.
    for (HKEY root : {HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE}) {
        for (REGSAM view : {static_cast<REGSAM>(0), static_cast<REGSAM>(KEY_WOW64_32KEY)}) {
            HKEY key;
            if (RegOpenKeyExW(root, keyPath.c_str(), 0, KEY_READ | view, &key) != ERROR_SUCCESS) continue;

            wchar_t raw[MAX_PATH * 2] = {};
            DWORD size = sizeof(raw) - sizeof(wchar_t);
            DWORD type = 0;
            // The default value of the key is the full path of the program.
            const LONG result = RegQueryValueExW(key, nullptr, nullptr, &type, reinterpret_cast<BYTE*>(raw), &size);
            RegCloseKey(key);
            if (result != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ)) continue;

            wchar_t expanded[MAX_PATH * 2] = {};
            ExpandEnvironmentStringsW(raw, expanded, MAX_PATH * 2);
            std::wstring path = expanded;
            if (path.size() >= 2 && path.front() == L'"' && path.back() == L'"') {
                path = path.substr(1, path.size() - 2);  // strip the quotes
            }
            if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) return path;
        }
    }
    return {};
}

// Returns process id -> executable name (lower case) for every process.
std::map<DWORD, std::wstring> readProcessTable() {
    std::map<DWORD, std::wstring> table;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return table;

    PROCESSENTRY32W entry;
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snapshot, &entry)) {
        do {
            table[entry.th32ProcessID] = toLowerCase(entry.szExeFile);
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return table;
}

// EnumWindows callback: collects the process id of every top-level window a
// user would recognise (visible, titled, not a dialog or tool window).
BOOL CALLBACK collectWindowOwners(HWND window, LPARAM parameter) {
    auto* processIds = reinterpret_cast<std::set<DWORD>*>(parameter);
    if (!IsWindowVisible(window) || GetWindowTextLengthW(window) == 0) return TRUE;
    if (GetWindow(window, GW_OWNER)) return TRUE;  // owned windows: dialogs and helpers
    if (GetWindowLongW(window, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) return TRUE;
    DWORD processId = 0;
    GetWindowThreadProcessId(window, &processId);
    if (processId) processIds->insert(processId);
    return TRUE;
}

}  // namespace

std::wstring toWide(const std::string& utf8) {
    if (utf8.empty()) return {};
    const int length = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    std::wstring result(static_cast<size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), result.data(), length);
    return result;
}

std::string toUtf8(const std::wstring& text) {
    if (text.empty()) return {};
    const int length =
        WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), length, nullptr,
                        nullptr);
    return result;
}

std::wstring toLowerCase(std::wstring text) {
    if (!text.empty()) CharLowerBuffW(text.data(), static_cast<DWORD>(text.size()));
    return text;
}

std::set<std::wstring> runningProcessNames() {
    std::set<std::wstring> names;
    for (const auto& entry : readProcessTable()) names.insert(entry.second);
    return names;
}

std::vector<std::wstring> windowedProcessNames() {
    std::set<DWORD> ownerIds;
    EnumWindows(collectWindowOwners, reinterpret_cast<LPARAM>(&ownerIds));

    // Shell components that always have windows but are never games.
    static const std::set<std::wstring> kShellProcesses = {
        L"explorer.exe",          L"applicationframehost.exe",    L"textinputhost.exe",
        L"systemsettings.exe",    L"searchhost.exe",              L"startmenuexperiencehost.exe",
        L"shellexperiencehost.exe", L"widgets.exe",
    };
    const std::map<DWORD, std::wstring> table = readProcessTable();
    const DWORD ownId = GetCurrentProcessId();
    std::set<std::wstring> names;
    for (DWORD processId : ownerIds) {
        if (processId == ownId) continue;
        const auto it = table.find(processId);
        if (it != table.end() && !kShellProcesses.count(it->second)) names.insert(it->second);
    }
    return {names.begin(), names.end()};
}

std::wstring executablePath() {
    wchar_t path[MAX_PATH * 2];
    const DWORD length = GetModuleFileNameW(nullptr, path, static_cast<DWORD>(sizeof(path) / sizeof(path[0])));
    return std::wstring(path, length);
}

bool isAutostartEnabled() {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_READ, &key) != ERROR_SUCCESS) return false;

    wchar_t value[MAX_PATH * 2] = {};
    DWORD size = sizeof(value) - sizeof(wchar_t);
    DWORD type = 0;
    const LONG result = RegQueryValueExW(key, kRunValueName, nullptr, &type, reinterpret_cast<BYTE*>(value), &size);
    RegCloseKey(key);
    if (result != ERROR_SUCCESS || type != REG_SZ) return false;

    // The entry is enabled only if it launches this very executable.
    const std::wstring expected = L"\"" + executablePath() + L"\"";
    return toLowerCase(value) == toLowerCase(expected);
}

bool setAutostart(bool enabled) {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS) return false;

    bool ok = true;
    if (enabled) {
        // Quote the path so folders with spaces work.
        const std::wstring value = L"\"" + executablePath() + L"\"";
        ok = RegSetValueExW(key, kRunValueName, 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()),
                            static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
    } else {
        RegDeleteValueW(key, kRunValueName);
    }
    RegCloseKey(key);
    return ok;
}

bool openKeyboardWebConfig(HWND owner, const std::wstring& url) {
    if (!isWebUrl(url)) {
        MessageBoxW(owner, tr(Text::kErrUrlScheme), L"glab", MB_OK | MB_ICONWARNING);
        return false;
    }

    // Prefer Chrome, then Edge; fall back to the default browser.
    const std::wstring chrome = findInstalledProgram(L"chrome.exe");
    const std::wstring edge = chrome.empty() ? findInstalledProgram(L"msedge.exe") : std::wstring();
    const std::wstring browserName = !chrome.empty()  ? L"Google Chrome"
                                     : !edge.empty()  ? L"Microsoft Edge"
                                                      : std::wstring(tr(Text::kBrowserDefault));

    // Warn first: the page only works in Chromium-based browsers.
    std::wstring message = std::wstring(tr(Text::kWebIntro)) + L"\n\n" + format(tr(Text::kWebOpensIn), {browserName});
    if (chrome.empty() && edge.empty()) message += L"\n" + std::wstring(tr(Text::kWebMayNotWork));
    message += L"\n\n" + std::wstring(tr(Text::kWebBusyNote)) + L"\n\n" + tr(Text::kWebAskOpen);
    if (MessageBoxW(owner, message.c_str(), L"glab", MB_OKCANCEL | MB_ICONINFORMATION) != IDOK) return false;

    const std::wstring& program = !chrome.empty() ? chrome : edge;
    const HINSTANCE result = program.empty()
                                 ? ShellExecuteW(owner, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL)
                                 : ShellExecuteW(owner, L"open", program.c_str(), url.c_str(), nullptr, SW_SHOWNORMAL);
    // ShellExecute reports success with a value greater than 32.
    return reinterpret_cast<INT_PTR>(result) > 32;
}

}  // namespace app
