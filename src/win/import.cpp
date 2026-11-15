// import.cpp
#include "import.h"

#include <map>

#include "apply.h"
#include "glab_layout.h"
#include "system.h"

namespace app {

bool readProfileNames(const glab::DeviceId& device, std::vector<std::wstring>* names) {
    glab::Keyboard keyboard;
    if (keyboard.open(device) != glab::OpenStatus::kOk) return false;

    bool anyRead = false;
    names->clear();
    for (int i = 0; i < kProfileCount; ++i) {
        const auto name = keyboard.readProfileName(i);
        names->push_back(name ? toWide(*name) : std::wstring());
        anyRead = anyRead || (name && !name->empty());
    }
    return anyRead;
}

bool readLightingInto(Profile& profile, const glab::DeviceId& device, std::wstring* error) {
    glab::Keyboard keyboard;
    const glab::OpenStatus status = keyboard.open(device);
    if (status != glab::OpenStatus::kOk) {
        *error = describeOpenStatus(status);
        return false;
    }

    const auto lighting = keyboard.readLighting();
    const auto table = keyboard.readColors();
    if (!lighting || !table) {
        *error = tr(Text::kErrReadLighting);
        return false;
    }

    // Collect every key's color and whether the keyboard has painted it.
    struct KeyColor {
        std::string name;
        bool painted;
        uint32_t rgb;
    };
    std::vector<KeyColor> keys;
    std::map<uint32_t, int> colorCounts;  // how many painted keys use each color
    for (const glab::KeyBox& box : glab::keyboardLayout()) {
        const glab::ColorTable::Slot& slot = table->data()[box.slot];  // blue, green, red, flag
        KeyColor key;
        key.name = glab::keyName(box.slot);
        key.painted = slot[3] == 0xFF;
        key.rgb = (static_cast<uint32_t>(slot[2]) << 16) | (static_cast<uint32_t>(slot[1]) << 8) | slot[0];
        if (key.painted) ++colorCounts[key.rgb];
        keys.push_back(key);
    }

    profile.lighting = *lighting;
    profile.keyColors.clear();

    if (colorCounts.empty()) {
        // Nothing is painted (a light effect is probably active): leave the
        // keyboard's per-key colors alone.
        profile.customColors = false;
        return true;
    }

    // The base color is the most common color; everything else is an exception.
    uint32_t baseColor = 0xFFFFFF;
    int mostCommonCount = 0;
    for (const auto& entry : colorCounts) {
        if (entry.second > mostCommonCount) {
            mostCommonCount = entry.second;
            baseColor = entry.first;
        }
    }
    profile.customColors = true;
    profile.defaultColor = baseColor;
    for (const KeyColor& key : keys) {
        const uint32_t color = key.painted ? key.rgb : 0x000000;  // unpainted keys are dark
        if (color != baseColor) profile.keyColors[key.name] = color;
    }
    return true;
}

}  // namespace app
