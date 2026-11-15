# Changelog

All notable changes to glab are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/): while the major version is `0`, the
program is in initial development and anything may change between minor versions.

Every entry belongs under one of these headings: **Added** (new features),
**Changed**, **Deprecated**, **Removed**, **Fixed**, **Security**.

## [Unreleased]

### Added

- Automated releases: pushing a `vX.Y.Z` tag builds the executable, checks the
  tag against the version in `CMakeLists.txt`, takes the notes from this
  changelog, and publishes the release with the SHA-256 and a signed build
  provenance attestation.
- Security policy (`SECURITY.md`) with private vulnerability reporting.
- Issue forms (bug report, keyboard compatibility report, feature request) and a
  pull request template.
- Continuous integration: GitHub Actions builds the program on every push and
  pull request, with the actions pinned to commit SHAs and kept up to date by
  Dependabot.

### Changed

- README: screenshots of the settings window, the tray menu and the About window
  (`docs/images/`).
- README: build status and license badges, a security section, and the MSYS2
  toolchain listed as tested (it is what the CI uses).
- README: new section on keyboards that might be compatible (other G-Lab
  products and keyboards sharing the same board, such as the SparkLink family),
  stressing that this is unverified.

## [0.1.0] - 2026-11-15

First public release.

### Added

- Windows tray application that switches the G-Lab Keyz Elite 400 HE to the
  profile assigned to the game that is running, and back to the idle profile
  when it closes.
- Per-profile lighting: light mode, brightness, speed and per-key colors,
  designed on a clickable drawing of the keyboard.
- First-run import of the profile names and the lighting stored in the keyboard.
- Renaming of profiles and a "Read names" button.
- Program picker that lists the programs with an open window, plus a file
  browser, to choose the games of each profile.
- Settings window with the polling interval, the web configuration address and
  the language.
- Keyboard picker with a compatibility check, to try keyboards other than the
  reference one.
- Link to the manufacturer's web configuration page, with a warning that it
  needs Chrome or Edge.
- English and Spanish interface, chosen from the Windows language and
  changeable in Settings.
- "About" window with the version, build date and credits.
- `glab.exe --settings` command-line option.
- "Start with Windows" option that only counts as enabled for the executable's
  current location.
- `tools/glab.py`, a small Python command-line tool for the protocol.
- Documentation: README, protocol notes (`PROTOCOL.md`) and contributing guide.

[Unreleased]: https://github.com/kmachin3/glab/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/kmachin3/glab/releases/tag/v0.1.0
