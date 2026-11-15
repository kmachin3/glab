// apply.cpp
#include "apply.h"

#include <windows.h>

#include "i18n.h"

namespace app {

std::wstring describeOpenStatus(glab::OpenStatus status) {
    switch (status) {
        case glab::OpenStatus::kNotFound:
            return tr(Text::kErrKeyboardNotFound);
        case glab::OpenStatus::kBusy:
            return tr(Text::kErrKeyboardBusy);
        case glab::OpenStatus::kOk:
            break;
    }
    return {};
}

bool applyProfile(const Profile& profile, const glab::DeviceId& device, std::wstring* error) {
    glab::Keyboard keyboard;
    const glab::OpenStatus status = keyboard.open(device);
    if (status != glab::OpenStatus::kOk) {
        *error = describeOpenStatus(status);
        return false;
    }

    if (!keyboard.switchProfile(profile.index)) {
        *error = tr(Text::kErrSwitchProfile);
        return false;
    }
    // The keyboard needs a moment to load the profile before accepting more commands.
    Sleep(300);

    if (profile.customColors) {
        glab::ColorTable table(toRgb(profile.defaultColor));
        for (const auto& key : profile.keyColors) table.set(key.first, toRgb(key.second));
        if (!keyboard.writeColors(table)) {
            *error = tr(Text::kErrSendColors);
            return false;
        }
    }

    // Lighting goes last: the keyboard re-applies its light mode when it receives
    // it, which also makes any color changes visible.
    if (!keyboard.setLighting(profile.lighting)) {
        *error = tr(Text::kErrSendLighting);
        return false;
    }
    return true;
}

}  // namespace app
