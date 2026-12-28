# Network

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

- **Playing against people who run the original game** (user, 2026-12-25: "yes, eventually"; 2026-12-27: **after macOS,
  before the clean-up**). Plan: `docs/original_network_plan.md` (what the game uses of DirectPlay, Microsoft's published
  protocol, open questions, stages). Works on one PC (2026-12-28); next: two computers (stage 5), the rare cases
  (stage 6), and the user's decision which protocol is the default (stage 7).
- **The lobby's FTP downloads in the portable program** (banner, patch, map downloads): they load `wininet.dll` by name, which
  `src/portable/system/libraries.cpp` doesn't have, so the game logs "WININET: DLL not found" and goes on without. A small FTP client of our own
  over `platform/sockets.h` would do; `tools/check_lobby.py --patch` is the check. The lobby on the Mac itself: not tried yet.
