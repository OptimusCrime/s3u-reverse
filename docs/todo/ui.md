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
  care), OnMainMenuResult 0x494990 (a big switch on the main menu's result
  codes).
- Run the b3-part1 evidence (written, not run): `s3re_launcher --test
  MenuThreadScreens` and `run.py MenuDrawThread_OnResultMessage
  MenuDrawThread_SetActualScreen MenuDrawThread_OnGameLaunchResult
  --require-coverage` for OnResultMessage 0x494260, SetActualScreen
  0x494550 and OnGameLaunchResult 0x4955b0 (ui/menu_thread_screens.cpp,
  S3RE_HOOK_UNVERIFIED); then switch them to S3RE_HOOK / verified. Watch:
  the specs' thread-slot virtuals (5 arguments), the briefing strings
  compared without their allocator byte, the string members running for
  real inside the emulator.
- CDrawer: InitSurfaces 0x497ef0 (its tail 0x49859c is a false start),
  SetCursor 0x4986b0 (a catch(...) that unlocks the surface and
  rethrows), PlayVideo 0x4988d0.
- CEventFile::Open 0x49db10 (MSVCIRT fstream calls, throws by value);
  CNetThread::PlayEventsFromFile 0x46b080 (-play).

## Left by b3-part4 (not taken by b3-part1..3)

b3-part4 reimplemented CGameSetupDialog::ReadControls 0x488ac0
(game_setup_read_controls.cpp) and CFTPSession::OnStatusCallback 0x619560
(win32_internet.cpp), both `S3RE_HOOK_UNVERIFIED`: their S3RE_TESTs and
emulator specs (specs/ui.py, specs/framework.py) are written but were not
run yet (user instruction for b3: no test runs). Run them, fix, then
switch to `S3RE_HOOK`/`verified`. Still `identified`, non-trivial game
code (all in Dirk\netdialogs.cpp / MenuShared.cpp unless noted):
- CGameSetupDialog::OnChooseMap 0x4878b0 (805 instructions, a new'd
  CMapSelectDialog run modally), OnOk 0x488300 (340);
  CMapSelectDialog::FillMapList 0x4821a0 (764, findfirst/next and map
  chunk reads); CGameLaunchDialog::OnIdle 0x48e180 (1682) and
  UpdatePlayerList 0x48fb30 (1293).
- (Done in b3-part4, second pass, unverified with tests not run:
  CMenuSharedData constructor 0x466dd0 / destructor 0x467070,
  net/menu_shared_construct.cpp / menu_shared_destroy.cpp, specs in
  specs/net.py.)
- CConsoleThread::CConsoleThread 0x4043d0 (virtual bases).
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
