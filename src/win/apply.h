// apply.h
//
// Applying a glab profile to the keyboard.
#pragma once

#include <string>

#include "config.h"

namespace app {

// Returns the localized message that describes why a keyboard could not be opened.
std::wstring describeOpenStatus(glab::OpenStatus status);

// Switches the keyboard to the profile's slot, then applies its per-key colors
// (if the profile uses them) and its lighting settings. The keyboard is opened
// only for the duration of the call, so the manufacturer's web page stays usable
// the rest of the time. On failure, `error` receives a localized message.
bool applyProfile(const Profile& profile, const glab::DeviceId& device, std::wstring* error);

}  // namespace app
