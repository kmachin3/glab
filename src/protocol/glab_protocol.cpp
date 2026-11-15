// glab_protocol.cpp
//
// Implementation of the keyboard protocol described in glab_protocol.h.
// Every packet is 64 bytes and uses HID report id 0 (no report id on the wire).
#include "glab_protocol.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstring>
#include <map>
#include <set>
#include <thread>

namespace glab {
namespace {

constexpr size_t kPacketSize = 64;
constexpr int kProfileCount = 4;
constexpr int kMaxMode = 21;

// Lower-cases an ASCII string (key names are plain ASCII).
std::string toLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

// Canonical (original case) name of each slot, filled in by keyMap().
std::map<int, std::string>& slotNames() {
    static std::map<int, std::string> names;
    return names;
}

// Maps lower-case key names to slots. The row/column of every key comes from the
// layout used by the manufacturer's configuration tool. Built once, on first use.
const std::map<std::string, int>& keyMap() {
    static const std::map<std::string, int> keys = [] {
        std::map<std::string, int> map;

        auto add = [&map](const std::string& name, int row, int column) {
            const int slot = row * kMatrixColumns + column;
            map[toLower(name)] = slot;
            slotNames()[slot] = name;
        };
        // Adds a run of keys that sit in consecutive columns, starting at column 0.
        auto addRow = [&add](int row, const std::vector<std::string>& names) {
            for (size_t column = 0; column < names.size(); ++column) {
                add(names[column], row, static_cast<int>(column));
            }
        };

        // Row 0: function row (column 1 is an empty gap).
        add("Esc", 0, 0);
        for (int n = 1; n <= 12; ++n) add("F" + std::to_string(n), 0, n + 1);
        add("Delete", 0, 17);
        add("Insert", 0, 18);
        add("End", 0, 19);

        // Row 1: number row, plus the top row of the numeric keypad.
        addRow(1, {"Grave", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "Minus", "Equal", "Backspace"});
        add("NumLock", 1, 17);
        add("NumDiv", 1, 18);
        add("NumMul", 1, 19);
        add("NumSub", 1, 20);

        // Row 2: QWERTY row.
        addRow(2, {"Tab", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "LBracket", "RBracket", "Enter"});
        add("Num7", 2, 17);
        add("Num8", 2, 18);
        add("Num9", 2, 19);
        add("NumAdd", 2, 20);

        // Row 3: home row.
        addRow(3, {"Caps", "A", "S", "D", "F", "G", "H", "J", "K", "L", "Semicolon", "Quote"});
        add("Backslash", 3, 13);
        add("Num4", 3, 17);
        add("Num5", 3, 18);
        add("Num6", 3, 19);

        // Row 4: bottom letter row. "Nubs" is the extra key of ISO layouts.
        addRow(4, {"LShift", "Nubs", "Z", "X", "C", "V", "B", "N", "M", "Comma", "Period", "Slash"});
        add("RShift", 4, 13);
        add("Up", 4, 15);
        add("Num1", 4, 17);
        add("Num2", 4, 18);
        add("Num3", 4, 19);
        add("NumEnter", 4, 20);

        // Row 5: modifiers, space bar, arrows and the bottom of the keypad.
        add("LCtrl", 5, 0);
        add("LGui", 5, 1);
        add("LAlt", 5, 2);
        add("Space", 5, 6);
        add("RAlt", 5, 11);
        add("Fn", 5, 12);
        add("RCtrl", 5, 13);
        add("Left", 5, 14);
        add("Down", 5, 15);
        add("Right", 5, 16);
        add("Num0", 5, 17);
        add("NumDot", 5, 19);
        return map;
    }();
    return keys;
}

// Converts a color to the keyboard's slot format: blue, green, red, flag.
ColorTable::Slot toSlot(Rgb color) {
    return {color.b, color.g, color.r, 0xFF};
}

// Builds a packet whose first bytes are `header`; the rest is zero.
std::array<uint8_t, kPacketSize> makePacket(std::initializer_list<uint8_t> header) {
    std::array<uint8_t, kPacketSize> packet{};
    std::copy(header.begin(), header.end(), packet.begin());
    return packet;
}

}  // namespace

int keySlot(const std::string& name) {
    const auto it = keyMap().find(toLower(name));
    return it == keyMap().end() ? -1 : it->second;
}

std::string keyName(int slot) {
    keyMap();  // make sure slotNames() has been filled in
    const auto it = slotNames().find(slot);
    return it == slotNames().end() ? std::string() : it->second;
}

ColorTable::ColorTable(Rgb defaultColor) {
    for (int i = 0; i < kTableSlots; ++i) {
        // Past the matrix the keyboard reports padding (ff ff ff ff); positions
        // inside the matrix that have no physical key stay zero.
        slots_[i] = i >= kMatrixSlots ? Slot{0xFF, 0xFF, 0xFF, 0xFF} : Slot{0, 0, 0, 0};
    }
    for (const auto& entry : keyMap()) slots_[entry.second] = toSlot(defaultColor);
}

ColorTable ColorTable::fromRaw(const std::array<Slot, kTableSlots>& slots) {
    ColorTable table(Rgb{});
    table.slots_ = slots;
    return table;
}

bool ColorTable::set(const std::string& keyName, Rgb color) {
    const int slot = keySlot(keyName);
    if (slot < 0) return false;
    slots_[slot] = toSlot(color);
    return true;
}

Keyboard::~Keyboard() { close(); }

OpenStatus Keyboard::open(const DeviceId& id) {
    close();

    // A single USB device exposes several HID interfaces; pick the one whose
    // usage page matches (the configuration interface).
    hid_device_info* list = hid_enumerate(id.vendorId, id.productId);
    std::string path;
    for (hid_device_info* info = list; info != nullptr; info = info->next) {
        if (info->usage_page == id.usagePage) {
            path = info->path;
            break;
        }
    }
    hid_free_enumeration(list);

    if (path.empty()) return OpenStatus::kNotFound;
    device_ = hid_open_path(path.c_str());
    return device_ ? OpenStatus::kOk : OpenStatus::kBusy;
}

void Keyboard::close() {
    if (device_) {
        hid_close(device_);
        device_ = nullptr;
    }
}

int Keyboard::exchange(const std::array<uint8_t, kPacketSize>& packet, int timeoutMs, uint8_t* reply64) {
    if (!device_) return -1;

    // hidapi expects the report id as the first byte; this device uses id 0.
    uint8_t outgoing[kPacketSize + 1] = {0};
    std::memcpy(outgoing + 1, packet.data(), packet.size());
    if (hid_write(device_, outgoing, sizeof(outgoing)) < 0) return -1;

    // The keyboard answers every packet with a packet that echoes the request
    // header followed by the data. Reading it also keeps the input queue empty.
    uint8_t incoming[kPacketSize] = {0};
    const int bytesRead = hid_read_timeout(device_, incoming, sizeof(incoming), timeoutMs);
    if (bytesRead > 0 && reply64) std::memcpy(reply64, incoming, static_cast<size_t>(bytesRead));
    return bytesRead < 0 ? 0 : bytesRead;
}

bool Keyboard::switchProfile(int index) {
    if (index < 0 || index >= kProfileCount) return false;
    // 02 03 02 NN: select profile NN.
    return exchange(makePacket({0x02, 0x03, 0x02, static_cast<uint8_t>(index)}), 50) >= 0;
}

bool Keyboard::setLighting(const Lighting& lighting) {
    if (lighting.mode < 1 || lighting.mode > kMaxMode || lighting.brightness < 0 || lighting.brightness > 100 ||
        lighting.speed < 0 || lighting.speed > 100 || lighting.colorSwatch < 0 || lighting.colorSwatch > 7) {
        return false;
    }
    // 05 02 00 00 01 MM BB SS 00 CC: mode (zero based), brightness, speed, swatch.
    std::array<uint8_t, kPacketSize> packet = makePacket({0x05, 0x02});
    packet[4] = 0x01;
    packet[5] = static_cast<uint8_t>(lighting.mode - 1);
    packet[6] = static_cast<uint8_t>(lighting.brightness);
    packet[7] = static_cast<uint8_t>(lighting.speed);
    packet[9] = static_cast<uint8_t>(lighting.colorSwatch);
    return exchange(packet, 50) >= 0;
}

std::optional<Lighting> Keyboard::readLighting() {
    // 05 01 00 00: the reply repeats the layout of the write above.
    uint8_t reply[kPacketSize] = {0};
    const int bytesRead = exchange(makePacket({0x05, 0x01}), 300, reply);
    if (bytesRead < 10 || reply[0] != 0x05 || reply[1] != 0x01 || reply[2] != 0x00 || reply[3] != 0x00) {
        return std::nullopt;
    }
    Lighting lighting;
    lighting.mode = reply[5] + 1;
    lighting.brightness = reply[6];
    lighting.speed = reply[7];
    lighting.colorSwatch = reply[9];
    return lighting;
}

std::optional<std::string> Keyboard::readProfileName(int index) {
    if (index < 0 || index >= kProfileCount) return std::nullopt;
    // 02 03 03 NN: the reply carries the profile name from byte 4 on,
    // as zero-terminated UTF-8.
    uint8_t reply[kPacketSize] = {0};
    const int bytesRead = exchange(makePacket({0x02, 0x03, 0x03, static_cast<uint8_t>(index)}), 300, reply);
    if (bytesRead < 5 || reply[0] != 0x02 || reply[1] != 0x03 || reply[2] != 0x03 || reply[3] != index) {
        return std::nullopt;
    }
    std::string name;
    for (size_t i = 4; i < kPacketSize && reply[i] != 0; ++i) name += static_cast<char>(reply[i]);
    return name;
}

std::optional<ColorTable> Keyboard::readColors() {
    std::array<ColorTable::Slot, kTableSlots> slots{};
    for (int packetIndex = 0; packetIndex < kTableSlots / kSlotsPerPacket; ++packetIndex) {
        // 05 03 00 NN: read packet NN of the table (15 slots, 4 bytes each).
        uint8_t reply[kPacketSize] = {0};
        const int bytesRead =
            exchange(makePacket({0x05, 0x03, 0x00, static_cast<uint8_t>(packetIndex)}), 300, reply);
        if (bytesRead < 60 || reply[0] != 0x05 || reply[1] != 0x03 || reply[3] != packetIndex) {
            return std::nullopt;
        }
        for (int s = 0; s < kSlotsPerPacket; ++s) {
            std::memcpy(slots[packetIndex * kSlotsPerPacket + s].data(), reply + 4 + s * 4, 4);
        }
    }
    return ColorTable::fromRaw(slots);
}

bool Keyboard::writeColors(const ColorTable& table) {
    for (int packetIndex = 0; packetIndex < kTableSlots / kSlotsPerPacket; ++packetIndex) {
        // 05 04 00 NN: write packet NN of the table.
        std::array<uint8_t, kPacketSize> packet = makePacket({0x05, 0x04, 0x00, static_cast<uint8_t>(packetIndex)});
        for (int s = 0; s < kSlotsPerPacket; ++s) {
            const ColorTable::Slot& slot = table.data()[packetIndex * kSlotsPerPacket + s];
            std::memcpy(packet.data() + 4 + s * 4, slot.data(), 4);
        }
        if (exchange(packet, 50) < 0) return false;
        // A short pause between packets, as the manufacturer's tool does.
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }
    return true;
}

std::vector<DeviceInfo> listCandidateDevices(bool anyDevice) {
    // Everything we learn about one USB device (several interfaces share a
    // vendor/product id).
    struct DeviceGroup {
        bool hasKeyboardInterface = false;
        std::wstring manufacturer;
        std::wstring product;
        std::set<uint16_t> vendorPages;  // usage pages 0xFF00 and above
        std::set<uint16_t> allPages;
    };
    std::map<std::pair<uint16_t, uint16_t>, DeviceGroup> groups;

    hid_device_info* list = hid_enumerate(0, 0);  // 0, 0 = every HID device
    for (hid_device_info* info = list; info != nullptr; info = info->next) {
        DeviceGroup& group = groups[{info->vendor_id, info->product_id}];
        // Usage page 1 (generic desktop), usage 6 = keyboard.
        if (info->usage_page == 0x01 && info->usage == 0x06) group.hasKeyboardInterface = true;
        if (info->usage_page >= 0xFF00) group.vendorPages.insert(info->usage_page);
        group.allPages.insert(info->usage_page);
        if (group.manufacturer.empty() && info->manufacturer_string) group.manufacturer = info->manufacturer_string;
        if (group.product.empty() && info->product_string) group.product = info->product_string;
    }
    hid_free_enumeration(list);

    std::vector<DeviceInfo> result;
    for (const auto& entry : groups) {
        const DeviceGroup& group = entry.second;
        if (!anyDevice && !group.hasKeyboardInterface) continue;
        const std::set<uint16_t>& pages = anyDevice ? group.allPages : group.vendorPages;
        for (uint16_t page : pages) {
            DeviceInfo device;
            device.id = {entry.first.first, entry.first.second, page};
            device.manufacturer = group.manufacturer;
            device.product = group.product;
            result.push_back(device);
        }
    }
    return result;
}

ProbeResult probeDevice(const DeviceId& id) {
    Keyboard keyboard;
    switch (keyboard.open(id)) {
        case OpenStatus::kNotFound:
            return ProbeResult::kNotFound;
        case OpenStatus::kBusy:
            return ProbeResult::kBusy;
        case OpenStatus::kOk:
            break;
    }
    return keyboard.readLighting() ? ProbeResult::kCompatible : ProbeResult::kNoResponse;
}

}  // namespace glab
