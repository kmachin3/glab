# Contributing to glab

Thanks for your interest! Bug reports, support for other keyboards, translations
and Linux work are all welcome.

## Reporting a problem

Please include:

- your Windows version and the glab version (**About glab** in the tray menu);
- the exact keyboard model and its USB id (the keyboard picker in Settings shows
  it as `[VID:PID, interface …]`);
- what you did, what you expected and what happened.

If you try glab with a keyboard other than the reference one, please say whether
the compatibility check passed and whether the colors landed on the right keys.

## Building and testing

See the "Building from source" section of the [README](README.md). There is no
automated test suite yet; changes are checked by building without warnings
(`-Wall -Wextra` are on) and by trying the program on a real keyboard. If you
change the protocol, update [PROTOCOL.md](PROTOCOL.md) and say how you verified it.

## Versioning and releases

glab uses [Semantic Versioning](https://semver.org/) (`MAJOR.MINOR.PATCH`) and
keeps a [changelog](CHANGELOG.md) in the
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) format.

- Every user-visible change adds a line to the **Unreleased** section of
  `CHANGELOG.md`, under *Added*, *Changed*, *Deprecated*, *Removed*, *Fixed* or
  *Security*, in the same pull request.
- The version number lives in **one place**: the `project(glab VERSION …)` line
  of `CMakeLists.txt`. The About window, the file properties and the build all
  read it from there.

To make a release:

1. Choose the new number: `PATCH` for fixes, `MINOR` for new features (and, while
   the major version is `0`, for breaking changes), `MAJOR` for a stable `1.0.0`.
2. Change the version in `CMakeLists.txt`.
3. In `CHANGELOG.md`, rename **Unreleased** to the new version with today's date,
   add an empty **Unreleased** section above it, and update the links at the
   bottom.
4. Commit and push to `main`, wait for the **Build** workflow to pass, then tag
   that commit and push the tag:

   ```
   git tag vX.Y.Z
   git push origin vX.Y.Z
   ```

5. That is all: the **Release** workflow (`.github/workflows/release.yml`) does
   the rest. It builds `glab.exe`, checks that the tag matches the version in
   `CMakeLists.txt`, takes the release notes from the matching `CHANGELOG.md`
   section, adds the SHA-256, signs a build provenance attestation and creates
   the GitHub release. If it fails, nothing is published; fix the cause and push
   a new commit and tag (release tags `v*` are protected: they cannot be moved
   or deleted, so a bad tag is replaced by the next version).

You can rehearse the pipeline without publishing anything: *Actions → Release →
Run workflow* with **dry run** ticked creates a **draft** release for a
throw-away `dryrun-vX.Y.Z` tag, which you can then delete.

## Code style

The code follows these conventions; please keep to them.

| Item | Convention | Example |
|---|---|---|
| Source language | English, including comments and identifiers | |
| Types (classes, structs, enums) | `PascalCase` | `ColorTable`, `DeviceId` |
| Functions and methods | `camelCase` | `applyProfile()`, `readLighting()` |
| Variables and parameters | `camelCase` | `profileIndex`, `timeoutMs` |
| Private data members | `camelCase` with a trailing underscore | `device_`, `slots_` |
| File-level state | `g` prefix | `gState`, `gApp` |
| Constants and enumerators | `kPascalCase` | `kMatrixColumns`, `OpenStatus::kBusy` |
| Namespaces | lower case | `glab`, `app` |
| Win32 control and menu ids | `kPascalCase` enumerators | `kIdProfileCombo`, `kMenuExit` |
| Files | lower case with underscores | `glab_protocol.cpp` |

Other rules:

- Document every function and every non-obvious block with a comment that says
  *why*, not just *what*.
- Keep `src/protocol/` free of any operating-system API so it stays portable.
- Do not put user-visible text in the code: add it to `src/win/texts.inc` in
  every language.
- Use 4-space indentation and keep lines to about 120 characters.

## Adding a language

All user-visible text is in `src/win/texts.inc`, one line per string with one
column per language:

```
GLAB_TEXT(kMenuSettings, L"Settings…", L"Ajustes…")
```

To add a language:

1. add a value to the `Language` enum in `src/win/i18n.h`;
2. add a column to every line of `texts.inc`;
3. add a table and a case for it in `src/win/i18n.cpp` (and the detection from
   the Windows language, `detectSystemLanguage()`);
4. add the language name to the selector in `src/win/settings.cpp`.

Placeholders `{0}`, `{1}`… are replaced by `format()`; keep them in every
translation.
