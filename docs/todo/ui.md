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
  CLoadGameDialog::FillCampaignList 0x47ad90 / FillSaveGameList 0x47b1d0,
  CConnectionDialog OnProviderSelected 0x47db90 / OnJoinGame 0x47f480,
  CGameSetupDialog::Validate 0x48abd0, CGameLaunchDialog::CanStartGame
  0x4912d0 (EH, three inlined message strings, a local CPlayer 0x49e8f0
  and a 0x4376b0 object).
- Reimplemented in b3-part2, tests and emulator specs written but not run
  yet (S3RE_HOOK_UNVERIFIED): CMapSelectDialog::Draw 0x484260 and
  CBriefingDialog::Draw 0x47a0c0 (ui/map_preview_draw.cpp, MapPreviewDraw_*),
  CGameLaunchDialog::OnStartGame 0x48c590 (ui/game_launch_start_game.cpp,
  GameLaunchStartGame_*; its spec's exempt blocks are guesses to confirm).
  Run `--test "MapPreviewDraw|GameLaunchStartGame"` and the three specs,
  then switch to S3RE_HOOK / verified.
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

## Network thread leftovers

- Still open: CNetThread::OnStart 0x46a710 (see known-differences.md,
  "Game functions still original"); Win32::CThread::Execute 0x60e2d0 stays
  original on purpose (the thread body template; the rest of that older
  list, the CLogicThread lobby members and PlayEventsFromFile included,
  is verified).
- Menus::CNetThread::Step 0x45f4c0 doesn't mirror the original's
  unwinding (round 21 part 1); the known-differences leftovers list
  still names 0x45f4c0 / 0x465520 as not started (stale: both done in
  r21-part1).
