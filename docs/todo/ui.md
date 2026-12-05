# Backlog: UI controls (Dirk\dialog.cpp)

- **The rest of dialog.cpp (wip/dialog-r8 left 83 rows; wip/dialog-r9
  did 27 more).** Round 8 verified 64 small and medium members with the
  in-process kit `src/s3re/game/ui/member_test_kit.h`; round 9 the Watcom
  vector copies (ui_list_vectors.cpp), AddChild / RemoveChild / PushModal
  / PostCommand (ui_group_children.cpp), the five image Draws
  (ui_image_draws.cpp), CColumn / CLine constructors (ui_list_parts.cpp),
  SetCellTextColor, Dialog::Shutdown and wstring assign(n, ch) /
  operator+. Still open, roughly by effort:
  - The GDI text Draw functions (CStaticText 0x41ca70, CListBox 0x41f700,
    CTextButton 0x41b980, CEditControl 0x419b80, CTextView 0x4212b0,
    CVScrollBar 0x41e580), CScreenElement::GetClippedDC 0x415cd0 (GetDC,
    CreateRectRgn, SelectClipRgn, DeleteObject, each with a VERIFY that
    builds std::string temporaries and throws a CWin32Error),
    Dialog::Init 0x416190 / GetLineHeight 0x4168d0, CTextView::Reflow
    0x420eb0, CEditControl::ScrollToCursor 0x419630 / OnChar 0x419280 /
    OnKeyDown 0x418fe0: use the fake GDI (test/fake_gdi.h, emu.py's GDI
    probes; DeleteObject is probed since wip/dialog-r9).
  - The constructors still open (wip/listview-r10 did CDialog,
    CProgressBar, CUpDown, CListView and CVScrollBar in
    ui_control_constructors.cpp, CListView's other members in
    ui_list_view_*.cpp): CEditControl 0x418820, CStaticSurface 0x41dd60 (and
    ~CStaticSurface 0x41dea0), CListBox 0x41ea20, CTextView 0x420510,
    CDropdown 0x421c90. Their unwind actions destroy the parts built so far
    when a later constructor throws; reproduce them as
    ui_control_constructors.cpp does (a volatile state and one __finally,
    unwound in the original's order; the frame handler's `mov eax,
    FuncInfo` leads to the unwind map with the states and their actions),
    and compare them in-process with a stub that throws a game exception
    (its Effect calls Win32::ThrowOutOfMemory). The older constructors in
    controls.cpp (CControl, CButton, ... CScreen) still have no unwinding
    (known-differences.md).
  - CListView::OnScrollBarMoved 0x4271e0 is a function start missing from
    the lists (re/ui_classes.md); adding it to re/extra_functions.tsv
    changes every spec fingerprint, so do it together with another
    harness change.
  - wip/dialog-r10 did the GDI text code (ui_text_draws.cpp,
    ui_dialog_fonts.cpp, ui_text_reflow.cpp, ui_edit_text.cpp). Still open
    there: CVScrollBar::Draw 0x41e580 (x87 thumb position, CSurface::Lock and a
    catch(...) that unlocks and rethrows: needs a decision how to rethrow a
    game exception from our code), Dialog::Init 0x416190 (GameConfig font
    face and heights, the HFONT vector insert 0x428d10, DebugLog).
  - Rename CStaticText's fields `font` (+0x3c, the DrawTextA format) and
    `style` (+0x40, the Dialog font/colour index), see re/structs.md;
    postponed in round 10 (controls.cpp is shared with listview-r10).
  - 0x421260 is a function start missing from re/functions.csv (after
    DirectX::CSurface::ReleaseDC 0x421210: sets +0x400 of a text view,
    calls the functor +0xb4 and Invalidate; probably CTextView::SetFirstLine).
  - CListView: CreateCell 0x425ca0, LayoutLines 0x4252c0, LayoutCells
    0x4258f0, SetSelection 0x426f60, OnLButtonDown 0x4268d0, OnMessage13
    0x426bb0, AddColumn(WithTextId) 0x423ab0/0x423d30, AddLine, RemoveLine,
    RemoveColumn, OnCellClicked, SetCellText/Image/Frame (each has its own
    variant of the inlined Watcom operator[] check: some call IndexCheck
    0x429180, some resize through 0x429940 instead of 0x429a80; copy each
    variant exactly, see ColumnIndex in ui_list_view_cells.cpp).
  - The constructors (CEditControl, CStaticSurface, CVScrollBar, CListBox,
    CTextView, CDropdown, CUpDown, CProgressBar, CListView, CDialog): their
    unwind actions destroy the constructed bases when a later constructor
    throws (CDialog 0x427850: the CScreenElement virtual base); a
    __try/__finally per step reproduces it (as NewObject in
    ui_list_parts.cpp does for operator new + constructor).

