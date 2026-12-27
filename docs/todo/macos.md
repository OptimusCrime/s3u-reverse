# macOS

Part of the backlog (index: `TODO.md`). Starts when `linux/checks` is merged into main; the plan is in
`docs/portable_plan.md`.

- **Tell the user that it is time to set up the Mac** (agreed 2026-12-27; they wait for this). Apple M3 Pro (ARM64),
  macOS 27.2.1. Give short, exact steps, checked against what the build needs then:
  1. Apple's command line tools (`xcode-select --install`), about 5 GB free in all.
  2. CMake and Ninja, then the repository from GitHub.
  3. The game folder `Settlers3Ultimate` (1.4 GB) from the PC **on a USB stick, not over the PC's Wi-Fi** (its driver
     crashes Windows, probably under load). Also what the checks compare with: the original's kept traces and pictures.
  4. Claude Code on the Mac, so that building and testing happens there.
- **Before that, on the PC:** look at the places that assume memory pages of 4 KB (`src/portable/system/program.cpp`,
  `src/s3re/host/guard_heap.cpp`; the Mac's are 16 KB). List which kept traces and pictures of the original the Mac needs.
- **First on the Mac:** build with the preset `macos`, the simulations without a window, then the thread check (TSan): this is
  the first real ARM processor, and an emulator on an Intel PC doesn't show its looser memory order.
- **Not on Linux or Windows:** `platform_check`'s input part is for X11 only; fonts, full screen and the pointer need
  their own look.
