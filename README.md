# glab

[![Build](https://github.com/kmachin3/glab/actions/workflows/build.yml/badge.svg)](https://github.com/kmachin3/glab/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

**Automatic keyboard profile and lighting switching for the G-Lab Keyz Elite 400 HE.**

glab is a small Windows tray application. It watches which programs are running
and, when you start a game you have assigned, it switches the keyboard to the
profile you chose for it and applies the lighting you designed for that game.
When you close the game it goes back to your everyday profile. It is a single
~400 KB `.exe` with no installer and no extra files.

> **Unofficial project.** glab is not affiliated with, endorsed by or supported
> by G-Lab. The keyboard's protocol was reverse engineered; see
> [Safety and limitations](#safety-and-limitations) before using it.

> **Made with vibe coding.** This project was written entirely by an AI
> assistant, not by hand: **Claude (Anthropic), model Claude Sonnet 5.5, at
> medium reasoning effort**, working from the author's instructions in plain
> language. The author steered the work and tried the result on real hardware,
> but the code has **not** had an independent code review or security audit. See
> [How this was made](#how-this-was-made).

## Screenshots

The settings window: pick a profile, choose the games that activate it and paint
its lighting on the keyboard drawing.

<p align="center">
  <img src="docs/images/settings.png" alt="glab settings window showing the LoL profile with its games and its per-key lighting" width="820">
</p>

<table align="center">
  <tr>
    <td align="center"><img src="docs/images/tray-menu.png" alt="The tray icon's menu" width="260"><br><sub>The tray menu</sub></td>
    <td align="center"><img src="docs/images/about.png" alt="The About window" width="400"><br><sub>The About window</sub></td>
  </tr>
</table>

## Why this exists

The G-Lab Keyz Elite 400 HE is a Hall-effect (magnetic) gaming keyboard with four
on-board profiles (actuation points, Rapid Trigger, key remapping, macros…).
It is configured through a **web page** that talks to the keyboard with WebHID,
so it only works in Chrome, Edge and other Chromium-based browsers. As far as I
could tell, that tool has several gaps for everyday use:

- **Profiles are switched by hand.** There is no way to say "use the FPS profile
  while Counter-Strike is running". Software from other brands (Razer Synapse,
  Logitech G Hub, Wooting's Wootility…) does exactly that, but there was nothing
  for this keyboard.
- **The lighting is global.** All four profiles share one lighting setup, so you
  cannot have a different color scheme per game.
- **There is no native Windows or Linux application.** Everything lives in a
  browser tab, which has to stay open and cannot run in the background.

glab fills those gaps. It does **not** replace the web page: you still design
the performance side of each profile there (actuation points, Rapid Trigger…).
glab only decides *when* each profile is active and adds *per-profile lighting*.

## Features

- **Per-game profile switching.** Assign programs to a profile; glab applies it
  when one of them starts and returns to the idle profile when it closes. If
  several games are open, the one started last wins.
- **Per-profile lighting.** Each profile has its own light mode, brightness,
  speed and per-key colors, designed on a clickable drawing of the keyboard.
- **Imports from the keyboard.** The first time it runs, glab reads the profile
  names and the lighting from the keyboard itself, so it starts with *your*
  setup instead of a generic one.
- **Renaming** of profiles, and a "Read names" button to bring in the names
  stored in the keyboard.
- **Pick programs without knowing their name.** "Add running program…" lists the
  programs that have a window open: start the game and choose it.
- **Tray application.** Icon that follows the active profile, a menu to pause
  monitoring or apply a profile by hand, and optional start with Windows.
- **Other keyboards.** A keyboard picker with a compatibility check lets you try
  keyboards other than the reference one (use with care, see below).
- **English and Spanish**, chosen automatically from the Windows language and
  changeable in Settings.
- **Light on resources.** One static executable written against the native Win32
  API; it checks the process list every few seconds (configurable) and opens the
  keyboard only for the moment it needs to change something.
- **A link to the manufacturer's web configuration page**, which warns you that
  it needs Chrome or Edge and opens it in the right browser.

## Requirements

- Windows 10 or 11 (tested on Windows 11).
- A **G-Lab Keyz Elite 400 HE** connected by USB.
- To design the performance settings of each profile: Chrome, Edge or another
  Chromium-based browser (only for the manufacturer's page, not for glab).

## Installation

1. Download `glab.exe` from the **Releases** page (or [build it](#building-from-source)).
2. Put it anywhere you like and run it. There is nothing to install.
3. To start it with Windows, right-click its tray icon and tick **Start with
   Windows**. The option stores the program's current location, so tick it again
   if you move the file.

> **Windows SmartScreen and antivirus.** `glab.exe` is **not code-signed** (a
> code-signing certificate costs money). The first time you run it, Windows
> SmartScreen may say *"Windows protected your PC"*: choose **More info → Run
> anyway** if you trust the file. Some antivirus programs may also flag unsigned
> programs. To be sure you have the genuine file, compare its SHA-256 with the
> one in the release notes, or [build it yourself](#building-from-source).
> Releases after 0.1.0 are built by GitHub Actions and carry a signed *build
> provenance attestation*: `gh attestation verify glab.exe --repo kmachin3/glab`
> proves the file was built from this repository's source (0.1.0 was built by
> hand and has none).

To uninstall: choose **Exit** in the tray menu, untick **Start with Windows**,
then delete `glab.exe` and the folder `%APPDATA%\glab`.

## Usage

On the first run glab creates its configuration and, if the keyboard is
connected, imports its profile names and lighting. (If the keyboard is not
connected it tells you so, applies nothing and keeps retrying.)

**Tray icon** — right-click for the menu:

| Item | What it does |
|---|---|
| Current profile | The profile glab applied last |
| Settings… | Opens the settings window (double-click the icon does the same) |
| Pause monitoring | Stops switching profiles automatically |
| Apply now | Applies any profile by hand |
| Keyboard web configuration… | Opens the manufacturer's page (see below) |
| Start with Windows | Starts glab when you sign in |
| About glab… | Version, author and license |
| Exit | Closes glab |

**Settings window:**

- **Profile / Name** — pick a profile and rename it.
- **Games that activate this profile** — add programs with *Add running
  program…* or *Browse…*. Profile 0 is the **idle profile**, used when none of
  your games is running, so it has no program list.
- **Lighting** — brightness, speed, light mode (L1–L21), the base color of the
  keys and a brush color. Click or drag on the keyboard drawing to paint keys
  with the brush; right-click removes a key's own color. With **Per-key colors**
  unticked, glab leaves the keyboard's key colors alone (useful if you like one
  of the built-in light effects).
- **Read keyboard lighting** — copies what the keyboard is showing right now into
  the profile you are editing.
- **Test on keyboard** — applies the profile so you can see it before saving.
- **Check for games every … ms** — how often the process list is read
  (250–60000, default 3000).
- **Web configuration address** — the page the web button opens, in case it
  changes. Only `http://` and `https://` addresses are accepted.
- **Choose another keyboard…** — see below.
- **Language** — automatic, English or Spanish.

**Using the manufacturer's web page.** The keyboard accepts a single connection
at a time. glab opens it only for the instant it applies a profile, so the page
works normally; but while the page has the keyboard open, glab cannot switch
profiles (it will tell you once and keep retrying).

**Command line:** `glab.exe --settings` starts glab and opens the settings
window right away.

### Configuration file

Settings are stored in `%APPDATA%\glab\config.ini`, a plain INI file that the
settings window edits for you:

```ini
[general]
pollMs=3000
imported=1
language=auto
webUrl=https://elite-he.i-game.tech.xsyd.top/device
deviceName=G-Lab Keyz Elite 400 HE
deviceVid=1CA6
devicePid=3916
deviceUsagePage=FFB0

[profile1]
name=My game
processes=mygame.exe|mylauncher.exe
mode=21
brightness=100
speed=0
swatch=6
custom=1
default=808080
key.W=FF0000
key.A=FF0000
```

Colors are `RRGGBB`. `default` is the base color of every key; each `key.<Name>`
line is an exception (key names are listed in `src/protocol/glab_protocol.cpp`).

## Other keyboards

**Choose another keyboard…** in Settings lists the HID devices that could carry
the configuration protocol. Before one other than the reference keyboard can be
used it must pass a **compatibility check**: glab sends it one read packet and
requires the same kind of answer. Please read the warning the program shows:

- a device with a *different* protocol might interpret that packet as a command
  of its own, and nothing can guarantee that it has no effect — only try this
  with a keyboard of your own;
- passing the check does **not** guarantee that the key layout matches. If keys
  light up in the wrong places, the keyboard's key map is different.

If you try it with another G-Lab variant (for example the other colors, or an
AZERTY layout) please open an issue and say how it went.

### Keyboards that might be compatible

glab has only been tried with the **G-Lab Keyz Elite 400 HE BW**. That said, it
may also work, fully or partly, with:

- **Other G-Lab products** built on the same board, such as the other variants of
  the Keyz Elite 400 HE.
- **Keyboards from other brands that use the same board and firmware.** Many
  Hall-effect keyboards are made by a few manufacturers and sold under different
  names, and they share their configuration software. One such family is
  **SparkLink** (also written "Sparklinkplayjoy", after the domain that hosts its
  web configuration tools). A [third-party article](https://gadgetoid.com/2025/09/13/what-the-heck-is-sparklinkplayjoy/)
  lists several brands whose keyboards use SparkLink's web tools and notes that
  boards sharing the same firmware are largely cross-compatible.

Please treat this as a possibility, **not a promise**:

- **It is unverified.** I have no evidence that the G-Lab Keyz Elite 400 HE
  belongs to the SparkLink family (its configuration page is hosted at a
  different address, and the article does not mention G-Lab), nor that glab's
  commands work on any other keyboard. Two keyboards that look alike can speak
  different protocols.
- **Being on a list is not enough.** Even boards that share software may differ
  in firmware version, key matrix or layout.
- **The only real test is the compatibility check** in *Choose another
  keyboard…*, with the precautions described above.

If you try one, an issue with the keyboard model, its USB id (shown in the
keyboard picker) and the result would help a lot, and I will add it to a list of
confirmed keyboards here.

## Safety and limitations

- **Reverse-engineered protocol.** There is no manufacturer documentation. glab
  only uses commands that the manufacturer's own page sends to switch profile
  and to change lighting (documented in [PROTOCOL.md](PROTOCOL.md)). It never
  touches the firmware update/restore functions, calibration, macros or key
  remapping.
- **Use at your own risk.** The software comes with no warranty (see the
  [license](LICENSE)).
- **AI-written code.** All the code was generated by an AI model (see
  [How this was made](#how-this-was-made)) and has not been independently
  reviewed. Read it before trusting it with anything that matters to you.
- **Anti-cheat software.** glab does not touch games: it reads the list of
  process names and talks to the keyboard over USB. That is the same thing
  Razer Synapse or Logitech G Hub do, but glab is an unknown, unsigned program
  and I could not find an official statement from any anti-cheat vendor about
  programs like it. The author has used it with League of Legends. Treat other
  games as untested.
- **Tested on one setup:** Windows 11 and one G-Lab Keyz Elite 400 HE BW.
- **Layout.** Key names and the drawing follow a QWERTY/ISO layout; on an AZERTY
  keyboard the physical positions are the same, but the printed letters differ.
- **Windows only** for now. The protocol library is portable; see
  [PROTOCOL.md](PROTOCOL.md) for notes on Linux.

## Building from source

You do not have to build it: a ready-made `glab.exe` is on the **Releases** page.
If you want to build it yourself, this is everything you need to know.

glab is built with [CMake](https://cmake.org), not with the autotools. There is
no `./configure` and no `make install`:

| Classic Unix step | glab (Windows) |
|---|---|
| `./configure` | `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release` |
| `make` | `cmake --build build` |
| `make install` | not needed: the result is a single file, `build\glab.exe`; copy it anywhere |

### What you need

| Tool | Why | How to get it on Windows |
|---|---|---|
| A C++17 compiler for Windows (MinGW-w64 GCC) | compiles the program | Tested with GCC 15.1 (the one that comes with the Qt installer) and with [MSYS2](https://www.msys2.org)'s UCRT64 toolchain, which GitHub Actions uses to build every change. Other MinGW-w64 toolchains, such as WinLibs (`winget install BrechtSanders.WinLibs.POSIX.UCRT`), should work but have not been tried. Visual Studio's MSVC has not been tried either. |
| [CMake](https://cmake.org) 3.21 or newer | generates the build | `winget install Kitware.CMake` |
| [Ninja](https://ninja-build.org) | runs the build | `winget install Ninja-build.Ninja` |
| An internet connection (first build only) | CMake downloads [hidapi](https://github.com/libusb/hidapi) 0.15.0 from GitHub and builds it as a static library | nothing to install |

That is all. There are no other third-party libraries, and the finished
`glab.exe` needs only DLLs that ship with Windows. After installing the tools,
open a **new** terminal so that they are on your `PATH`.

### Steps

```
git clone https://github.com/kmachin3/glab.git
cd glab
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

(Git is optional: you can download the source as a ZIP from GitHub instead.) The
result is `build\glab.exe`. If CMake does not find your compiler, tell it where
it is with `-DCMAKE_C_COMPILER=...` and `-DCMAKE_CXX_COMPILER=...`.

## Project layout

| Path | Contents |
|---|---|
| `src/protocol/` | Portable C++17 library: keyboard protocol, key map, key layout |
| `src/win/` | The Windows application (tray, settings window, About window, translations) |
| `src/win/texts.inc` | Every user-visible text, in English and Spanish |
| `tools/glab.py` | A small Python command-line tool for the protocol |
| `PROTOCOL.md` | The reverse-engineered protocol |
| `CONTRIBUTING.md` | How to report problems, code style, adding a language |

## How this was made

glab is a **vibe-coding** project: the author described what they wanted in
plain language and an AI assistant wrote, built and tested the program, with the
author trying each step on their own keyboard and giving feedback.

- **Assistant:** Claude, by Anthropic.
- **Model:** Claude Sonnet 5.5, at medium reasoning effort.
- **Tool:** the Claude Code desktop app, which let the assistant edit the files,
  compile the program and read the keyboard's responses on the author's machine.

What that means in practice:

- The **protocol was reverse engineered with the assistant's help** by watching
  the traffic of the manufacturer's web page and then checking each command
  against the real keyboard (see [PROTOCOL.md](PROTOCOL.md) for what was and was
  not verified).
- The program has been **tried on a single setup** (see
  [Safety and limitations](#safety-and-limitations)).
- There is **no automated test suite and no independent review**. Bugs are
  likely; please report them.

## Security

glab runs locally with your normal user rights and does not use the network. If
you find a security problem, please **do not open a public issue**: report it
privately through the repository's *Security* tab, as explained in
[SECURITY.md](SECURITY.md). Every release lists the SHA-256 of `glab.exe`, and
the repository's `main` branch and release tags are protected against deletion
and history rewriting.

## Versioning

glab follows [Semantic Versioning](https://semver.org/). The current version is
shown in the About window and in the file's properties, and every release is
listed in the [changelog](CHANGELOG.md). The version number is defined in a
single place, the `project(glab VERSION …)` line of `CMakeLists.txt`.

## Contributing

Contributions are welcome — see [CONTRIBUTING.md](CONTRIBUTING.md). Support for
other keyboards, translations and a Linux front end would be especially
valuable.

## Credits

**Author:** kmachin3 — [github.com/kmachin3](https://github.com/kmachin3).
Written with Claude (Anthropic, model Claude Sonnet 5.5, medium effort) by
vibe coding.
For questions, bugs or ideas, please open an issue in this repository.

The keyboard communication uses [hidapi](https://github.com/libusb/hidapi) by
Alan Ott / Signal 11 Software and contributors (see
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)).

"G-Lab" and "Keyz Elite" are trademarks of their respective owner. They are used
here only to say which keyboard the software works with.

## License

[MIT](LICENSE) © 2026 kmachin3
