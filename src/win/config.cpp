// config.cpp
//
// Reading and writing config.ini with the Windows INI API. Layout of the file:
//
//   [general]   pollMs, imported, webUrl, device*, language
//   [profile0]  name, processes (separated by '|'), mode, brightness, speed,
//   ...         swatch, custom, default (RRGGBB), key.<Name> = RRGGBB
//   [profile3]
#include "config.h"

#include <windows.h>

#include <algorithm>
#include <cwchar>

#include "system.h"

namespace app {
namespace {

constexpr uint32_t kWhite = 0xFFFFFF;

// A profile with no games, white keys and the lighting the keyboard ships with.
Profile makeProfile(const std::wstring& name, int index) {
    Profile profile;
    profile.name = name;
    profile.index = index;
    profile.defaultColor = kWhite;
    profile.lighting.mode = 21;
    profile.lighting.brightness = 100;
    profile.lighting.speed = 0;
    profile.lighting.colorSwatch = 6;
    return profile;
}

std::wstring sectionName(int profileIndex) { return L"profile" + std::to_wstring(profileIndex); }

std::wstring readString(const std::wstring& section, const wchar_t* key, const wchar_t* fallback,
                        const std::wstring& path) {
    wchar_t buffer[4096];
    GetPrivateProfileStringW(section.c_str(), key, fallback, buffer, 4096, path.c_str());
    return buffer;
}

int readInt(const std::wstring& section, const wchar_t* key, int fallback, const std::wstring& path) {
    return static_cast<int>(GetPrivateProfileIntW(section.c_str(), key, fallback, path.c_str()));
}

void writeString(const std::wstring& section, const std::wstring& key, const std::wstring& value,
                 const std::wstring& path) {
    WritePrivateProfileStringW(section.c_str(), key.c_str(), value.c_str(), path.c_str());
}

// Formats a color as six upper-case hex digits.
std::wstring colorToHex(uint32_t color) {
    wchar_t text[16];
    swprintf(text, 16, L"%06X", static_cast<unsigned>(color & 0xFFFFFF));
    return text;
}

// Parses "RRGGBB" or "#RRGGBB"; returns `fallback` if the text is not a color.
uint32_t parseColor(const std::wstring& text, uint32_t fallback) {
    std::wstring digits = text;
    if (!digits.empty() && digits[0] == L'#') digits.erase(0, 1);
    if (digits.size() != 6) return fallback;
    wchar_t* end = nullptr;
    const unsigned long value = wcstoul(digits.c_str(), &end, 16);
    return (end && *end == L'\0') ? static_cast<uint32_t>(value) : fallback;
}

// Splits a '|'-separated list, trimming spaces, dropping empty items and
// lower-casing the rest.
std::vector<std::wstring> splitList(const std::wstring& text) {
    std::vector<std::wstring> items;
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find(L'|', start);
        if (end == std::wstring::npos) end = text.size();
        std::wstring item = text.substr(start, end - start);
        while (!item.empty() && item.front() == L' ') item.erase(0, 1);
        while (!item.empty() && item.back() == L' ') item.pop_back();
        if (!item.empty()) items.push_back(toLowerCase(item));
        start = end + 1;
    }
    return items;
}

// Creates an empty INI file that starts with a UTF-16 byte order mark. With the
// mark, Windows treats the file as Unicode, so non-ASCII names survive.
void ensureUnicodeFile(const std::wstring& path) {
    if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) return;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    const unsigned char byteOrderMark[2] = {0xFF, 0xFE};
    DWORD written = 0;
    WriteFile(file, byteOrderMark, 2, &written, nullptr);
    CloseHandle(file);
}

// Reads a 16-bit hexadecimal value from [general], e.g. "1CA6".
uint16_t readHex16(const wchar_t* key, uint16_t fallback, const std::wstring& path) {
    const std::wstring text = readString(L"general", key, L"", path);
    if (text.empty()) return fallback;
    wchar_t* end = nullptr;
    const unsigned long value = wcstoul(text.c_str(), &end, 16);
    return (end && *end == L'\0' && value <= 0xFFFF) ? static_cast<uint16_t>(value) : fallback;
}

std::wstring hex16(uint16_t value) {
    wchar_t text[8];
    swprintf(text, 8, L"%04X", static_cast<unsigned>(value));
    return text;
}

}  // namespace

bool isWebUrl(const std::wstring& url) {
    const std::wstring lower = toLowerCase(url);
    return lower.rfind(L"http://", 0) == 0 || lower.rfind(L"https://", 0) == 0;
}

glab::Rgb toRgb(uint32_t color) {
    return {static_cast<uint8_t>((color >> 16) & 0xFF), static_cast<uint8_t>((color >> 8) & 0xFF),
            static_cast<uint8_t>(color & 0xFF)};
}

Config defaultConfig() {
    // Generic: no games and no colors. The real values are read from the
    // keyboard the first time the application runs.
    Config config;
    config.profiles.push_back(makeProfile(tr(Text::kDefaultProfileDesktop), 0));
    for (int i = 1; i < kProfileCount; ++i) {
        config.profiles.push_back(makeProfile(format(tr(Text::kDefaultProfileName), {std::to_wstring(i + 1)}), i));
    }
    return config;
}

