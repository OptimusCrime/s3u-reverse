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
- Reimplemented in round c2, no tests yet (S3RE_HOOK_UNVERIFIED):
  CMapSelectDialog::CMapSelectDialog 0x47fea0
  (ui/map_select_dialog_construct.cpp). Its EH unwinding (86 states) is not
  mirrored and all its strings get allocator byte 0 (known-differences.md).
  Write a scene test like LobbyCreateGroupDialog_* (dialog_scene_stubs.h;
  also stub the list box 0x41ea20, group 0x416c70, dropdown 0x421c90,
  SetItems 0x4221d0, CMapFile 0x4a5a70, rand 0x61f802, FillMapList
  0x4821a0, UpdateMapTypeTabs 0x482d00; the page groups' slot-0 AddChild
  and element slot 6 through the scene's vtables), run it, then switch to
  S3RE_HOOK / verified.
- Reimplemented in b3-part7 (S3RE_HOOK_UNVERIFIED); tests written, not
  run yet for CanStartGame (GameLaunchCanStart_* and the spec
  CGameLaunchDialog_CanStartGame) and FillSaveGameList
  (LoadGameSaveList_*, c6, no spec) (Validate: verified in t4):
  CLoadGameDialog::FillSaveGameList 0x47b1d0 (ui/load_game_save_list.cpp;
  scene test like LoadGameCampaignList_*, with _findfirst/_findnext and the
  CMapFile calls stubbed), CGameLaunchDialog::CanStartGame 0x4912d0
  (ui/game_launch_can_start.cpp). Write their tests and specs, run them,
  then switch to S3RE_HOOK / verified.
- Reimplemented in b3-part2, tests and emulator specs written but not run
  yet (S3RE_HOOK_UNVERIFIED): CMapSelectDialog::Draw 0x484260 and
  CBriefingDialog::Draw 0x47a0c0 (ui/map_preview_draw.cpp, MapPreviewDraw_*),
  CGameLaunchDialog::OnStartGame 0x48c590 (ui/game_launch_start_game.cpp,
  GameLaunchStartGame_*; its spec's exempt blocks are guesses to confirm).
  Also CLoadGameDialog::FillCampaignList 0x47ad90
  (ui/load_game_campaign_list.cpp, LoadGameCampaignList_*; exempt blocks
  to confirm).
  Run `--test "MapPreviewDraw|GameLaunchStartGame|LoadGameCampaignList"` and the three specs,
  then switch to S3RE_HOOK / verified.
- Menus::CDrawThread::Update 0x493880: reimplemented in round c4
  (ui/menu_thread_update.cpp; tests written, not run yet). Its hook is
  the --load-save tooling's S3RE_HOOK_UNVERIFIED_ALWAYS in
  tooling/savegame_start.cpp (always installed; ours only with
  --unverified). To do: run `--test C4_MenuDrawThreadUpdate` and
  `run.py MenuDrawThread_Update --require-coverage` (spec in
  specs/ui.py, helpers c4_update_*; both unrun, expect fixes), then switch
  the hook to S3RE_HOOK_ALWAYS (ours unless OriginalMode()) and the row
  to verified, and run a --load-save check plus a `-map` start in both
  modes.
- Reimplemented in b3-part6 (S3RE_HOOK_UNVERIFIED); in-process scene
  tests written by c6, not run yet (MenuDrawThreadOnStart_*,
  MenuDrawerInitSurfaces_*, MenuDrawerSetCursor_*, MenuDrawerPlayVideo_*;
  InitSurfaces' test does not reach the CDirectDrawException* catch);
  emulator specs written (not run) for SetCursor (MenuDrawer_SetCursor;
  its catch (...) blocks probably need exempt_blocks) and FillSaveGameList
  (CLoadGameDialog_FillSaveGameList); PlayVideo needs mciSendStringA,
  GetClientRect and MoveWindow as emulator API probes first:
  Menus::CDrawThread::OnStart 0x4932e0 (ui/menu_thread_start.cpp),
  CDrawer::InitSurfaces 0x497ef0 with its tail 0x49859c
  (ui/menu_drawer_surfaces.cpp; model: graphics/drawer_surface_setup.cpp),
  CDrawer::SetCursor 0x4986b0 (ui/menu_drawer_cursor.cpp; catch(...)
  through msvc6::CatchAllCleanUpRethrow), CDrawer::PlayVideo 0x4988d0
  (ui/menu_drawer_video.cpp). Write S3RE_TESTs (drawer_stop_video.cpp's
  scene tests and drawer_surfaces.cpp's SetMouseCursor tests are the
  models; done) and emulator specs, run them, then switch to S3RE_HOOK / verified.
- Reimplemented in b3-part8, in-process tests written but not run yet
  (S3RE_HOOK_UNVERIFIED; no emulator specs):
  CCampaignDialog::OnStartMission 0x479a30 (ui/campaign_start_mission.cpp;
  the tutorial button's twin, main_menu_tutorial.cpp's scene test is the
  model), CConnectionDialog::OnProviderSelected 0x47db90
  (ui/connection_provider_selected.cpp) and OnJoinGame 0x47f480
  (ui/connection_join_game.cpp). Run `--test
  "CampaignStartMission|ConnectionProviderSelected|ConnectionJoinGame"`,
  fix, then S3RE_HOOK / verified.
- Run the b3-part1 evidence (written, not run): `s3re_launcher --test
  MenuThreadScreens` and `run.py MenuDrawThread_OnResultMessage
  MenuDrawThread_SetActualScreen MenuDrawThread_OnGameLaunchResult
  MenuDrawThread_OnMainMenuResult --require-coverage` for OnResultMessage
  0x494260, SetActualScreen 0x494550, OnGameLaunchResult 0x4955b0 and
  OnMainMenuResult 0x494990 (ui/menu_thread_screens.cpp,
  S3RE_HOOK_UNVERIFIED); then switch them to S3RE_HOOK / verified. Watch:
  the specs' thread-slot virtuals (5 arguments), the briefing strings
  compared without their allocator byte, the string members running for
  real inside the emulator; OnMainMenuResult's message-box string and
  Byte6C argument carry frame leftovers in the original (allocator byte,
  upper bytes) that the comparisons may need to mask.
- CEventFile::Open 0x49db10 (MSVCIRT fstream calls, throws by value);
  CNetThread::PlayEventsFromFile 0x46b080 (-play).

## Left by b3-part4 (not taken by b3-part1..3)

b3-part4 reimplemented CGameSetupDialog::ReadControls 0x488ac0
(game_setup_read_controls.cpp; verified in t4) and CFTPSession::
OnStatusCallback 0x619560 (win32_internet.cpp), `S3RE_HOOK_UNVERIFIED`: its S3RE_TESTs and
emulator specs (specs/ui.py, specs/framework.py) are written but were not
run yet (user instruction for b3: no test runs). Run them, fix, then
switch to `S3RE_HOOK`/`verified`. Still `identified`, non-trivial game
code (all in Dirk\netdialogs.cpp / MenuShared.cpp unless noted):
- CGameLaunchDialog::OnIdle 0x48e180: reimplemented in c1
  (ui/game_launch_on_idle.cpp, S3RE_HOOK_UNVERIFIED; helpers
  ShowNetStatus / ReportError / AcknowledgeError / ShowMapLabel /
  ShowGoodsLabel / ShowObjectiveLabel). No tests yet (b3). Next: an
  in-process test on the scene kit (connection_idle.cpp's stubs are the
  closest model: same lock, PulseEvent, ShowMessageBox and SetText by
  value) and an emulator spec. Unwinding (funcinfo 0x63f5dc) not
  mirrored; allocator bytes ours 0 (frame garbage in the original,
  except the status text's, which is the error flag).
- (Done in b3-part9, unverified; c6 wrote scene tests, not run:
  MapSelectFillList_*, GameSetupOnChooseMap_* and GameLaunchPlayerList_*:
  CMapSelectDialog::
  FillMapList 0x4821a0 (ui/map_select_fill_list.cpp) and
  CGameSetupDialog::OnChooseMap 0x4878b0 (ui/game_setup_choose_map.cpp;
  verified in t4, its unwinding mirrored),
  then CGameLaunchDialog::UpdatePlayerList 0x48fb30
  (ui/game_launch_player_list.cpp; 0x49f540, named
  Dirk::CPlayer::RequestedRace, is called there on GameSettings as the
  setup count: check and rename).
  The other two build their string temporaries without unwinding them (as
  msvc6/string.h describes); allocator bytes ours 0 where the original's
  are frame garbage. Next: run the tests; emulator specs for both.)
- (Done in b3-part4, second pass, unverified with tests not run:
  CMenuSharedData constructor 0x466dd0 / destructor 0x467070,
  net/menu_shared_construct.cpp / menu_shared_destroy.cpp, specs in
  specs/net.py. Third pass: CConsoleThread::CConsoleThread 0x4043d0,
  framework/console_thread_construct.cpp (a naked entry thunk copies the
  200-byte uninitialized stack buffer the original turns into
  g_gameFolder) (CGameSetupDialog::OnOk 0x488300: verified in t4); spec
  in specs/framework.py. When
  running them: the ConsoleThread test primes the stack below its caller,
  check that the leftover text really reaches both versions.)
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
Still open:
- CLobbyDialog::OnIdle 0x4465e0: reimplemented in b3-part5
  (ui/lobby_dialog_on_idle.cpp, S3RE_HOOK_UNVERIFIED; helpers per
  state: TakeServerState / TakeZonesState / TakeChatState /
  TakeGameListState / TakeGroupInfoState under the lock, ShowLobbyError,
  then the pages ShowServerPage / FillZoneList + FillChannelList /
  Refresh / FillGameList / ShowGroupInfoPage). Emulator spec
  CLobbyDialog_OnIdle (specs/ui.py, prefix LOI_/_loi_) written, not run
  yet; no in-process test yet (b3). Next: run the spec (expect fixes to
  the probes: the sprintf record, the by-value ShowServerInfo record),
  add an in-process test, then verified. Unwinding not mirrored (funcinfo
  0x6363b3). Note: the channel list's local CGroup (+0x2bc) is never
  assigned, so its selection always searches for a default group.

## Network thread leftovers

- CNetThread::OnStart 0x46a710 and CEventFile::Open 0x49db10:
  reimplemented in b3-part3 (net/net_thread_on_start.cpp,
  net/event_file_open.cpp; S3RE_HOOK_UNVERIFIED). Their in-process tests
  (EventFileOpen_*, NetThreadOnStart_*) and emulator specs (CEventFile_Open,
  CNetThread_OnStart in specs/net.py) are written but have not been run
  yet. Next: run them, fix any mismatches, list OnStart's dead
  out-of-range operator[] blocks as exempt, then switch both to
  verified. Open's in-process test leaves out the double-failure
  CFileNotFound throw (only the spec reaches it); OnStart's leaves out
  the bag-allocator path (+0xc0 != 0). Win32::CThread::Execute 0x60e2d0 stays
  original on purpose (the thread body template; the rest of that older
  list, the CLogicThread lobby members and PlayEventsFromFile included,
  is verified).
- Menus::CNetThread::Step 0x45f4c0 doesn't mirror the original's
  unwinding (round 21 part 1); the known-differences leftovers list
  still names 0x45f4c0 / 0x465520 as not started (stale: both done in
  r21-part1).
