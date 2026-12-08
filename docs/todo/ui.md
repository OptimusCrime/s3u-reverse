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
  CConnectionDialog OnProviderSelected 0x47db90 / OnJoinGame 0x47f480.
- Reimplemented in b3-part7 (S3RE_HOOK_UNVERIFIED); tests written, not
  run yet for CanStartGame (GameLaunchCanStart_* and the spec
  CGameLaunchDialog_CanStartGame) and Validate (GameSetupValidate_*, no
  spec yet); FillSaveGameList has no tests yet:
  CLoadGameDialog::FillSaveGameList 0x47b1d0 (ui/load_game_save_list.cpp;
  scene test like LoadGameCampaignList_*, with _findfirst/_findnext and the
  CMapFile calls stubbed), CGameSetupDialog::Validate 0x48abd0
  (ui/game_setup_validate.cpp; EAX above AL not reproduced, the caller
  tests AL), CGameLaunchDialog::CanStartGame 0x4912d0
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
- Menus::CDrawThread: OnStart 0x4932e0, Update 0x493880 (a
  S3RE_PASSTHROUGH in tooling/savegame_start.cpp: replace it there with
  care).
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
- CGameSetupDialog::OnOk 0x488300 (340; another b3 agent);
  CGameLaunchDialog::OnIdle 0x48e180 (1682) and UpdatePlayerList
  0x48fb30 (1293; not started in b3-part9). Outline of UpdatePlayerList
  from b3-part9: locals a WCValVector<int> (0x437730(10), step 5, vtable
  0x655a0c), a player record (0x49e8f0, destroyed 0x49ec80) and a string
  (+0xc4's 0x4672d0 through 0x60da00); only with the game settings
  (0x7a7a18) 0x431900: the list view +0xd0 is rebuilt (Clear 0x423a70,
  rows 0x4240f0 with team gaps) when its row count (0x424580) differs
  from 0x435660 + slot count 0x49f540 - 1; then per slot (0x4351e0 into
  the record by 0x49edf0): kind 0x49f350 (1 player name or, with
  +0xcc clear, 0x5db260's name / "DPlay sync" 0x69f4fc when it equals "",
  2 0x90053, 3 0x90054, 4 0x90055, else 5th text) and race 0x49f510
  (0x9002d..0x9002f, 0x90155, else 0x90030) as cells (SetCellText
  0x4245c0, each through the inlined string(const char*) idiom), then the
  team/colour cells (0x424f70, 0x424fd0, 0x4248e0, 0x49f4e0, 0x49fb20,
  0x49f620, 0x60b6a0); the end calls 0x4318a0 / 0x4373c0 per kind.
- (Done in b3-part9, unverified, no tests yet: CMapSelectDialog::
  FillMapList 0x4821a0 (ui/map_select_fill_list.cpp) and
  CGameSetupDialog::OnChooseMap 0x4878b0 (ui/game_setup_choose_map.cpp).
  Both build their string temporaries without unwinding them (as
  msvc6/string.h describes); allocator bytes ours 0 where the original's
  are frame garbage (OnChooseMap's chunk-3 strings copy the chunk
  pointer's low byte like the original). Next: S3RE_TESTs on the scene
  kit (map_select_open.cpp's tests are the model) and emulator specs.)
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
  temporaries; split it by message kind first). Not started in b3-part3
  (time went to the two net functions); outline from b3-part3: frame
  0x12e0 bytes (_chkstk 0x61ff50), EH map at 0x6363b3 (about 25 states).
  Locals first: a WCValOrderedVector<CChatMessage> (0x44ce90(10, 5),
  vtable 0x657144), two CGroup (0x5da750), a string, a String vector
  (0x414510, vtable 0x655440), 0x5ec1e0 / 0x5ebfb0 objects. Under the
  shared data's lock (CMenuSharedData::GetLock 0x4672d0, CLock
  0x60da00/0x60da20): CLobbyManager::Update(1) on +0xc8->+0x164. Then a
  switch on the manager's state (0x601270, a folded size getter, values
  1..6, jump table 0x447c4c): 1 (0x446744) the selection (TakeSelection
  Changed, FindSelectedEntry, GetSelectedText, GetSelectedStrings, the
  state group's block 0x84 and record vector 0x100); 2 (0x446935) the
  state groups 2 and 1 into +0x5d8c / +0x5da8 (GetVectorB8, the group
  vector assign 0x44e3c0); 3 (0x446a31) TakeChatMessages; 4 (0x446c39);
  5 nothing; 6 (0x446c9a). The common part 0x446e51..0x447c47 (about 950
  instructions; a second jump table at 0x447c64 on 0x448960's result)
  refreshes the list views (SetCellText 0x4245c0, SetCellTextColor
  0x424780, SelectLine 0x425090), the static texts (0x41c810 with
  CGraphicsData::TextAddress 0x5faaa0) and calls the page helpers
  0x447c80, 0x447f00, 0x4482d0, 0x448d20, 0x449b40, 0x44aeb0.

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
