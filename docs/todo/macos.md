# macOS

Part of the backlog (index: `TODO.md`). The plan is in
`docs/portable_plan.md`.

- **Setting up the Mac** (Apple M3 Pro, ARM64, macOS 27.2.1; the user was told on 2026-12-28). `mac-transfer` beside the checkout on
  the PC holds `Settlers3Ultimate.tar` (the game) and `original-results.tar.gz` (the original's kept traces, pictures and menu runs,
  and Windows' results for `check_portable_system.py`); both go over on a USB stick, not over the PC's Wi-Fi. On the Mac: Apple's command line
  tools, CMake and Ninja (Homebrew), the repository, both archives unpacked inside it, Claude Code. Never commit what is in them.
- Memory pages of 16 KB don't matter: `guard_heap.cpp` is a tool for Windows, `page_bytes` in `portable/system/program.cpp` only a number the
  game is told (looked at 2026-12-28).
- **First on the Mac:** build with the preset `macos`, the simulations without a window, then the thread check (TSan): this is
  the first real ARM processor, and an emulator on an Intel PC doesn't show its looser memory order.
- **Not on Linux or Windows:** `platform_check`'s input part is for X11 only; fonts, full screen and the pointer need
  their own look.