- **wip/dialog-r11 did** the CStaticSurface / CEditControl / CTextView /
  CListBox / CDropdown constructors (with unwinding) and ~CStaticSurface
  (ui_text_control_constructors.cpp), CVScrollBar::Draw and
  CDialog::FillBackground (ui_surface_draws.cpp; catch (...) as an SEH
  filter, known-differences.md), Dialog::Init (ui_dialog_init.cpp), the four
  missed scroll callbacks 0x41e410 / 0x41f6b0 / 0x421260 / 0x4271e0
  (ui_scroll_callbacks.cpp, re/extra_functions.tsv), CTextButton::SetText,
  and renamed CStaticText's fields to `format` / `font_type`.
- **wip/dialog-r12 did** the rest of dialog.cpp: CEditControl::SetTextW /
  SetMaxLength (ui_edit_setters.cpp), CGroupControl::SetEnabled and
  CDialog::OnKeyDown (ui_dialog_focus.cpp), CListBox::SetItems / AddItem,
  CDropdown::SetSelection / SetItems, CProgressBar::SetProgress
  (ui_list_items.cpp), CTextView::SetText / AppendLine
  (ui_text_view_text.cpp), ~CListBox / ~CDropdown / ~CListView
  (ui_list_destructors.cpp), the CStaticText setter renames (SetFormat /
  SetFontType), CDrawThread::OnStart (graphics/draw_thread_start.cpp) and
  Dirk::CTeam's slot members 0x4a0890..0x4a0af0 (game_team_slots.cpp).
  Left near them: 0x4a1000 (WCValOrderedVector<ushort>::insertAt) and
  0x4a1350 (a ushort vector copy) for a Watcom batch, 0x4a1240 (a
  wide-string helper, std::wstring::assign 0x428400), and
  Net_sub_49f4c0..0x49ff00 (nethelp.cpp: GamePlayerSetup members, some
  network-bound).
- **Credits screen, what is left (libs-r11).** Done: the whole screen
  (ui/credits_*.cpp; CreditsView::Init since libs-r11). Left:
  nothing to reimplement: cmy::impuls::Now 0x59f2b0 is
  a `jmp [GetTickCount]` forwarder (Detours can't hook it, nothing to
  reimplement). The ProtectCD_RunEmbeddedCheck rows in
  cpp_exo_text__diverses.h are junk-code obfuscated copy protection, left
  as they are (CLAUDE.md: reimplementing exactly is allowed, not done).

