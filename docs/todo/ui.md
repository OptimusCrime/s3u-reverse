# Backlog: UI, menus and lobby screens

Rewritten in wip/b1-part3 (2026-12-06): everything the older entries
listed as open is verified, except the items below (checked against
re/functions.csv). The UI controls of dialog.cpp and the credits screen
are done.

## Menu and dialog functions still `identified`

All large, with EH frames and many callees; the member test kit
(ui/member_test_kit.h) with callee stubs, or a scene test, as for the
dialogs done in rounds 18..21. Dialog fields past the kit buffer: a static
block (dialog_small_functors.cpp, lobby_dialog_*.cpp).
- Dialog constructors: CMapSelectDialog 0x47fea0, CGameSetupDialog
  0x484410.
- Dialog members: CCampaignDialog::OnStartMission 0x479a30,
  CBriefingDialog::Draw 0x47a0c0, CLoadGameDialog::FillCampaignList
  0x47ad90 / FillSaveGameList 0x47b1d0, CConnectionDialog
  OnProviderSelected 0x47db90 / OnJoinGame 0x47f480,
  CMapSelectDialog::Draw 0x484260, CGameSetupDialog::Validate 0x48abd0,
  CGameLaunchDialog::OnStartGame 0x48c590 / CanStartGame 0x4912d0.
- Menus::CDrawThread: OnStart 0x4932e0, Update 0x493880 (a
  S3RE_PASSTHROUGH in tooling/savegame_start.cpp: replace it there with
  care), OnResultMessage 0x494260, SetActualScreen 0x494550,
  OnMainMenuResult 0x494990, OnGameLaunchResult 0x4955b0.
- CDrawer: InitSurfaces 0x497ef0 (its tail 0x49859c is a false start),
  SetCursor 0x4986b0 (a catch(...) that unlocks the surface and
  rethrows), PlayVideo 0x4988d0.
- CEventFile::Open 0x49db10 (MSVCIRT fstream calls, throws by value);
  CNetThread::PlayEventsFromFile 0x46b080 (-play).

## The functor targets added in wip/b1-part3

wip/b1-part3 added inventory rows (and re/extra_functions.tsv starts) for
the 32 functor targets Ghidra had missed (list and names in
re/ui_classes.md, "Function starts Ghidra missed"); 15 were verified
there, 16 more in b2-part1 (in-process scene tests and emulator specs in
specs/ui.py; the inline message strings in ui/inline_message_kit.h, the
game setup's inline Watcom index checks in ui/game_setup_inline_index.h).
Still `identified`:
- CLobbyDialog::OnIdle 0x4465e0 (about 1400 instructions: the lobby's
  poll, many message kinds of the lobby client, list refreshes and string
  temporaries; split it by message kind first).

## Missing function starts outside the UI (wip/b1-part3 survey)

Found while looking for the functor targets, not added yet (each changes
every spec fingerprint, so add them together): 0x406410 (a jmp
forwarder: the flush manipulator), 0x409a50 (a std::wstring destructor),
0x596540, 0x5a4610, 0x5bc580 / 0x5bc5f0 (DirectPlay EnumSessions
callbacks), 0x618a30 (the WinINet status callback), maybe 0x5c5a70 and
0x60e480. Check each with tools/asm_tools.py, add a `manual` row to
re/extra_functions.tsv and an inventory row, then reimplement.

## Network thread leftovers

- Still open on the simulation's path: Win32::CThread::Execute 0x60e2d0
  (the thread body template; the rest of that older list is verified).
- Menus::CNetThread::Step 0x45f4c0 doesn't mirror the original's
  unwinding (round 21 part 1); the known-differences leftovers list
  still names 0x45f4c0 / 0x465520 as not started (stale: both done in
  r21-part1).
