# G-Lab Keyz Elite 400 HE — configuration protocol

Reverse-engineering notes. **This is not manufacturer documentation.** Everything
here was learned by watching the HID traffic that the keyboard's web
configuration page sends, and by then trying the commands directly. Each item
says how much confidence it deserves:

- **Verified** — tried against the real keyboard with the result checked.
- **Observed** — seen in the web page's traffic, not reproduced on its own.
- **Deduced** — inferred, not checked.

Reference keyboard: *The G-Lab Keyz Elite 400 HE BW* (96 %, Hall effect). Its
configuration page belongs to a family of web tools shared by many magnetic
keyboards, so other boards may use the same protocol, but that has not been
checked.

## 1. Device

| Item | Value |
|---|---|
| USB VID:PID | `1CA6:3916` |
| Kind | composite device, 4 interfaces |
| Configuration interface | HID, usage page `0xFFB0`, usage `1` (`65456/1` in WebHID) |

WebHID exposes three collections: `0xFFB0/1` (the one the page uses, and the only
one needed here), `0xFFF0/1` (another vendor-defined interface; unused, purpose
unknown) and `0x000C/1` (consumer control). The keyboard itself appears as two
standard keyboard HID interfaces.

To open the right interface, filter by **VID, PID and usage page `0xFFB0`**, not
by VID/PID alone.

**Other variants.** The Windows application lets you pick another device in
Settings → "Choose another keyboard…". It lists HID devices that have a
vendor-defined interface (usage page `0xFF00` or higher) and, by default, only
those that also have a keyboard interface. Before a device other than the
reference one can be used it must pass a compatibility check: a single read
packet (`05 01 00 00`) is sent and the device must answer with the same header.
Be aware that a device with a different protocol could interpret that packet as
a command of its own. Answering does not guarantee that the key matrix is the
same.

## 2. Message format

- Packets are **64 bytes** with **no report id** (report id `0`). With hidapi the
  buffer you write is 65 bytes: a leading `0x00` followed by the 64 bytes.
- Unused bytes are `0x00`.
- The keyboard answers every request with a 64-byte input report that repeats
  the first bytes of the request and adds the data. A write gets an echo.
- If the keyboard does not answer, the web page resends the same packet up to 3
  times (seen when its sends were blocked).
- **Only one connection at a time.** The page detects a second open window
  ("the driver is already open in another window") and does not work until the
  first one is closed.

Notation: `05 02 00 00 …` shows the first bytes of a packet; the rest, up to 64,
is `00`.

## 3. Commands

### 3.1 Switch profile — verified

```
02 03 02 NN
```

| NN | Profile |
|---|---|
| `00` | profile 0 (named "Desktop" on this keyboard) |
| `01` | profile 1 ("LoL") |
| `02` | profile 2 ("FPS") |
| `03` | profile 3 ("Profile 4") — deduced, not tried |

One packet is enough. The web page also re-reads the whole configuration
(hundreds of packets) after a switch, but that is not needed for the keyboard to
change profile.

**Profile names — verified (read).** The keyboard stores a name for every profile
and returns it:

```
request:  02 03 03 NN                 NN = 0..3
reply:    02 03 03 NN <name>          UTF-8 text from byte 4, zero-terminated
```

Other reads in the same group, meaning not verified: `02 03 00 00` returns
`02 03 00 04` (looks like the number of profiles) and `02 03 01 00` returns
`02 03 01 00` (looks like the active profile; seen with profile 0 active).
Writing names has not been tried.

### 3.2 General lighting settings — verified

Write:

```
05 02 00 00 01 MM BB SS 00 CC
```

| Byte | Field | Range / values |
|---|---|---|
| 4 | constant | `01` (meaning unknown) |
| 5 `MM` | light mode | mode number − 1: L1 = `00` … L21 = `14` |
| 6 `BB` | global brightness | 0–100 (`64` = 100 %) |
| 7 `SS` | speed | 0–100 (`32` = 50) |
| 8 | constant | `00` |
| 9 `CC` | color swatch | 0–7; `00` is the rainbow swatch |

Read: send `05 01 00 00`; the reply uses the same layout:
`05 01 00 00 01 MM BB SS 00 CC`.

Every change in the web page (mode, brightness, speed, swatch) resends the
complete packet. To change one value you must read the others first.

**Brightness is global**: there is no per-key brightness. To dim a single key,
give it a darker color in the per-key table (section 3.4).

### 3.3 Other lighting reads — observed

| Request | Reply |
|---|---|
| `05 01 00 01` | swatch palette: entry 0 = `00000000`, entries 1–7 = `ffffff00` (4 bytes each; format not decoded) |
| `05 01 00 02` | `32 19 19 00 …` (meaning unknown; may be the page's "Decorative1" zone) |

### 3.4 Per-key colors — verified

A table of **135 slots** of 4 bytes, sent as **9 packets** of 15 slots:

```
05 04 00 NN  [slot NN*15 + 0] [slot NN*15 + 1] … [slot NN*15 + 14]      NN = 0..8
```

Each slot, **in this order**:

```
BB GG RR FF      blue, green, red, flag
```

- Flag `ff` means "this key has its own color"; `00` means "no own color".
- Example: `#12ab34` is sent as `34 ab 12 ff`.
- Slots `126` to `134` are padding and read back as `ff ff ff ff`.
- The nine packets can be sent back to back (about 30 ms apart).

**Read:** `05 03 00 NN` (NN = 0…8) returns the same slots. With no key painted,
the 126 matrix slots read as `00000000`.

**Matrix.** The 98 keys sit in a matrix of 6 rows × 21 columns (126 slots):

```
slot = row × 21 + column
```

Row and column are the ones the manufacturer's page assigns to each key (its
`data-row` and `data-col` attributes). Positions without a physical key stay at
zero.