- **The rest of netdialogs.cpp (wip/netdialogs-r15, -r16).** Done: CLMPlayerdata,
  the nethelp keys (CRequestType, CAnnounceType, CExecuteType,
  CAcknowledgeType), NetPendingPacket, CEventFile ctor/dtor
  (net/net_help_types.cpp); GameSettings' network members
  (ui/game_settings_net.cpp); the Menus::CDrawThread result handlers and
  small members and the CDrawer small members (ui/menu_thread_members.cpp);
  small dialog members (ui/menu_dialog_members.cpp); the destructors of
  CMessageBox, CCreditsDialog, CreditsView, CGameStatsDialog,
  CCampaignEndDialog, CBriefingDialog, CLoadGameDialog and CConnectionDialog's
  deleting destructor (ui/menu_dialog_destructors.cpp);
  WCOrderedVectorBase::base_find_from 0x499da0 (watcom/sorted_find.cpp).
  r16: the bigger dialogs' destructors (~CCampaignDialog, ~CConnectionDialog,
  ~CMapSelectDialog, ~CGameSetupDialog, ~CMainMenu, ~CNationSelectDialog,
  ~CGameLaunchDialog: ui/menu_dialog_destructors_large.cpp), Menus::CDrawThread's
  constructor and destructor (ui/menu_draw_thread_lifetime.cpp),
  CLoadGameDialog::FillList (ui/load_game_dialog_members.cpp),
  CListViewFunctor::Invoke (ui/list_view_functor.cpp), the index fixes
  0x499700 / 0x499840 (watcom/lobby_record_vectors.cpp), the <int, String>
  dictionary's insert 0x499270 (watcom/skiplist_base.cpp).
  Still open, roughly by effort:
  - The dialog constructors (1..9 KB each: controls, texts, functors;
    use NewObject-style unwinding): CLogonDialog 0x438d70,
    CNationSelectDialog 0x476f10,
    CCampaignDialog 0x478b90, CBriefingDialog 0x479de0, CLoadGameDialog
    0x47a320, CConnectionDialog 0x47bf20, CMapSelectDialog 0x47fea0,
    CGameSetupDialog 0x484410, CGameLaunchDialog 0x48b8d0, CGameStatsDialog
    0x491820, CCreditsDialog 0x4923d0, CMessageBox 0x4927e0.
  - Menus::CDrawThread's large members: OnStart 0x4932e0, Update 0x493880
    (a S3RE_PASSTHROUGH in tooling/savegame_start.cpp: replace it there
    with care), OnResultMessage 0x494260, SetActualScreen 0x494550,
    OnMainMenuResult 0x494990, OnGameLaunchResult 0x4955b0, OnGameEnded
    0x496190, PromptForCD 0x497040; CDrawer::InitSurfaces 0x497ef0 (its
    tail 0x49859c is a false start), SetCursor 0x4986b0 (a catch(...)
    that unlocks the surface and rethrows), PlayVideo 0x4988d0.
  - The dialogs' other members: CMainMenu CheckSerialNumber 0x476920
    (reimplement exactly,
    never quote the blacklist), CCampaignDialog::OnStartMission 0x479a30,
    CBriefingDialog::Draw 0x47a0c0, the CLoadGameDialog list fillers
    0x47ad90 / 0x47b1d0 / OnEntryChosen 0x47a860, the CConnectionDialog
    members 0x47db90..0x47f480, the CMapSelectDialog members
    0x481ae0..0x484260 (but GetSelectedMap), the CGameSetupDialog members 0x486ea0..0x48abd0,
    the CGameLaunchDialog members 0x48c590..0x4912d0.
  - GameParams.cpp..LobbyDialogs.cpp: done in r18-part1
    (GameSettings::ApplySlotInfo 0x437080, Lobby_AskSerial 0x439540,
    Lobby_ForgetLogin 0x4399d0). Not in the inventory at all: 0x439c20
    (a member right after Lobby_ForgetLogin: TextAddress 0x9010d, the
    lock, CEditControl::GetText, calls 0x43a130) and 0x439f30 (push 1;
    call Lobby_ForgetLogin; ret 4); add rows for them.
  - Done in netdialogs-r17: CLoadGameDialog::OnTabButton, PlayerIdForRow,
    Play/StopBriefingAudio, the <int, String> iterator's value, CMessageBox::OnOk,
    CMainMenu::OnCredits, Lobby_ShowMessage90159 0x439f40, CDrawer::StopVideo,
    CMapSelectDialog::GetSelectedMap, CMainMenu::OnHelpButton.

## Network thread and session leftovers (net-r15, net-r16)

