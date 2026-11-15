# Security policy

## Supported versions

Only the **latest release** receives fixes. glab is a young project (version
`0.x`), so please update before reporting a problem.

## Reporting a vulnerability

**Please do not open a public issue for a security problem.** Use GitHub's
private reporting instead:

1. Go to the repository's **Security** tab.
2. Choose **Report a vulnerability** (or open
   <https://github.com/kmachin3/glab/security/advisories/new>).
3. Describe the problem, how to reproduce it and what you think the impact is.

The report is private: only the maintainer and you can see it. This is a
one-person, spare-time project, so I cannot promise a response time, but I will
read every report and try to answer and fix real problems as soon as I can. You
are welcome to be credited in the fix, or to stay anonymous.

## What counts as a security issue

glab is a local program. It does **not** use the network (the only thing it does
online is open the manufacturer's configuration page in your browser when you
ask it to). It runs with your normal user rights, never as administrator. What
it touches:

- **The keyboard**, over USB, with the commands described in
  [PROTOCOL.md](PROTOCOL.md).
- **The list of running programs** (names only; it does not open or inspect
  them).
- **Its own settings file**, `%APPDATA%\glab\config.ini`, and the per-user
  "start with Windows" entry in the registry (`HKCU\...\Run`).

Examples that are in scope: a way to make glab run something other than itself,
to write outside its own settings, to crash it with a crafted `config.ini`, or a
flaw in how it opens addresses.

Out of scope: problems in the keyboard's firmware, in the manufacturer's web
configuration page, in Windows, or in a game's anti-cheat; and the fact that the
executable is not code-signed (this is documented in the README).

## Checking that you have the genuine file

Every release lists the **SHA-256** of `glab.exe` in its notes. Compare it with
the one of the file you downloaded:

```
Get-FileHash glab.exe -Algorithm SHA256
```

Or build the program yourself from the source (see the README).