| Row | Keys (column in parentheses) |
|---|---|
| 0 | Esc (0), F1–F12 (2–13), Delete (17), Insert (18), End (19) |
| 1 | ` (0), 1–9 (1–9), 0 (10), - (11), = (12), Backspace (13), NumLock (17), keypad / * - (18–20) |
| 2 | Tab (0), Q W E R T Y U I O P (1–10), [ (11), ] (12), Enter (13), keypad 7 8 9 (17–19), + (20) |
| 3 | Caps (0), A S D F G H J K L (1–9), ; (10), ' (11), \ (13), keypad 4 5 6 (17–19) |
| 4 | L-Shift (0), extra ISO key (1), Z X C V B N M (2–8), , . / (9–11), R-Shift (13), ↑ (15), keypad 1 2 3 (17–19), keypad Enter (20) |
| 5 | L-Ctrl (0), L-Gui (1), L-Alt (2), Space (6), R-Alt (11), Fn (12), R-Ctrl (13), ← ↓ → (14–16), keypad 0 (17), keypad . (19) |

The full map is implemented in `src/protocol/glab_protocol.cpp`.

On the physical keyboard it was confirmed by eye, with two different profiles,
that the keys light up where expected (the keys that were highlighted and the
rest at the base color). The keypad and arrow keys were confirmed only as part
of the "rest" color.

### 3.5 Behavior when clearing or changing — observed

- Painting a key (flag `ff`) takes effect **immediately**.
- Writing a key with flag `00` does **not** switch it off until the keyboard
  re-applies the light mode (send `05 02 …` or change mode). After sending the
  table, always send the general lighting packet too.
- The web page can keep showing old colors after you clear or reload; **the real
  state is what the keyboard reports**, not what the page draws.
- Lighting is **global, not per profile**: switching profile does not change it.
  An external program has to resend the table and the settings after a profile
  switch.

### 3.6 Other command families — observed, not decoded

When it loads a profile the page reads the whole configuration. The first byte of
the requests seen (with their sub-commands), as an index only; **do not send
these without knowing what they do**, because some may write:

`01 01/02/03`, `02 03/04/08/0a/0b/0c/0d/0e`, `03 01/03/05/06`, `04 01`,
`05 01/03`, `06 01`, `07 01`, `0c 01`, `0e 01`, `10 01`.

They probably cover the performance settings (actuation points, Rapid Trigger,
dead zones), custom keys, advanced keys and macros.

## 4. What has not been touched

- **"Update/Restore" (firmware update and restore)**: never used or observed.
  Do not send commands from that tab.
- Calibration, macros, advanced keys and actuation points: not decoded.
- Profile 3 (`NN = 03`) for switching: not tried.
- Behavior with several interfaces open at the same time.

## 5. How it was obtained

With a snippet in the browser console (page open, keyboard connected) that wraps
`HIDDevice.prototype.sendReport` and logs every packet:

```js
const log = window.__hidlog = [];
const hex = d => [...new Uint8Array(d.buffer, d.byteOffset, d.byteLength)]
    .map(b => b.toString(16).padStart(2, '0')).join(' ');
const send = HIDDevice.prototype.sendReport;
HIDDevice.prototype.sendReport = function (id, data) {
    log.push('OUT id=' + id + ' : ' + hex(data));
    return send.apply(this, arguments);
};
```

Then one action at a time (switch profile, change mode, change brightness, paint
a key) and compare the packets. To read the replies, add an
`addEventListener('inputreport', …)` to the devices returned by
`navigator.hid.getDevices()` (they are the same objects the page uses).

To test without changing the keyboard, the sends were blocked (the patched
function does not call the original); the page then resends every packet three
times.

## 6. Implementations in this repository

| Path | Description |
|---|---|
| `src/protocol/` | Portable C++17 library: the protocol, the key map and the keyboard drawing. |
| `src/win/` | The Windows tray application, written against the native Win32 API. |
| `tools/glab.py` | A small Python command-line tool (needs the `hidapi` package). |

## 7. Notes for Linux (untested)

- hidapi's `hidraw` backend can reach the keyboard when you filter by VID/PID and
  usage page `0xFFB0`. To use it without `sudo` you need a udev rule, for example
  in `/etc/udev/rules.d/99-glab.rules`:

  ```
  SUBSYSTEM=="hidraw", ATTRS{idVendor}=="1ca6", ATTRS{idProduct}=="3916", TAG+="uaccess"
  ```

  then reload with `sudo udevadm control --reload && sudo udevadm trigger`.
- Watching for games would read `/proc` (the `exe` link and the `comm` file of
  each process); that part is not written yet. Under Proton the process name of
  a Windows game may appear truncated or different.
- `src/protocol/` does not depend on Windows. A Linux front end is still needed;
  the simplest would be a background service (for example a systemd user
  service) that reads the configuration and applies the profile, with no tray
  icon, since tray icons depend on the desktop environment.

## 8. Warnings

- Unofficial software: use it at your own risk. The commands described here are
  limited to the ones the manufacturer's own page sends to switch profile and
  change lighting.
- A game's anti-cheat may treat an unknown program running in the background
  differently. Its behavior with this program has not been verified.
