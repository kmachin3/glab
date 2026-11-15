// import.h
//
// Reading the lighting and the profile names stored in the keyboard.
#pragma once

#include <string>
#include <vector>

#include "config.h"

namespace app {

// Reads the keyboard's lighting settings and per-key colors and copies them to
// `profile` (mode, brightness, speed, base color and per-key exceptions). The
// profile's name, index and games are left alone.
//
// The base color is the most common color among the keys that have their own
// color; keys with a different color become exceptions, and keys the keyboard
// has not painted become black. If no key is painted (for example while a light
// effect is active) the profile ends up with per-key colors turned off.
bool readLightingInto(Profile& profile, const glab::DeviceId& device, std::wstring* error);

// Reads the names of the keyboard's four profiles. Returns false if none could
// be read; profiles without a name come back as empty strings.
bool readProfileNames(const glab::DeviceId& device, std::vector<std::wstring>* names);

}  // namespace app
