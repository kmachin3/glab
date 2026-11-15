// config.h
//
// The application's settings: profiles, the games that activate them, the
// lighting of each one, and a few general options. They are stored in
// %APPDATA%\glab\config.ini, a standard Windows INI file.
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "glab_protocol.h"
#include "i18n.h"

namespace app {

// One keyboard profile as glab manages it.
struct Profile {
    std::wstring name;                       // display name (not stored in the keyboard)
    int index = 0;                           // which of the keyboard's profiles to select (0-3)
    std::vector<std::wstring> processes;     // executables that activate it, lower case
    glab::Lighting lighting;                 // global lighting settings applied with the profile

    // When false, glab leaves the keyboard's per-key colors alone and only
    // applies `lighting`. Used for profiles that rely on a light effect.
    bool customColors = true;

    // Colors are 0xRRGGBB. Every key gets `defaultColor` unless it appears in
    // `keyColors`, which holds only the exceptions.
    uint32_t defaultColor = 0xFFFFFF;
    std::map<std::string, uint32_t> keyColors;  // key name -> color

    // Profile 0 is the "idle" profile, applied when no game is running.
    bool isIdle() const { return index == 0; }
};

constexpr int kProfileCount = 4;
constexpr int kDefaultPollMs = 3000;  // how often running programs are checked
constexpr int kMinPollMs = 250;
constexpr int kMaxPollMs = 60000;
constexpr const wchar_t* kDefaultWebUrl = L"https://elite-he.i-game.tech.xsyd.top/device";
constexpr const wchar_t* kDefaultDeviceName = L"G-Lab Keyz Elite 400 HE";

struct Config {
    std::vector<Profile> profiles;  // always kProfileCount, in the keyboard's order
    int pollMs = kDefaultPollMs;
    std::wstring webUrl = kDefaultWebUrl;  // the keyboard's web configuration page
    glab::DeviceId device;                 // which keyboard to control
    std::wstring deviceName = kDefaultDeviceName;
    Language language = Language::kAuto;

    // False until the profiles and lighting have been read from the keyboard
    // (or the user has saved a configuration of their own). While it is false
    // no profile is applied, so the user's current lighting is never overwritten.
    bool imported = false;
};

// Returns true if the text is an http:// or https:// address.
bool isWebUrl(const std::wstring& url);

// Settings with generic profiles (no games, no colors).
Config defaultConfig();

// Full path of config.ini.
std::wstring configPath();

// Loads config.ini. If it does not exist, creates one with defaultConfig().
Config loadConfig();
bool saveConfig(const Config& config);

// Converts 0xRRGGBB to the protocol's color type.
glab::Rgb toRgb(uint32_t color);

}  // namespace app