- Dirk/Net.cpp, MenuNetThread.cpp, nethelp.cpp and the console/startup
  leftovers of the "net" round group (`python tools/round_groups.py net`)
  are still `classified`: 89 functions after round 16 (done in r16:
  GamePlayerSetup's chat line, keys and SendSetup
  (net/net_player_setup_chat.cpp), Record8Vector_FixIndex 0x4729a0,
  CNetBounceThread's constructor and Step (net/net_bounce_thread.cpp),
  CNetThread::SetTimesFromPing 0x46f100, CNetSession::OpenGame 0x46ff80,
  Menus::CNetThread::OpenConnection 0x4602d0 / SelectSession 0x460420).
- **Needs a whole-game replay (cleanup phase):** CNetBounceThread::Step
  0x46f6f0 is registered S3RE_HOOK_UNVERIFIED (in-process test
  NetBounceThread_MatchOriginal and emulator spec CNetBounceThread_Step
  pass; it is the single-player command echo, so a replay against the
  original, also with -record / -play, must confirm it before it is
  switched to S3RE_HOOK). Its OnStart 0x46f6a0 is a tail jump to
  CNetThreadBase::OnStart (trivial).
- Still open on the simulation's path: the combined step 0x46dc60,
  PlayEventsFromFile 0x46b080 (identified), 0x46de70, 0x46e290, 0x46b270
  (the transfer), CThread::Execute 0x60e2d0.
- Skipped for a reason: Net_sub_4718b0 (CNetSession: sends the game
  setup; its 0x141e0-byte stack message leaves byte 7 of every 0x18-byte
  entry uninitialized and sends it); CEventFile::Open 0x49db10 (MSVCIRT
  fstream calls, throws by value); CNetSession::vf04 0x470980 (a catch(...)
  that logs and rethrows); Menu_sub_463510 (WCBareVectorBase<
  CRunningSession>::resize: inlined string copies whose allocator byte is
  a stack leftover); Net_sub_471a60 (two local Watcom vectors and a skip
  list walk); Net_sub_49fbc0 (reads the player data through a 0x400-byte
  stack buffer, inlined std::string assign / erase: doable with the scene
  kit).
- CNetSession::CNetSession 0x46f9c0 builds its strings at +0x108/+0x118
  with an allocator byte read from an uninitialized stack byte (like the
  CPlayer() allocator bytes): decide how to treat it before replacing it.
- 0x470170 (CNetSession reset under the console lock) has a
  catch(CException*)-style handler that deletes the caught object and goes
  on: needs the catch type from its EH funcinfo (0x63b1e8) and an SEH
  filter like CNetThread::Step's.
- **Lobby screens, what is left (lobbydialogs-r15, -r16).** Done in r15:
  the lobby record vectors (watcom/lobby_record_vectors.cpp), CLobbyManager's
  small members (ui/lobby_manager_members.cpp), the lobby screens'
  destructors and deleting destructors (ui/lobby_dialog_destructors.cpp,
  msvc6/deleting_destructors.cpp), CSiedlerMainWindow's constructor,
  destructor, Create and GetWindowClass (framework/main_window_members.cpp),
  CLMGameDescription's constructors (net/lobby_game_description.cpp),
  Folded_GetMember8 0x451100 and the string compare 0x441690. Done in r16:
  CLMGameDescription::GetName 0x450590 (net/lobby_game_description.cpp);
  CLobbyManager::UnlinkGameGroups 0x454c20, GetSelectedText 0x4575f0,
  JoinStateGroup 0x452160 and the entry record LobbyKeyedText 0x458060
  (ui/lobby_manager_members.cpp); CLogonStatusDialog::Close 0x43aa30 and
  RunDownloadDialog 0x43bed0, CCreatePlayerDialog::GetTexts 0x43c460,
  CCreateGroupDialog::GetTexts 0x43e2c0, Lobby_ClearSerial 0x43abc0
  (ui/lobby_dialog_members.cpp).
  Left (Dirk/LobbyDialogs.cpp .. Dirk/LobbyManager.cpp), all large: the
  dialog constructors (CLogonStatusDialog 0x43a5a0, CCreatePlayerDialog
  0x43bf90, CDownloadDialog 0x43cad0, CCreateGroupDialog 0x43d9a0,
  CLobbyDialog 0x43e800 and its destructor 0x441850, CLobbyManager
  0x4506c0), the poll/update loops (CLogonStatusDialog::OnPoll 0x43adb0,
  CLobbyManager::Update 0x4532f0, EnterState 0x451160, 0x455340), the
  CLobbyDialog members 0x4424a0..0x44c020 (list refreshes, chat commands,
  button handlers), the CChatMessage vector insert 0x458ad0 and the
  Lobby_sub_* rows 0x43a130 (the log-on: two dialogs built with operator
  new and catch frames), 0x43b488, 0x43b6ec, 0x452510, 0x4542c0, 0x454780, 0x454db0 (builds and sends a
  button handlers) and the
  Lobby_sub_* rows 0x43a130, 0x43b488, 0x43b6ec, 0x43c670, 0x43d1e0,
  0x43e510, 0x452510, 0x4542c0, 0x454780, 0x454db0 (builds and sends a
  CLMGameDescription through many empty string temporaries), 0x4564a0,
  (0x43c670 / 0x43e510, the create-player / create-group OK functors, and
  CDownloadDialog::OnPoll 0x43d1e0, done in r18-part1; 0x4570f0 MergeGroupLists, 0x457790 GetSelectedStrings and 0x457330
  MoveSelection, 0x444580 Lobby_ToUpperCopy and 0x447c80
  CLobbyDialog::FillGroupList were done in lobbydialogs-r17). Most build or read UI
  control trees and the lobby client's state: they want the member test
  kit with many callee stubs, or a whole-lobby runtime check (no
  recording covers the lobby yet).
