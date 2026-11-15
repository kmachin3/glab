#!/usr/bin/env python3
"""Command-line tool for the G-Lab Keyz Elite 400 HE.

A small, portable implementation of the keyboard protocol (see PROTOCOL.md),
useful to experiment with the keyboard on systems where the Windows tray
application is not available, and as a readable reference for the protocol.

Requirements:  pip install hidapi

Close the manufacturer's web configuration page first: the keyboard accepts
only one connection at a time.

Examples:
    python glab.py state                       # print the lighting settings
    python glab.py names                       # print the four profile names
    python glab.py profile 1                   # switch to profile 1 (0-3)
    python glab.py lighting --brightness 50    # change one lighting setting
    python glab.py apply gaming                # profile + colors from the config file
    python glab.py --dry-run apply gaming      # show the packets without sending them
"""
import argparse
import json
import sys
import time
from pathlib import Path

import hid  # the "hidapi" package

# USB identifiers of the keyboard and of its configuration interface.
VENDOR_ID = 0x1CA6
PRODUCT_ID = 0x3916
USAGE_PAGE = 0xFFB0

PACKET_SIZE = 64
PROFILE_COUNT = 4

# The per-key color table is a matrix of 6 rows x 21 columns; a key's position
# ("slot") is row * 21 + column. The table is sent as 9 packets of 15 slots.
MATRIX_COLUMNS = 21
TABLE_SLOTS = 135
SLOTS_PER_PACKET = 15
MATRIX_SLOTS = 6 * MATRIX_COLUMNS

DEFAULT_CONFIG = Path(__file__).with_name("profiles.example.json")


def build_key_slots():
    """Returns a dict that maps lower-case key names to their slot."""
    keys = {"Esc": (0, 0), "Delete": (0, 17), "Insert": (0, 18), "End": (0, 19)}
    for number in range(1, 13):
        keys[f"F{number}"] = (0, number + 1)

    # Rows that sit in consecutive columns starting at column 0.
    rows = {
        1: ["Grave", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "Minus", "Equal", "Backspace"],
        2: ["Tab", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "LBracket", "RBracket", "Enter"],
        3: ["Caps", "A", "S", "D", "F", "G", "H", "J", "K", "L", "Semicolon", "Quote"],
        4: ["LShift", "Nubs", "Z", "X", "C", "V", "B", "N", "M", "Comma", "Period", "Slash"],
    }
    for row, names in rows.items():
        keys.update({name: (row, column) for column, name in enumerate(names)})

    # Keys that do not follow the pattern above.
    keys.update({
        "NumLock": (1, 17), "NumDiv": (1, 18), "NumMul": (1, 19), "NumSub": (1, 20),
        "Num7": (2, 17), "Num8": (2, 18), "Num9": (2, 19), "NumAdd": (2, 20),
        "Backslash": (3, 13), "Num4": (3, 17), "Num5": (3, 18), "Num6": (3, 19),
        "RShift": (4, 13), "Up": (4, 15), "Num1": (4, 17), "Num2": (4, 18), "Num3": (4, 19),
        "NumEnter": (4, 20),
        "LCtrl": (5, 0), "LGui": (5, 1), "LAlt": (5, 2), "Space": (5, 6), "RAlt": (5, 11),
        "Fn": (5, 12), "RCtrl": (5, 13), "Left": (5, 14), "Down": (5, 15), "Right": (5, 16),
        "Num0": (5, 17), "NumDot": (5, 19),
    })
    return {name.lower(): row * MATRIX_COLUMNS + column for name, (row, column) in keys.items()}


KEY_SLOTS = build_key_slots()


def make_packet(*header):
    """Builds a 64-byte packet that starts with `header` and is padded with zeros."""
    return bytes(header) + bytes(PACKET_SIZE - len(header))


def open_device():
    """Opens the keyboard's configuration interface or exits with a message."""
    for info in hid.enumerate(VENDOR_ID, PRODUCT_ID):
        if info["usage_page"] == USAGE_PAGE:
            device = hid.device()
            device.open_path(info["path"])
            return device
    sys.exit("Keyboard not found (1ca6:3916, interface 0xFFB0). Is it connected, "
             "and is the web configuration page closed?")


def send(device, packet, dry_run, wait_for_reply=False, quiet=False):
    """Sends a packet and returns the keyboard's reply (or None).

    Every packet is answered with a packet that echoes the request header.
    """
    if not quiet:
        print(" ".join(f"{byte:02x}" for byte in packet[:12]), "...")
    if dry_run:
        return None
    # The first byte of the buffer is the HID report id, which is 0 here.
    device.write(b"\x00" + packet)
    reply = device.read(PACKET_SIZE, 300 if wait_for_reply else 50)
    return bytes(reply) if reply else None


def read_lighting(device, dry_run):
    """Returns the lighting settings as a dict, or None if the keyboard did not answer."""
    reply = send(device, make_packet(0x05, 0x01, 0x00, 0x00), dry_run, wait_for_reply=True)
    if not reply or reply[:4] != bytes([0x05, 0x01, 0x00, 0x00]):
        # In dry-run mode there is no reply; use plausible defaults to show the packets.
        return {"mode": 21, "brightness": 100, "speed": 0, "swatch": 6} if dry_run else None
    return {"mode": reply[5] + 1, "brightness": reply[6], "speed": reply[7], "swatch": reply[9]}


