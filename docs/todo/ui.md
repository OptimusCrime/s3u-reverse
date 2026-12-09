# Backlog: UI, menus and lobby screens

Rewritten in wip/b1-part3 (2026-12-06): everything the older entries
listed as open is verified, except the items below (checked against
re/functions.csv). The UI controls of dialog.cpp and the credits screen
are done.

## Menu and dialog functions (after testing round t, 2026-12-09)

Every b3/c reimplementation of this file is verified (testing round t:
in-process tests and emulator specs run; dialog constructors in-process
only, as before). Left:
- Menus::CDrawThread::Update 0x493880 (S3RE_HOOK_ALWAYS in
  tooling/savegame_start.cpp since t2): run a --load-save check plus a
  `-map` start in both modes (needs game runs).
- Unwinding not mirrored: CMapSelectDialog::CMapSelectDialog 0x47fea0
  (86 states), CGameLaunchDialog::OnIdle 0x48e180 (funcinfo 0x63f5dc),
  CLobbyDialog::OnIdle 0x4465e0 (funcinfo 0x6363b3); see
  known-differences.md.
- 0x49f540, named Dirk::CPlayer::RequestedRace, is called by
  CGameLaunchDialog::UpdatePlayerList 0x48fb30 on GameSettings as the
  setup count: check and rename.
- CLobbyDialog::OnIdle: the channel list's local CGroup (+0x2bc) is never
  assigned, so its selection always searches for a default group (a
  finding, not a difference).
- Passthroughs kept for tooling: WinMain 0x45a120, DebugLog 0x428720,
  CWin32WaitableBag::WaitFor 0x463100 (--fast), CNetThread::OnNetAnnounce
  0x46cbd0 (--log-commands); ProtectCD_RunEmbeddedCheck 0x5b2f70
  (obfuscated copy protection); Win32::CThread::Execute 0x60e2d0 left
  original on purpose (known-differences.md).

## The functor targets added in wip/b1-part3

wip/b1-part3 added inventory rows (and re/extra_functions.tsv starts) for
the 32 functor targets Ghidra had missed (list and names in
re/ui_classes.md, "Function starts Ghidra missed"); 15 were verified
there, 16 more in b2-part1 (in-process scene tests and emulator specs in
specs/ui.py; the inline message strings in ui/inline_message_kit.h, the
game setup's inline Watcom index checks in ui/game_setup_inline_index.h).
All verified (CLobbyDialog::OnIdle 0x4465e0 in t7).

## Network thread leftovers

- CNetThread::OnStart 0x46a710 and CEventFile::Open 0x49db10: verified
  in t6. Win32::CThread::Execute 0x60e2d0 stays original on purpose.
- Menus::CNetThread::Step 0x45f4c0 doesn't mirror the original's
  unwinding (round 21 part 1); the known-differences leftovers list
  still names 0x45f4c0 / 0x465520 as not started (stale: both done in
  r21-part1).
