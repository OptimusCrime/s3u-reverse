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
- CLobbyDialog::OnIdle: the channel list's local CGroup (+0x2bc) is never
  assigned, so its selection always searches for a default group (a
  finding, not a difference).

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
  in t6. Win32::CThread::Execute 0x60e2d0: verified in u1.
- Menus::CNetThread::Step 0x45f4c0 doesn't mirror the original's
  unwinding (round 21 part 1); the known-differences leftovers list
  still names 0x45f4c0 / 0x465520 as not started (stale: both done in
  r21-part1).

## Pictures still to compare (2026-12-25)

- Written, never compared: `race_egyptian`, `race_asian`, `trade_routes`, units and spells of the other races, missions
  other than 1, `race_*` with the portable program. Some Egyptian buildings find no room with seed 4321.

## From the survey of the game's folder (2026-12-28, docs/game_folder.md)

- `tools/input_scripts/player_actions.txt` presses `alt+b` for the building costs, the game's key is Ctrl+B: change it, and take
  the original's `build-costs` picture again.
- The settings only `SETUPS3.EXE` could change (edge scrolling, scroll speed, CD music, fog, messages): a way to change them on
  the Mac and Linux, first in the user's guide.
- Linux: 271 links of the help pages have other capitals than their files, so they don't open there.
- Test plans to use: the missions' goals in `SOLUTION/`, the manual's key list `MANUAL/in_keyb/keyb.htm`.