def send_lighting(device, mode, brightness, speed, swatch, dry_run):
    """Writes the global lighting settings."""
    if not (1 <= mode <= 21 and 0 <= brightness <= 100 and 0 <= speed <= 100 and 0 <= swatch <= 7):
        sys.exit("Value out of range (mode 1-21, brightness 0-100, speed 0-100, swatch 0-7)")
    packet = make_packet(0x05, 0x02, 0x00, 0x00, 0x01, mode - 1, brightness, speed, 0x00, swatch)
    send(device, packet, dry_run)


def parse_color(text):
    """Converts "#rrggbb" to the keyboard's slot bytes: blue, green, red, flag."""
    text = text.lstrip("#")
    if len(text) != 6:
        sys.exit(f"Invalid color {text!r} (use #rrggbb)")
    red, green, blue = (int(text[i:i + 2], 16) for i in (0, 2, 4))
    return bytes([blue, green, red, 0xFF])


def build_color_table(default_color, groups):
    """Builds the 135 four-byte slots of the per-key color table.

    `groups` maps a color to the list of key names that use it; every other key
    gets `default_color`.
    """
    slots = [bytes(4)] * TABLE_SLOTS                       # no key, no color
    for slot in range(MATRIX_SLOTS, TABLE_SLOTS):
        slots[slot] = bytes([0xFF] * 4)                    # padding after the matrix
    for slot in KEY_SLOTS.values():
        slots[slot] = parse_color(default_color)
    for color, names in groups.items():
        for name in names:
            slot = KEY_SLOTS.get(name.lower())
            if slot is None:
                sys.exit(f"Unknown key in the configuration: {name!r}")
            slots[slot] = parse_color(color)
    return slots


def send_color_table(device, slots, dry_run):
    """Sends the color table as 9 packets of 15 slots."""
    for packet_index in range(TABLE_SLOTS // SLOTS_PER_PACKET):
        first = packet_index * SLOTS_PER_PACKET
        body = b"".join(slots[first:first + SLOTS_PER_PACKET])
        packet = make_packet(0x05, 0x04, 0x00, packet_index)[:4] + body
        send(device, packet, dry_run, quiet=dry_run and packet_index > 0)
        if not dry_run:
            time.sleep(0.03)


def command_state(device, args):
    print("lighting:", read_lighting(device, args.dry_run))


def command_names(device, args):
    for index in range(PROFILE_COUNT):
        reply = send(device, make_packet(0x02, 0x03, 0x03, index), args.dry_run, wait_for_reply=True, quiet=True)
        # The name is zero-terminated UTF-8, starting at byte 4 of the reply.
        name = reply[4:].split(b"\0")[0].decode("utf-8", "replace") if reply else "(no reply)"
        print(f"profile {index}: {name}")


def command_profile(device, args):
    if not 0 <= args.index < PROFILE_COUNT:
        sys.exit(f"The profile must be between 0 and {PROFILE_COUNT - 1}")
    send(device, make_packet(0x02, 0x03, 0x02, args.index), args.dry_run)


def command_lighting(device, args):
    current = read_lighting(device, args.dry_run)
    if current is None:
        sys.exit("Could not read the current lighting; nothing was sent.")
    # Settings that were not given keep their current value.
    send_lighting(
        device,
        args.mode if args.mode is not None else current["mode"],
        args.brightness if args.brightness is not None else current["brightness"],
        args.speed if args.speed is not None else current["speed"],
        args.swatch if args.swatch is not None else current["swatch"],
        args.dry_run)


def command_apply(device, args):
    config = json.loads(Path(args.config).read_text(encoding="utf-8"))
    if args.name not in config or args.name.startswith("_"):
        available = [name for name in config if not name.startswith("_")]  # "_comment" is not a profile
        sys.exit(f"Profile {args.name!r} is not in {args.config} (available: {', '.join(available)})")
    profile = config[args.name]

    send(device, make_packet(0x02, 0x03, 0x02, profile["profile"]), args.dry_run)
    if not args.dry_run:
        time.sleep(0.3)  # the keyboard needs a moment to load the profile
    send_color_table(device, build_color_table(profile["default"], profile.get("keys", {})), args.dry_run)
    send_lighting(device, profile["mode"], profile["brightness"], profile["speed"], profile["swatch"], args.dry_run)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--dry-run", action="store_true", help="print the packets without sending them")
    commands = parser.add_subparsers(dest="command", required=True)

    commands.add_parser("state", help="print the lighting settings")
    commands.add_parser("names", help="print the profile names")

    profile_parser = commands.add_parser("profile", help="switch the keyboard profile")
    profile_parser.add_argument("index", type=int, help="0-3")

    lighting_parser = commands.add_parser("lighting", help="change the lighting settings")
    lighting_parser.add_argument("--mode", type=int, help="1-21")
    lighting_parser.add_argument("--brightness", type=int, help="0-100")
    lighting_parser.add_argument("--speed", type=int, help="0-100")
    lighting_parser.add_argument("--swatch", type=int, help="0-7")

    apply_parser = commands.add_parser("apply", help="apply a profile from the configuration file")
    apply_parser.add_argument("name", help="profile name in the configuration file")
    apply_parser.add_argument("--config", default=str(DEFAULT_CONFIG), help="configuration file (JSON)")

    args = parser.parse_args()
    handlers = {"state": command_state, "names": command_names, "profile": command_profile,
                "lighting": command_lighting, "apply": command_apply}

    device = None if args.dry_run else open_device()
    try:
        handlers[args.command](device, args)
    finally:
        if device:
            device.close()


if __name__ == "__main__":
    main()
