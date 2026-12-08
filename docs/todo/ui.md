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
- **CGameSetupDialog::CGameSetupDialog 0x484410: reimplemented in c3
  (ui/game_setup_dialog_construct.cpp, S3RE_HOOK_UNVERIFIED; no tests yet
  (b3)).** Write a scene test like GameLaunchConstruct_* (every callee a
  recording stub, the n-th stub throwing to check the unwind map) and run
  it; then S3RE_HOOK / verified. The analysis it was written from: thiscall (graphicsData, drawThread, sharedData, flag,
  mostDerived) ret 0x14, EAX = this; model: game_launch_dialog_construct.cpp
  (same kit, same unwinding style). funcinfo 0x6789e0, 114 states.
  - Frame (ebp = esp+0xe0 after the prologue): this ebp-0x64, base flag
    ebp-0x6c; strings S18 (ebp-0xc8 = esp+0x18), S28 (ebp-0xb8), S38
    (ebp-0xa8); a local WCValOrderedVector<String> at esp+0x48 (ebp-0x98;
    capacity ctor 0x428c10 (10), length +0x14 = 0, grow +0x18 = 5, vtable
    0x655440; destroyed at the end inlined: bare vtable 0x655454, each
    element's refcount via 0x409e50 / deallocate 0x486920, block freed
    0x61e4ef); a string pointer ebp-0xcc (esp+0x14: the by-value string of
    CEditControl, later the CLock); a CPlayer temporary ebp-0x60
    (esp+0x80); every local string's allocator byte is the never-written
    stack byte esp+0x13 (ours: any byte, as the other constructors).
  - Most derived: vbptrs +4 = 0x65810c, +0x3c = 0x658104, CScreenElement
    0x415610 at +0x32e4 (state 0). GuiImagePointer 0x5fac70 (0x2000d);
    CDialog({0,0,800,600}, image, 0) 0x427850; +0xc0 = drawThread, +0xc4 =
    sharedData, +0xc8 = graphicsData (state 1).
  - Members, ScaleBy4 0x44c450(x, y, r, b) each, in order (state after):
    CStaticText id 0x41c680 +0xcc (78,8,129,14; 0x900ed, 0x24) 2; +0x110
    (63,20,93,26; 0x90034) 3; CEditControl 0x418820 +0x154 (95,20,152,26;
    string("" 0x7a7868, -1) by value via 0x401a10, 1) 5 (state 4 = the
    by-value string); text id +0x1e4 (5,34,95,40; 0x900e0) 6; CImageButton
    0x41abe0 +0x228 (80,42,95,49; 0, 0x20015, 0, 1, -1, 1) 7; text id
    +0x2a8 (5,42,35,48; 0x90036) 8; CStaticText (string) 0x41c3e0 +0x2ec
    (37,42,80,48; the global string 0x7a96a8, 0x24) 9; text id +0x330
    (5,50,35,56; 0x90037) 10; S18 = string(string(0x69f264)) (states 11,
    12, 13, the BuildEmptyText pattern), CStaticText +0x374 (37,50,95,56;
    S18) 17, S18.erase(0,npos) inlined, state 16, S18._Tidy(true); text id
    +0x3b8 (5,58,35,64; 0x90039) 18; CDropdown 0x421c90 +0x400
    (37,58,95,64; 1) 19; text id +0xa8c (143,84,173,92; 0x9012f) 20;
    CDropdown +0xad0 (175,84,195,92; 1) 21; CTextButtons 0x41b640
    (rect, text, 1, 0x20001, 1) +0x115c (170,112,195,118; 0x9013e) 22,
    +0x11f0 (170,124,195,130; 0x9013f) 23, +0x1284 (170,130,195,135;
    0x90140) 24, +0x1318 (170,104,195,110; 0x90160) 25, +0x13ac
    (170,118,195,124; 0x90162) 26; text id +0x1440 (5,74,95,80; 0x900e1)
    27, +0x1484 (5,82,35,88; 0x9003a) 28; CDropdown +0x14c8 (37,82,95,88)
    29, +0x1b58 (37,90,95,96) 30; text id +0x21e4 (5,105,95,111; 0x900e2)
    31, +0x2228 (5,113,64,119; 0x9003b) 32; CUpDown 0x422830 +0x2270
    (66,113,78,119; 1, 20, 1) 33; text id +0x24b4 (5,121,64,127; 0x9003c)
    34; CUpDown +0x24f8 (66,121,78,127; 1, 20, 1) 35; text id +0x273c
    (5,129,64,135; 0x9003d) 36; CUpDown +0x2780 (66,129,78,135; 0, 20, 1)
    37; text id +0x29c4 (143,34,195,40; 0x900e3) 38; CListView 0x423540
    +0x2a08 (143,42,195,83; 5, 24, 1) 39; CTextButtons (rect, text, 0,
    0x20001, 1) +0x2fc4 (140,139,165,145; 0x9003f) 40, +0x3058
    (170,139,195,145; 0x9003e) 41. (Check each rect's argument order
    against the asm: pushed right to left as (x, y, r, b).)
  - Functors {vtable, this, member, 0, 0}: +0x30f0 0x658100 0x486ea0;
    0x6580f8: +0x3108 OnChooseMap 0x4878b0, +0x3120 0x487030; 0x6580f0:
    +0x3138 0x4882b0; 0x6580f8: +0x3150 OnOk 0x488300, +0x3168 0x4882e0,
    +0x3180 0x487d50, +0x3198 0x4871f0.
  - Fields: +0x31b0 = 0, bytes +0x31b4/+0x31b5 = 0, +0x31b6 = +0x31b7 =
    flag (arg 4, byte), +0x31b8 = 1, +0x31bc = 0, bytes +0x31c4/+0x31c5 =
    0, +0x31c8 = +0x31cc = 0, +0x31d0 = 1, +0x31d4 = +0x31d8 = 0, +0x31dc
    = 2, byte +0x31e0 = GameConfig::HasAmazons 0x413bd0 (ecx 0x7a7af0),
    bytes +0x31e1/+0x31e2 = 0, +0x31e4 = 60; int vectors +0x31e8 / +0x3204
    (0x437730(10), +0x14 = 0, +0x18 = 5, vtable 0x656b58; states 42, 43);
    strings +0x3220 (state 44), = string(string("")) (45, 46; 47 after),
    +0x3230 the same (48..51), +0x3240 = GameConfig::String14 0x412120
    (assign substr, 52); byte +0x3250 = 0; WCSkipNonTempBase 0x60b9f0(3, 8,
    0) at +0x3254, +0x3254 = 0x6580d4, string_default 0x407880 at +0x32d0,
    +0x3254 = 0x6580b8 (53); dialog vtables +0 0x6580b0, +0x38 0x6580a4,
    element 0x658020, vtordisp displacement - 0x32e0; local vector (54).
  - 0x485137: if flag or !sharedData+0x15c (online): +0x31bc = 1.
    If the game name's last char (inlined operator[] with _Freeze) is 's',
    gameName = gameName + "' game" 0x69f25c (string_concat_cstr 0x401c70
    into S18, assign, inlined erase, _Tidy; states 55, 56), else + 0x69f254
    (57, 58). new(0x134) CMapFile(0) 0x4a5a70 -> +0x31b0 (state 59 while
    allocating); null -> Win32::ThrowOutOfMemory 0x610960 (ecx 0x699514,
    edx 0x69e7e4, line 0xa94). Element slot 6 (+0x18) of the edit's
    element with 1.
  - Dropdown items: per text id, S18 = string(string(string(TextAddress
    0x5faaa0(id, -1)))) (null text: only _Tidy), list.insertAt 0x4148a0
    (length, &S18), S18.erase inlined, _Tidy (5 states per item, 60..109;
    some copies inline _Split / _Tidy instead of calling them). +0x14c8:
    0x9007c, 0x9007d, 0x9007e, SetItems 0x4221d0; +0x157c = +0x1c0c =
    +0x30f0 (the dropdowns' change functors); tooltips 0x418330 +0x14c8
    0x90115, +0x1b58 0x90116; +0x260 = +0x3108, tooltip +0x228 0x90117;
    list.resize 0x40a580(0). +0x400: 0x90043..0x90046, SetItems, tooltip
    0x90118, resize. +0xad0: 0x90131..0x90133, SetItems, tooltip 0x90130.
  - Up-downs: +0x2270 SetValue 0x422b90(2), +0x2324 = +0x3120, its
    element slot 6 (1), tooltip 0x90119; +0x25ac = +0x3180, slot 6,
    tooltip +0x24f8 0x9011a; +0x2834 = +0x3180, slot 6, tooltip +0x2780
    0x9011b. List +0x2a08: AddColumn 0x423ab0 (5, 32, 0, 0),
    AddColumnWithTextId 0x423d30 (0x900cd, 6, 76, 38, 0) and (0x900ce, 6,
    76, 38, 0); +0x2ac8 = +0x3138, slot 6 (1); SetColumnTooltip 0x423fe0
    (1, 0x9011c), (2, 0x9011d). +0x3090 = +0x3150, +0x2ffc = +0x3168; edit
    SetMaxLength 0x418e50(32); SetFontType 0x41ca60(7) on +0xcc,
    SetFormat 0x41ca50(0x25) on +0xcc, SetFontType(7) on +0x1e4, +0x1440,
    +0x21e4, +0x29c4; +0x1194 = +0x1228 = +0x12bc = +0x13e4 = +0x3198;
    tooltips +0x115c 0x90141, +0x11f0 0x90142, +0x1284 0x90143, +0x1318
    0x90161, +0x13ac 0x90163.
  - AddChild 0x416f10 on +0x38 (null-checked ElementOf for controls with
    a vbptr): +0xcc, +0x1e4, +0x228, +0x2a8, +0x2ec, +0x330, +0x374,
    +0x3b8, +0x21e4, +0x2228, +0x2270, +0x24b4, +0x24f8; ShowChild
    0x417090(+0x273c, !byte +0x31b7), ShowChild(+0x2780, !byte +0x31b7);
    +0x29c4, +0x2a08, +0x2fc4, +0x3058. Then CLock(GetLock 0x4672d0 of
    sharedData) 0x60da00 at esp+0x14 (state 110); if sharedData+0x15c:
    AddChild +0x115c, +0x11f0, then GetOwnPlayer 0x5dd3b0 of
    sharedData+0x160 into esp+0x80 (111), Folded_GetMember8 0x451100 != 0,
    ~CPlayer 0x5da200 (110); if so AddChild +0x1284. AddChild +0xa8c,
    +0xad0; if HasAmazons AddChild +0x1318; AddChild +0x13ac, +0x115c
    (again); ~CLock 0x60da20 (54); AddChild +0x400, +0x1440, +0x1484,
    +0x1b58, +0x14c8, +0x110, +0x154. ApplyTeamSetup 0x48a150,
    UpdateControls 0x488dc0; the local vector destroyed inlined (states
    112, 113).
  - The unwind map (state: to, action) is in the funcinfo; dumped by
    reading 0x678a00 (8-byte entries) and the funclets 0x63dd40..0x63e29a:
    members as listed (dtors: CStaticText 0x41c580, CEditControl vbase
    0x421f30, CImageButton 0x41e270, CDropdown vbase 0x4816d0,
    CTextButton 0x439520, CUpDown vbase 0x486930, CListView 0x441700, int
    vectors 0x437570, strings 0x401b60, skip list 0x499150, local vector
    0x409d50, CLock 0x60da20, CPlayer 0x5da200, WCSkipNonTempBase
    0x423a10 for state 112 on esp+0x48); local strings by _Tidy_free
    0x401d20 or ~string 0x401b60.
- Reimplemented in b3-part7 (S3RE_HOOK_UNVERIFIED); tests written, not
  run yet for CanStartGame (GameLaunchCanStart_* and the spec
  CGameLaunchDialog_CanStartGame) and Validate (GameSetupValidate_*, no
  spec yet) and FillSaveGameList (LoadGameSaveList_*, c6, no spec):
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
(game_setup_read_controls.cpp) and CFTPSession::OnStatusCallback 0x619560
(win32_internet.cpp), both `S3RE_HOOK_UNVERIFIED`: their S3RE_TESTs and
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
  CGameSetupDialog::OnChooseMap 0x4878b0 (ui/game_setup_choose_map.cpp),
  then CGameLaunchDialog::UpdatePlayerList 0x48fb30
  (ui/game_launch_player_list.cpp; 0x49f540, named
  Dirk::CPlayer::RequestedRace, is called there on GameSettings as the
  setup count: check and rename).
  All three build their string temporaries without unwinding them (as
  msvc6/string.h describes); allocator bytes ours 0 where the original's
  are frame garbage (OnChooseMap's chunk-3 strings copy the chunk
  pointer's low byte like the original). Next: run the tests; emulator
  specs for all three.)
- (Done in b3-part4, second pass, unverified with tests not run:
  CMenuSharedData constructor 0x466dd0 / destructor 0x467070,
  net/menu_shared_construct.cpp / menu_shared_destroy.cpp, specs in
  specs/net.py. Third pass: CConsoleThread::CConsoleThread 0x4043d0,
  framework/console_thread_construct.cpp (a naked entry thunk copies the
  200-byte uninitialized stack buffer the original turns into
  g_gameFolder), and CGameSetupDialog::OnOk 0x488300,
  ui/game_setup_ok.cpp; specs in specs/framework.py and specs/ui.py. When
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
