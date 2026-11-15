// glab_protocol.h
//
// Protocol of the G-Lab Keyz Elite 400 HE keyboard (USB 1CA6:3916).
//
// The keyboard exposes a vendor-defined HID interface (usage page 0xFFB0) that
// the manufacturer's web configuration tool talks to. The commands below were
// reverse engineered by watching that traffic; they are NOT documented by the
// manufacturer. See PROTOCOL.md for the full write-up and how reliable each
// command is.
//
// This header is pure C++17 and depends only on hidapi, so it can be reused on
// any operating system that hidapi supports.
#pragma once

#include <hidapi.h>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace glab {

// USB identifiers of the reference keyboard and its configuration interface.
constexpr uint16_t kVendorId = 0x1CA6;
constexpr uint16_t kProductId = 0x3916;
constexpr uint16_t kUsagePage = 0xFFB0;

// Identifies the HID interface that carries the configuration protocol.
// Defaults to the reference keyboard.
struct DeviceId {
    uint16_t vendorId = kVendorId;
    uint16_t productId = kProductId;
    uint16_t usagePage = kUsagePage;

    bool operator==(const DeviceId& other) const {
        return vendorId == other.vendorId && productId == other.productId && usagePage == other.usagePage;
    }
};

// A HID interface found on the system, with human-readable names.
struct DeviceInfo {
    DeviceId id;
    std::wstring manufacturer;
    std::wstring product;
};

// Result of Keyboard::open().
enum class OpenStatus {
    kOk,
    kNotFound,  // no device with the requested identifiers is connected
    kBusy,      // found, but it cannot be opened (another program has it open)
};

// Result of probeDevice().
enum class ProbeResult {
    kCompatible,  // the device answered like the reference keyboard
    kNotFound,
    kBusy,
    kNoResponse,  // it opened, but did not answer the way the reference keyboard does
};

// Lists HID interfaces that could carry the configuration protocol.
//  - anyDevice == false: only vendor-defined interfaces (usage page 0xFF00 or
//    higher, where configuration normally lives) of devices that also expose
//    a keyboard interface.
//  - anyDevice == true: every interface of every HID device.
std::vector<DeviceInfo> listCandidateDevices(bool anyDevice);

// Opens the device and sends a single read request (the lighting read,
// 05 01 00 00). Returns kCompatible if the answer has the expected header.
//
// Caution: a device that speaks a different protocol might interpret that
// packet as one of its own commands. Nothing can guarantee it will be ignored.
ProbeResult probeDevice(const DeviceId& id);

// The keys are stored in a matrix of 6 rows x 21 columns. A key's position in
// the color table ("slot") is row * 21 + column.
constexpr int kMatrixColumns = 21;
constexpr int kMatrixSlots = 6 * kMatrixColumns;
// The color table is sent in 9 packets of 15 slots each. Slots after the matrix
// are padding.
constexpr int kTableSlots = 135;
constexpr int kSlotsPerPacket = 15;

struct Rgb {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
};

// The lighting settings that apply to the whole keyboard.
struct Lighting {
    int mode = 21;        // light effect, 1-21 (21 = per-key custom colors)
    int brightness = 100; // 0-100; global, there is no per-key brightness
    int speed = 0;        // 0-100
    int colorSwatch = 0;  // 0-7, the color swatch selected for the effect
};

// Returns a key's slot, or -1 if the name is unknown. Case-insensitive.
// Names: "Q", "Space", "F5", "Num0", "LShift", ... (see glab_protocol.cpp).
int keySlot(const std::string& name);

// Returns the canonical name of the key at a slot, or an empty string.
std::string keyName(int slot);

// The per-key color table as the keyboard stores it: 4 bytes per slot,
// blue, green, red and a flag (0xFF = the key has its own color).
class ColorTable {
public:
    using Slot = std::array<uint8_t, 4>;

    // Gives every key the same color; positions without a key stay unset.
    explicit ColorTable(Rgb defaultColor);

    // Sets one key's color. Returns false if the key name is unknown.
    bool set(const std::string& keyName, Rgb color);

    const std::array<Slot, kTableSlots>& data() const { return slots_; }

    // Builds a table from raw slots, exactly as the keyboard returned them.
    static ColorTable fromRaw(const std::array<Slot, kTableSlots>& slots);

private:
    std::array<Slot, kTableSlots> slots_;
};

// A connection to the keyboard's configuration interface. The keyboard accepts
// only one connection at a time, so open it, do the work, and close it.
class Keyboard {
public:
    Keyboard() = default;
    ~Keyboard();
    Keyboard(const Keyboard&) = delete;
    Keyboard& operator=(const Keyboard&) = delete;

    OpenStatus open(const DeviceId& id = DeviceId());
    void close();
    bool isOpen() const { return device_ != nullptr; }

    // Switches the keyboard to one of its stored profiles (0-3).
    bool switchProfile(int index);

    // Writes the global lighting settings.
    bool setLighting(const Lighting& lighting);

    // Reads the global lighting settings; empty if the keyboard did not answer
    // like the reference keyboard.
    std::optional<Lighting> readLighting();

    // Writes / reads the per-key color table (9 packets each).
    bool writeColors(const ColorTable& table);
    std::optional<ColorTable> readColors();

    // Reads the name the keyboard stores for a profile (0-3), as UTF-8.
    std::optional<std::string> readProfileName(int index);

private:
    // Sends one 64-byte packet and waits for the keyboard's reply.
    // Returns -1 if the write failed, otherwise the number of bytes read
    // (0 if no reply arrived in time). The reply is copied to reply64 if given.
    int exchange(const std::array<uint8_t, 64>& packet, int timeoutMs, uint8_t* reply64 = nullptr);

    hid_device* device_ = nullptr;
};

}  // namespace glab
