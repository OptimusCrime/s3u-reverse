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
re/ui_classes.md, "Function starts Ghidra missed") and verified 14: the
11 small ones (ui/dialog_small_functors.cpp), the main menu's LAN and
Internet buttons (ui/main_menu_network_buttons.cpp) and
CGameLaunchDialog::OnTeamCell (ui/game_launch_team_cell.cpp); emulator
specs in specs/ui.py. Still `identified`, each building string temporaries
(uninitialized allocator bytes: follow ui/main_menu_campaign_buttons.cpp)
or calling into the lobby client:
- CLogonDialog::OnPoll 0x439c20;
- CLobbyDialog: OnRoomListCell 0x442a30, OnChatPlayerSelected 0x4447a0,
  OnChatPlayerCell 0x4440d0, OnChatPlayerSelection 0x4449a0,
  OnPrivateChatInvite 0x4453d0, OnClosePrivateChat 0x445bf0,
  OnGroupListCell 0x445d30, OnMoveSelectionButton 0x445f90, OnIdle
  0x4465e0;
- CConnectionDialog::OnSearchGames 0x47df70 / OnNewGame 0x47efd0;
- CMapSelectDialog::OnTabButton 0x482fb0 / OnMapSelected 0x4833a0;
- CGameSetupDialog::OnTeamCountChanged 0x487030 / OnLadderButton
  0x4871f0 / OnPlayersPerTeamChanged 0x487d50;
- CGameLaunchDialog::OnRaceButton 0x48ddf0 (a compare chain over the
  race buttons, then the OnLanButton-style inline message and erase).

## Missing function starts outside the UI (wip/b1-part3 survey)

Found while looking for the functor targets, not added yet (each changes
every spec fingerprint, so add them together): 0x406410 (a jmp
forwarder: the flush manipulator), 0x409a50 (a std::wstring destructor),
0x596540, 0x5a4610, 0x5bc580 / 0x5bc5f0 (DirectPlay EnumSessions
callbacks), 0x618a30 (the WinINet status callback), maybe 0x5c5a70 and
0x60e480. Check each with tools/asm_tools.py, add a `manual` row to
re/extra_functions.tsv and an inventory row, then reimplement.

## Network thread leftovers

- **Needs a whole-game replay (cleanup phase):** CNetBounceThread::Step
  0x46f6f0 is registered S3RE_HOOK_UNVERIFIED (in-process test
  NetBounceThread_MatchOriginal and emulator spec CNetBounceThread_Step
  pass; it is the single-player command echo, so a replay against the
  original, also with -record / -play, must confirm it before it is
  switched to S3RE_HOOK). Its OnStart 0x46f6a0 is a tail jump to
  CNetThreadBase::OnStart (trivial).
- Still open on the simulation's path: Win32::CThread::Execute 0x60e2d0
  (the thread body template; the rest of that older list is verified).
- Menus::CNetThread::Step 0x45f4c0 doesn't mirror the original's
  unwinding (round 21 part 1); the known-differences leftovers list
  still names 0x45f4c0 / 0x465520 as not started (stale: both done in
  r21-part1).

## Harness

- `s3re_launcher --test` silently ignores a long filter (~300 characters,
  17 parts) and runs every test (round 20).