std::wstring configPath() {
    wchar_t appData[MAX_PATH];
    const DWORD length = GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
    std::wstring directory = length ? std::wstring(appData, length) : L".";
    directory += L"\\glab";
    CreateDirectoryW(directory.c_str(), nullptr);
    return directory + L"\\config.ini";
}

Config loadConfig() {
    const std::wstring path = configPath();
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        // First run: write the defaults. `imported` stays false so the real
        // profiles and lighting are read from the keyboard.
        Config config = defaultConfig();
        saveConfig(config);
        return config;
    }

    Config config = defaultConfig();  // anything missing from the file keeps its default

    // A file that already exists but has no `imported` entry was written by the
    // user, so it must not be overwritten by an import.
    config.imported = readInt(L"general", L"imported", 1, path) != 0;
    config.pollMs = std::clamp(readInt(L"general", L"pollMs", kDefaultPollMs, path), kMinPollMs, kMaxPollMs);
    const std::wstring url = readString(L"general", L"webUrl", kDefaultWebUrl, path);
    config.webUrl = isWebUrl(url) ? url : std::wstring(kDefaultWebUrl);
    config.language = languageFromCode(readString(L"general", L"language", L"auto", path));

    config.device.vendorId = readHex16(L"deviceVid", glab::kVendorId, path);
    config.device.productId = readHex16(L"devicePid", glab::kProductId, path);
    config.device.usagePage = readHex16(L"deviceUsagePage", glab::kUsagePage, path);
    const std::wstring deviceName = readString(L"general", L"deviceName", kDefaultDeviceName, path);
    config.deviceName = deviceName.empty() ? std::wstring(kDefaultDeviceName) : deviceName;

    for (int i = 0; i < kProfileCount; ++i) {
        Profile& profile = config.profiles[i];
        const std::wstring section = sectionName(i);
        if (readString(section, L"name", L"", path).empty()) continue;  // section missing

        profile.name = readString(section, L"name", profile.name.c_str(), path);
        profile.processes = splitList(readString(section, L"processes", L"", path));
        profile.lighting.mode = readInt(section, L"mode", 21, path);
        profile.lighting.brightness = readInt(section, L"brightness", 100, path);
        profile.lighting.speed = readInt(section, L"speed", 0, path);
        profile.lighting.colorSwatch = readInt(section, L"swatch", 6, path);
        profile.customColors = readInt(section, L"custom", 1, path) != 0;
        profile.defaultColor = parseColor(readString(section, L"default", L"", path), profile.defaultColor);

        // The per-key colors are the "key.<Name>=RRGGBB" lines of the section.
        profile.keyColors.clear();
        std::vector<wchar_t> buffer(32768);
        const DWORD size = GetPrivateProfileSectionW(section.c_str(), buffer.data(),
                                                     static_cast<DWORD>(buffer.size()), path.c_str());
        // The section comes back as consecutive zero-terminated strings.
        for (const wchar_t* line = buffer.data(); line < buffer.data() + size && *line; line += wcslen(line) + 1) {
            const std::wstring entry = line;
            if (entry.compare(0, 4, L"key.") != 0) continue;
            const size_t equals = entry.find(L'=');
            if (equals == std::wstring::npos) continue;
            const int slot = glab::keySlot(toUtf8(entry.substr(4, equals - 4)));
            if (slot < 0) continue;  // unknown key name: ignore it
            profile.keyColors[glab::keyName(slot)] = parseColor(entry.substr(equals + 1), profile.defaultColor);
        }
    }
    return config;
}

bool saveConfig(const Config& config) {
    const std::wstring path = configPath();
    ensureUnicodeFile(path);

    writeString(L"general", L"pollMs", std::to_wstring(config.pollMs), path);
    writeString(L"general", L"imported", config.imported ? L"1" : L"0", path);
    writeString(L"general", L"language", languageToCode(config.language), path);
    writeString(L"general", L"webUrl", config.webUrl, path);
    writeString(L"general", L"deviceName", config.deviceName, path);
    writeString(L"general", L"deviceVid", hex16(config.device.vendorId), path);
    writeString(L"general", L"devicePid", hex16(config.device.productId), path);
    writeString(L"general", L"deviceUsagePage", hex16(config.device.usagePage), path);

    for (int i = 0; i < kProfileCount && i < static_cast<int>(config.profiles.size()); ++i) {
        const Profile& profile = config.profiles[i];
        const std::wstring section = sectionName(i);
        // Passing a null key deletes the whole section, so removed keys vanish.
        WritePrivateProfileStringW(section.c_str(), nullptr, nullptr, path.c_str());

        std::wstring processes;
        for (const std::wstring& process : profile.processes) {
            if (!processes.empty()) processes += L"|";
            processes += process;
        }
        writeString(section, L"name", profile.name, path);
        writeString(section, L"processes", processes, path);
        writeString(section, L"mode", std::to_wstring(profile.lighting.mode), path);
        writeString(section, L"brightness", std::to_wstring(profile.lighting.brightness), path);
        writeString(section, L"speed", std::to_wstring(profile.lighting.speed), path);
        writeString(section, L"swatch", std::to_wstring(profile.lighting.colorSwatch), path);
        writeString(section, L"custom", profile.customColors ? L"1" : L"0", path);
        writeString(section, L"default", colorToHex(profile.defaultColor), path);
        for (const auto& key : profile.keyColors) {
            writeString(section, L"key." + toWide(key.first), colorToHex(key.second), path);
        }
    }
    return true;
}

}  // namespace app