- **Menu / net leftovers after r18-part3** (done in r18-part3:
  0x4676e0, 0x467c80, 0x460e80, 0x461c00, 0x46b270, 0x46b5d0, 0x46b940,
  0x46bd40, 0x46c170, 0x46c3d0, 0x46c6e0, 0x458ad0). Left, all doable with
  the member test kit, only out of time: CMenuSharedData::RequestCreateSession
  0x467900 and RequestJoinLobbyGame 0x467e00 (SetEvent through the IAT
  0x6550d4 and a Win32 error throw 0x610de0 on failure: the test needs an
  IAT patch; an inlined string operator= that equals assign(x, 0, npos)),
  RequestOpenConnection 0x467390 (inlined vector operator[] on the
  shortcut list), OpenSession 0x4605f0 / CreateSession 0x4611e0 / 0x461f60
  (try/catch of CDirectPlayException*; their tails are in
  re/false_starts.tsv), Window_sub_45dff0 and the lobby manager's 0x455340
  / 0x4564a0 (Menus::CNetThread::Step 0x45f4c0 and CFTPThread::Main
  0x465520 done in r21-part1).
- **Left of round 18 part5 (r18-part5, time):** done there: netsession
  EnumSessions 0x5bbd60, GetPlayers 0x5bbfe0, CollectSession 0x5bc310,
  OnDestroyPlayer 0x5bcad0, CTCPConnectionShortcut 0x5bacb0 (all in
  framework/directx_netsession_game.cpp's scene test) and
  GamePlayerSetup::ReadNetPlayerData 0x49fbc0 / TakePlayer 0x49ff00
  (ui/game_player_setup_net_data.cpp). Not started: the netdialogs.cpp
  dialog constructors and handlers of the part5 list (0x47bf20 ..
  0x497040), CheckLobbyConnection 0x490f30 (two recursive locks, several
  locals built from "" with an uninitialized allocator byte [esp+0xf],
  the 0x900a7 text through 0x5faaa0, message box 0x412380 on 0x7a7af0,
  a post through 0x416140), CLobbySession's constructor 0x5c4930,
  Login 0x5c50a0, GetLobbyServer 0x5c5730 (catch(...) with a returned
  WCValSortedVector<CLobbyServer>), SendChatMessage 0x5c62b0. Test hint:
  in the netsession scene the players' names must be valid strings
  (their operator< 0x5c0fa0 copies them), see GetPlayers' Invoke.
- r18-part2 (2026-12-04) did 0x450e60 CLobbyManager::Start, 0x454db0
  UpdateGameGroup, 0x443340 ShowLobbyMessage, 0x442c90 JoinGroupAt,
  0x442fb0 CreateGroup, 0x4424a0 OnZoneButton, 0x44aba0 OpenPrivateChat,
  0x447f00 CLobbyDialog::SetZone, 0x444b40 OnOptionBox (pattern for
  dialogs whose fields lie past the kit buffer: a static dialog block
  outside it, fakes that record string arguments field by field without
  the allocator byte and padding). Left for lack of time: 0x441850,
  0x4427e0, 0x4435f0, 0x443de0, 0x444710, 0x444f50, 0x445700, 0x446270,
  0x4482d0, 0x4489d0 (decodes an image; its catch handler 0x448b9e..0x448d1f
  lies inside it), 0x448d20, 0x449b40, 0x44a590, 0x44aeb0, 0x44bb50,
  0x44c020, 0x4506c0 (CLobbyManager's constructor), 0x451160, 0x452510,
  0x4532f0, 0x4542c0, 0x454780.
- r18-part4: `NetThread::status_steps` (+0x380, net/net_thread_layout.h)
  holds each player's average ping (CNetThread::OnPingTimeReceived
  0x46ec90 writes it; PostStatus reports it): rename it to
  `average_ping` with its users.
- r19-part2 did 0x4506c0 CLobbyManager's constructor, 0x43bf90
  CCreatePlayerDialog's constructor, 0x44c020
  CLobbyDialog::LayoutColumns, 0x44bb50 CLobbyDialog::LayoutChatZone and
  0x444710 (std::string::equal_cstr). 0x4447a0, right after 0x444710, is
  a missed function start (a CLobbyDialog member with an EH frame, reads
  +0x5dfc, SetText on +0x2a5c): add an inventory row.
- **Missing inventory rows (r19-part4):** 0x475e70 (the main menu's LAN
  button functor, folded by Ghidra into 0x475e40) and maybe 0x4760b0
  (Internet) need their own rows.
- **Left of round 19 part3 (r19-part3, time):** done: CheckMapChecksum
  0x45dff0, CLobbyManager::CreateGame 0x4542c0 / HostGame 0x454780
  (scene tests with recording fakes for SwitchGroup / ChangeState /
  CreateGameGroup / the group vector calls: reuse them for the rest).
  Not started: CLobbyManager 0x451160 (EnterState), 0x452510, Update
  0x4532f0, 0x455340, 0x4564a0; Menus::CNetThread vf09 0x45f4c0,
  OpenSession 0x4605f0, CreateSession 0x4611e0, 0x461f60 (with its catch
  continuations, re/false_starts.tsv); CFTPThread 0x464a10 / 0x464df0 and
  0x465520. All large with EH frames; only out of time.

- Round 20 reports: functor targets without inventory rows 0x48d930,
  0x48d9e0, 0x48ddf0, 0x48c530, 0x48c540, 0x47df70, 0x47efd0
  (netdialogs); emulator specs for Menus::CNetThread CreateSession
  0x4611e0 / OpenSession 0x4605f0; an in-process test for
  CLobbyManager::Update 0x4532f0 (then verified); the thunk 0x40a790
  (CConsoleThread::vf04_subd8_thunk) is still `identified`; g_config
  fields `byte150`, `random_race_amazons`, `dwords120` need names.
- `s3re_launcher --test` silently ignores a long filter (~300 characters,
  17 parts) and runs every test (round 20).
- Round 21 part 1: menu_shared_layout.h +0x13c `lobby_player_name` is
  used as the player name and +0x14c `player_name` as the password
  (rename); functor targets 0x475e70 (LAN button) and 0x4760b0 have no
  inventory rows; Menus::CNetThread::Step 0x45f4c0 doesn't mirror the
  original's unwinding; the r18-part5 bullet here and the known-differences
  leftovers list still name 0x45f4c0 / 0x465520 as not started (stale).
