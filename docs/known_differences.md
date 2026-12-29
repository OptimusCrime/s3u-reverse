# Known differences from the original

Reference (until 2026-12-28 part of the backlog): where our code knowingly does something else than S3.EXE, and why
that is accepted. None of it changes a game that runs normally: they are bytes nobody reads, the order of clean-up while
the program ends with an error, and bugs of the original that valid data never reaches. What is still open is in
`docs/todo/`.

They are grouped by the decided rule they fall under (`docs/reimplementation_notes.md`); the details are at each
function (comment, inventory notes). A new one: add the function to the matching group in one line.
Much of it speaks of the 32-bit build, where our functions are compared one by one with the original's. The 64-bit builds
unwind with standard C++ (`docs/portable_plan.md`), and with the clean-up (`docs/cleanup_plan.md`) the groups about
allocator bytes and leftover registers disappear.

## Differences with a reason of their own

- **AI::SendPrioritizeSite 0x58e510 (`ai_prioritize_site.cpp`; the only one that could change a game):** a computer
  player in need of stone asks for priority for its stonecutters' sites with a message of which the original never writes bytes 3,
  6 and 7; the receiver (ExecuteCommands 0x53a608) takes byte 6 for the player and does nothing unless that is the site's owner. In
  the original it is a leftover of an earlier call on the stack. Observed 2026-12-11 (`tools/check_spells.py`, four
  runs, player 1's emergency): 0, so nothing happened. The 64-bit builds always send 0; the 32-bit build sends what lies there.
  Should another value be common in some situation of the original, the site would get priority there and not in ours.

- **CLogicThread::Step 0x53db30 in the game's own F12 fast-forward
  (wip/logic-r8, logic_step.cpp):** at the step where the countdown reaches
  0 the original tests its "signalled" local, which that branch never
  writes: it still holds the result of the last wait of an earlier step
  (the same stack slot; only a call made by CGameThread::Main between two
  steps, e.g. OnActivate after an Alt+Tab, could overwrite it). Ours keeps
  the last wait's result in g_lastSignalled, which equals the original's
  unless such a call reused the slot. Single player only (F12 is refused in
  multiplayer).

- **Updates from a lobby server (portable program, 2026-12-28):** an update is a Windows program that changes S3.EXE. The original starts it
  at its next start; our program downloads it as the original does, but never starts it (as with the original's `-nopatch`).

- **Choosing a team by clan (`FindTeamForClan`, clean-up, 2026-12-29):** when a player of the same clan has no team
  yet, the original never leaves its loop (the game hangs); ours goes on to the free teams.

- **Lists of the lobby and of the network menu (clean-up, 2026-12-29):** the original's list grows by an empty entry when
  an empty list is read at some index; most of ours read an empty value and leave the list as it is.

- **Out of memory (clean-up, 2026-12-28):** ends the program with `std::bad_alloc` instead of the original's own
  "out of memory" exceptions with file and line.

- **ProtectCD_RunEmbeddedCheck 0x5b2f70 (s5):** when GetVersionExA fails
  (never with the correct size) the original reads the platform id from
  uninitialized stack; ours from a zeroed structure. Everything else,
  including every filler GetModuleHandleA / timeGetTime call of the
  obfuscation, is reproduced in order.

- **Exception unwinding not mirrored (only on out-of-memory or other
  fatal paths).** Where a callee throws (in practice only an allocation
  failure, an assertion, or a DirectPlay / Win32 error on the way to the
  error report), the original's EH frames destroy the locals and members
  built so far; these replacements have no unwinding, so the blocks leak
  and, for constructors, the half-built object is not destroyed. Harmless
  (the game ends or the lobby drops the connection); if one is ever to be
  done, then with the pattern of the fixed ones (a `__finally`
  per EH state, in the original's order; `framework::ThrowWithMessage` /
  `ConstructThrownObject` in game/framework/exception_strings.h,
  `protocol::CheckFailed`, the scene kit's heap log to compare frees):
  - constructors: CLobbyManager 0x4506c0 (EH map
    0x637814), CDownloadDialog 0x43cad0 (only state 4's DebugLog
    missing), the CFTPThread
    constructors 0x464a10 / 0x464df0, framework-r12's operator new blocks
    (CGameThread, CMessagedThread::Start, ...), CLobbyClient 0x5dc870;
    CReparseError's block in CPlayerProtocol::ReceivedOpenConnection
    0x605e90 (ours also destroys the message string just before the throw,
    the original while unwinding);
  - locals: CTextButton's text-id constructor's last state (a temporary
    inside the text assignment, only on a failed allocation),
    RefreshSessionLists 0x461f60 / CreateSession 0x4611e0 / OpenSession
    0x4605f0 (exceptions other than CDirectPlayException*), Menus::
    CNetThread::Step 0x45f4c0, CLogonStatusDialog::OnPoll 0x43adb0 (a
    message string alive in its try blocks), TakeStatusMessage 0x452510 (73 EH
    states), UpdatePrivateChatSlots 0x44a590, ProcessStatusMessages
    0x4482d0, OnJoinGame 0x4435f0, OnSendChat 0x443de0, OnPrivateChatButton
    0x444f50, OnPrivateChatSend 0x445700, ShowServerInfo 0x448d20 (its own
    ThrowOutOfMemory is mirrored), FillGameList 0x44aeb0, Refresh 0x449b40,
    CGameLaunchDialog::OnIdle 0x48e180 (funcinfo 0x63f5dc; its in-process
    test makes no stub throw), CLobbyManager::EnterState 0x451160 /
    StartGame 0x455340 / SetOption 0x4564a0 / Update 0x4532f0, the CWin32
    bag's waits 0x60da30 / 0x60dcd0 (their catch (...) that frees the
    handle array is a `__finally`: freed when the outer handler unwinds,
    not before it is searched for; the CTimeout block is not freed if a
    message string constructor throws), GetSubKey's key (closed while
    unwinding, as in the original; if that RegCloseKey also fails, both
    terminate).
  - unwind actions written as exception filters (`__except (Undo(...))`
    returning EXCEPTION_CONTINUE_SEARCH): they run in the search phase,
    before the frames inside are unwound (the original: after them), so
    frees come in a different order when an inner frame also unwinds.
    The rest of `grep -rn "return EXCEPTION_CONTINUE_SEARCH" src/s3re`
    are catch clauses (next item) or log-and-pass filters; check new code
    for the pattern.
  Done (t5, 2026-12-09): CGameLaunchDialog::UpdatePlayerList 0x48fb30
  (map 0x679e08, all 67 states; its test throws from stubs).
  Done (c5, 2026-12-08; tests re-run and passed in t6, 2026-12-09): CLogicThread::OnStart
  0x53c9e0 (EH map 0x67e0d8, all 11 states), CConsoleThread::OnStart
  0x40b3f0 (map 0x66b428, all 25 states incl. the temporaries of each
  assign) and EnterMenus 0x405450 (map 0x62f3c1, 3 states); their tests
  now throw from stubs in some cases (CLogicThread_OnStart_*,
  ConsoleOnStart_*, ConsoleThreadState_*). Also (c5) the
  CSocketAddress text constructor 0x5eca70 (map 0x689960, 11 states; no
  in-process unwind test: only out of memory throws there) and
  CSocketAddress::GetText 0x5ecee0 (map 0x6899d8, 11 states; new tests
  LobbyAddressText_Unwind*, _ltoa throwing), GetLobbyServerNames 0x5dccb0
  (map 0x6872a0, 4 states; no in-process unwind test),
  CLobbyManager::GetSelectedStrings 0x457790 (map 0x6738d0) and
  MergeGroupLists 0x4570f0 (map 0x673858; 4 states each, no in-process
  unwind test), AcknowledgeMessageIds 0x609420 (map 0x68d8f0, 3 states, no
  in-process unwind test), CNetThread::ReportSilentPlayers 0x46de70 (map
  0x676040) and CorrectExecuteTo 0x46d820 (map 0x675fd8; 3 states each, no
  in-process unwind test), CNetSession::GetUsableConnections 0x46fca0 (map
  0x6761d0, 3 states; its test now throws from DPGetCaps),
  CNetSession::ReceiveSetupMessage 0x470e10 (map 0x676478, 5 states; its
  test now throws from RemoteSetup), GameSettings::ResolveTeamRequests
  0x4360e0 (map 0x66f448, 11 states; no in-process unwind test) and
  GameSettings::RemoteSetup 0x4322e0 (map 0x66efb0, 22 states; its test now
  throws from CMapFile::Open), CLobbyDialog::OnChatCommandButton 0x446270
  (map 0x671410, 5 states; no in-process unwind test).
  Done (b2-part4, 2026-12-06): the UI control constructors (CControl,
  CButton, CImageButton, CTextButton both, CAnimatedButton, CScreenGroup,
  CGroupControl, CScreen, CStaticText's text-id constructor;
  `framework::UndoOnUnwind` per EH state, the UiControls tests throw from
  a stub in one case in four), CLogicThread 0x53c5e0 (all 7 states, test
  CLogicThread_Construct*), CTimer::CTimer's CEvent block and location,
  the VERIFY location strings of the ThrowLastError users
  (`framework::DestroyedOnUnwind`: CTimer, CMessageQueue::ProcessMessage,
  CCDAudio::CreateCallbackWindow, DetachModule, CRegistryKey, the main
  window's handlers and cursor, CoInitialize's check, CInternetHandle's
  server answer; the throwers that pass a zero string need nothing).
  Done (b1-part5, 2026-12-06): ThrowIfDDFailed / ThrowIfDPFailed, the
  framework throwers (ThrowOutOfMemory, ThrowWin32Error, ThrowHResult,
  ThrowTimeout, ThrowMMError, ThrowMCIError, ThrowAssertmentFailed), the
  lobby throwers (ThrowDataError, ThrowSyncError, ThrowDataErrorFormatted),
  CPlayerProtocol::CheckIdle, CPlayerIndex::Open / Answer, the filter-
  style unwind actions of directx_netsession_game.cpp (CGameNetSession,
  its player and session lists, CTCPConnectionShortcut),
  directx_netsession.cpp (CConnectionShortcut's names), the lobby message
  constructors (lobby_messages.cpp, CLMGameDescription), the UDP
  senders' NewCopy and the CDownloadDialog block of CLogonStatusDialog
  (lobby_dialog_members.cpp); earlier the
  protocol checks (r21-part4).

- **catch (...) { X; throw; } written as SEH filters:** X runs in the
  search phase, before the frames inside the try block are unwound (in
  the original after them, then the rethrow); the exception itself goes
  on unchanged. Not observable where the frames inside have nothing to
  unwind. Left: lobby_frames.h `Cleanups` models a
  `catch (...) { Leave(); throw; }` as an unwind entry: if that entry
  itself threw, the older entries would not run (only if
  LeaveCriticalSection threw, which it cannot); the CWin32 bag's waits
  (`__finally`, listed above). The fix: `msvc6::CatchAllCleanUpRethrow`
  (msvc6/catch_match.h: the filter saves the record and moves the thrown
  object, the handler cleans up after the inner frames unwound and raises
  it again), or for typed clauses a matching filter with
  `msvc6::SaveForRethrow` and `msvc6::Rethrow` in the handler.
  Done (b2-part4, 2026-12-06): CVScrollBar::Draw 0x41e580 and
  CDialog::FillBackground 0x427b80 (unlock; the test now reaches the draw
  path and catches a filter-order wrong), CDrawThread::OnStart (its logs,
  deletes and rethrow in the handler; wrongs that log first are caught),
  CGameDrawThread::OnStart, the DirectX surface copies' unlocks,
  CCDAudio::Init 0x615520 (Close), CDrawer::DoFlip, SetMouseCursor's cursor
  draw, CSoundData::GetEffect, T_ATTACK_AGENT::Run, CNetSession::
  OnDeletePlayer 0x470980, CLMMessageBlock::GetMessages 0x601810 (its
  dump), ~TextStueck (credits), CLogonStatusDialog::OnPoll's `throw;` for
  unhandled codes; the tests throw through a `__finally` marker
  (test/unwind_marker.h) so the order against inner frames is compared.
  Earlier: CDrawer::InitSurfaces 0x42e430 (b1-part5).
- **PaintLib's catch (...) / catch (CTextException) { X; throw; } as
  `__finally`** (the lobby
  banner's decode: CPicDecoder::MakeBmp 0x5a4ba0, CPNGDecoder::DoDecode
  0x5a4680, CPicDecoder::MakeBmpFromFile 0x5a4a00; thirdparty/
  paintlib_make_bmp.cpp, paintlib_decode.cpp): X runs while the exception
  unwinds the function, after the inner frames (as in the original), and
  the exception goes on unchanged; DoDecode and MakeBmpFromFile (whose
  clauses are catch (CTextException)) run X only when a filter that never
  handles saw a CTextException, not for other exceptions or a longjmp's
  unwinding, like the original's catch. What differs: the
  search for the outer handler happens before X instead of after the
  rethrow, so CLobbyDialog::LoadBanner's catch (CTextException) copies the
  exception (its text block) before X frees the png structs / the file
  source here, after it in the original (another heap order); and an
  exception nobody catches crashes without X. `msvc6::CatchAllCleanUpRethrow`
  doesn't fit: when an `__except` of our DLL handles a C++ exception, our
  runtime destroys the thrown object, and the CTextException thrown by
  value would lose its text before the rethrow. Also DoDecode: an
  exception from png_create_read_struct / png_create_info_struct (only out
  of memory) reaches the original's catch with the png / info locals not
  yet written (stack garbage passed to png_destroy_read_struct); ours are
  null.

## Accepted differences by rule

- **A tooltip whose text number was lost (direct builds only, 2026-12-24).**
  `DrawLabel` (frame_drawer.cpp): the tooltip's text number is in one frame's drawing
  data only, "label shown" in the later ones too. If that frame is never drawn, the
  original draws with `CDrawer::label_text` never set: text 0 is a landscape picture,
  whose pixels go through vsprintf into a 4096-byte stack buffer (undefined from there),
  so `s3re.exe` draws no label until a text number has come. We only saw this because of
  our own tooling: until tooling version 39 the input script handed over drawing data
  before the draw thread had asked for it, which overwrote frames. The game itself
  prepares data only on request; there a frame can only be lost when `DrawFrame` returns
  early for a display mode change.

- **Uninitialized stack data** (rule "Uninitialized stack data in
  general", `docs/reimplementation_notes.md`): ours writes 0 where the
  original copies, stores or sends bytes of its own frame it never
  wrote; the tests mask exactly those bytes.
  - String allocator bytes (MSVC 6.0's allocator is an empty class, never
    read): CLogicThread's constructor (+0x3f8), LobbyClient::CPlayer
    0x5d9e20, CLobbySession::CreateGroup 0x5cab50 and the ASSERT strings
    of the CLobbySession handlers (vf35_sub48 0x5d7d60 and the r21-part3
    ones), WideToNarrowString 0x60b6a0 and NarrowToWideString 0x60b840
    (results; masked), CHResult::Describe and the other Describe results,
    StopBriefingAudio 0x4979e0, Lobby_ShowMessage90159 0x439f40,
    CDrawer::StopVideo 0x498d60, CMainMenu::OnHelpButton 0x4763c0, the
    CMainMenu button functors (OnTutorialButton 0x4753c0, OnOptionButton
    0x475640, OnCampaignButton 0x475a20, CheckSerialNumber 0x476920),
    CMainMenu 0x474010, CNetSession 0x46f9c0 (+0x108 / +0x118),
    CSocketAddress::GetText 0x5ecee0 and the pair insertAt 0x5e0ea0,
    RequestCreateSessionTCP 0x467c80 (by-value string), EnterSession
    0x460e80, LeaveSession 0x461c00, OpenSession 0x4605f0,
    CGameNetSession::OnDestroyPlayer 0x5bcad0, CLobbyManager 0x4506c0,
    CCreatePlayerDialog 0x43bf90, CheckMapChecksum 0x45dff0, CreateGame
    0x4542c0, HostGame 0x454780, CheckLobbyConnection 0x490f30,
    SetCurrentMap 0x481ae0, CLogonStatusDialog 0x43a5a0 and OnPoll
    0x43adb0, CCreateGroupDialog 0x43d9a0, RemoteSetup 0x4322e0,
    ~CLobbyDialog 0x441850, CLobbyDialog 0x43e800, CConsoleThread::
    EnterState 0x404b60, RunPatches 0x407c30, InstallMissionCDGraphics
    0x409270, CLoadGameDialog::OnEntryChosen 0x47a860, CGameStatsDialog
    0x491820, PromptForCD 0x497040, OnGameEnded 0x496190,
    OnRemovePlayerCell 0x48c8b0, OnCloseSlotCell 0x48cfd0,
    CConnectionDialog::OnIdle 0x47e270, OpenSelectedMap 0x483760,
    UpdateControls 0x488dc0, RequestOpenConnection 0x467390,
    UpdatePrivateChatSlots 0x44a590, OnLeaveButton 0x4427e0,
    ProcessStatusMessages 0x4482d0, OnJoinGame 0x4435f0, the r20-part2 /
    r21 lobby handlers (OnSendChat, OnPrivateChatButton,
    OnPrivateChatSend, ShowServerInfo, FillGameList, Refresh,
    OnChatCommandButton, CLobbyManager::EnterState / StartGame / SetOption
    / Update, the CLobbySession handlers), Menus::CNetThread::Step
    0x45f4c0, CConnectionDialog::OnProviderSelected 0x47db90 (the VERIFY
    location string; masked: its contents compared), CGameLaunchDialog::
    OnIdle 0x48e180 (the temporaries, the VERIFY location: masked) and
    UpdatePlayerList 0x48fb30 (the cell text temporaries),
    CFTPThread::Main 0x465520 (the folder and file strings, the VERIFY
    location strings, the by-value string for CRegistryKey::SetString),
    CLogicThread's lobby members (b2-part2: CheckLobbyConnections
    0x5411b0, PollLobbyStatus 0x540980, PollLobbyChat 0x540f40; and the
    wide line SendGameStatusToLobby 0x540500 shows: masked),
    CGameSetupDialog::OnOk 0x488300 (the frame strings: folder, path,
    password; tests log them by contents), CGameSetupDialog::
    CGameSetupDialog 0x484410 (esp+0x13 into the strings +0x3220 / +0x3230
    / +0x3240 / +0x32d0 and the dropdown items; the test zeroes the stack,
    so the original reads 0 too),
    CLoadGameDialog::FillCampaignList 0x47ad90 and FillSaveGameList
    0x47b1d0, CMapSelectDialog::FillMapList 0x4821a0 (t1; strings
    recorded by contents), Menus::CDrawThread::Update 0x493880 (the intro
    video's error message), OnMainMenuResult 0x494990 (the video error
    message) and OnGameLaunchResult 0x4955b0 (the briefing strings).
  - Record bytes: LobbyClient::CGroup::Clear 0x5dadf0 (the group's
    entry +0x68..+0x77, i.e. the record's +0x38..+0x47: copied from its
    local CGroupInfo, whose constructor 0x5e2d20 writes only up to +0x37;
    ours 0; masked in the spec; found 2026-12-17 when the local became a
    typed `GroupRecord`, the old byte buffer was 8 bytes too small).
  - Allocator bytes the original takes from a stack address (rule (a)
    would replicate them; not done yet, behaviour-irrelevant):
    CDirectPlay::EnumSessions 0x5bbd60 (CopyPart gives each name the low
    byte of the temporary vector's address; could use
    `_AddressOfReturnAddress()` as CLobbyClient's constructor does),
    CDirectPlay::CollectSession 0x5bc310 (the CRunningSession copy
    constructor 0x45ffd0 reads [esp+8] at entry, one slot past its
    argument: CollectSession's saved EDI in the original, a slot of our
    frame in ours; the emulator spec ignores those bytes),
    Menus::CNetThread::Step's copy of the chosen session (0x45ffd0),
    CNationSelectDialog 0x476f10 (mode 1, the third text),
    CLogonStatusDialog 0x43a5a0 (the by-value string), the labels made
    with a text id or a copied text in CLogonDialog 0x438d70,
    CLogonStatusDialog, CCreatePlayerDialog 0x43bf90, CCreateGroupDialog
    0x43d9a0, CDownloadDialog 0x43cad0 and CLobbyDialog 0x43e800 (the low
    byte of the address of their rectangle, ui_static_text.cpp), CMapSelectDialog 0x47fea0 (all its strings,
    the members +0x261c / +0x262c / +0x2640 included).
  - Message and packet bytes the original never writes (the receivers read
    other bytes): CLogicThread::Step's network messages 0xf1 / 0xfb / 0xfc
    / 0xfd (byte 3 is 0 in every recording; bytes 9..11 and 5..7 of
    0xfc / 0xfd can hold an older sprintf text in the original),
    ProcessEvents' commands (byte 3 and the unused tails; the chat
    message's bytes 6 / 7; re/process_events.md "Locals that live across
    events"), the AI economy senders 0x58e220..0x58ebc0 except
    SendPrioritizeSite (open item above), CNetSession::SendPlayerSetups
    0x4718b0, SendTypedKeys 0x471ed0 (+1, +3), SendAliveToPlayers 0x4715b0
    (+1, +3, +5..+7), OnCreatePlayer 0x470490 (bytes 1 and 3, the map
    name's tail, RandomMapParams without a random-map chunk),
    ReceiveSetupMessage 0x470e10 (the LoadGameInfo request's bytes 1 and
    3), SendStepMessages 0x46b270 (the 0x58-byte status buffer without
    FillPingInfo), CLogicThread::PollLobbyStatus 0x540980 (b2-part2: the
    ClearPlayerFlag command's bytes 3 and 5..11; 0xf2 reads byte 4 only),
    Menus::CDrawThread::Update 0x493880 (the tick message's bytes 1..19:
    the last event's, or older frame data; ours the last event of the
    call or zeros).
  - Records copied from the frame: the session description reset from a
    default CRunningSession (ResetSessions 0x461a20, RequestOpenConnection
    0x467390, RefreshSessionLists 0x461f60, CreateSession 0x4611e0: 76
    bytes into the shared data +0xd0..+0x11b or the thread's
    +0x74..+0xbf; read only after a chosen session overwrote them), the
    CGroupEntry / CGroup() / CGroupInfo fields their constructors leave
    unset (CreateGame 0x4542c0, TakeStatusMessage 0x452510,
    CLobbyManager::EnterState 0x451160, LobbyClient::CGroup::Clear
    0x5dadf0 (also the build number, group +0x68..+0x6f), StartGame 0x455340, SetOption
    0x4564a0, Update 0x4532f0: sockaddr padding and unused words),
    CheckWinsock 0x4116c0 (sin_zero, ignored by bind), the r21-part3
    handlers' local CGroup / CPlayer / CPrivateChat (zero-filled before
    their constructors; status messages in reused frame slots in the
    original: only their addresses reach the callees), the PrioritizeSite
    exception above, libpng / zlib (huft_build 0x5b2410's entry bytes 2..3,
    png_handle_tIME 0x5ae970's mod_time[7], png_read_finish_row 0x5afe20's
    zstream.next_out into its own frame).
  - Locals read before they are written (each on a path a real game
    doesn't take, or with only UI effects): CLobbyManager::MoveSelection
    0x457330 (an impossible move: key 0, the lobby list's selection
    only), CNetSession::SyncPlayerList 0x471a60 (no settings record: never
    while a session runs), GameConfig::ReadCampaigns 0x410370 (the value
    types when one value is missing), Win32::CRegistryKey EnumKey /
    GetValueInfo after ERROR_NO_MORE_ITEMS (every caller stays below the
    count), CHResult::Describe after a failed FormatMessageA (ours: null,
    text skipped), ProcessEvents' F5 slot (+0x158) and the work-area
    search's last tile (MapClick when the offset table's first distance is
    above 5: never, it is the tile itself), CConsoleThread::OnStart
    0x40b3f0 after a failed GetModuleFileNameA (ours: an empty folder),
    CLobbyManager::Update 0x4532f0 with a language below 0 (the original
    reads its frame below the theme names; ours: no match; languages are
    0..6), Menus::CDrawThread::Update 0x493880 (the wait result when the
    wait is skipped in states 4, 5, 0x13: a stale frame dword, the map
    file block after the startup map or older data; ours 0. Should it
    equal the timer or the shared data's event, the original sends one
    tick message, code 0x30, to the menu screen: UI only).
  - Register leftovers above the byte or word a callee reads: CLogicThread::
    OnStart (CComputerPlayer's 4th argument), CGameSetupDialog::OnChooseMap
    0x4878b0 (CMapSelectDialog's showSavedTab: ECX after ReadControls),
    CGameSetupDialog::OnOk 0x488300 (NewGame's five byte arguments), CConsoleThread::EnterState
    0x404b60 (EnterMenus' flag), Menus::CDrawThread::OnMainMenuResult
    0x494990 (code 8: GameConfig::Byte6C's flag passed as a dword whose
    upper bytes are frame leftovers), CLogonDialog::LogOn 0x43a130, the
    CLobbyDialog constructor's SetChecked, CLoadGameDialog 0x47a320,
    UpdateMapTypeTabs 0x482d00, OnChatCell 0x48d620 (TypeChatKey's
    character), OnGameEnded 0x496190, CLobbyProtocol::ReceiveData 0x6075b0
    (three flags), ReceiveSetupMessage 0x470e10, CreateSession 0x4611e0
    (OpenGame's flag), SendStepMessages 0x46b270, ProcessEvents.

- **EAX left over where every caller ignores it** (ours returns 0 or a
  defined value; the tests compare AL or nothing): CMapSelectDialog::
  GetSelectedMap 0x481e90 (AL compared), CPlayerProtocol::
  ReceivedOpenConnection 0x605e90 (state 1 without the flag),
  CLobbyProtocol::ReceiveData 0x6075b0 and HandleBlockMessages 0x6079d0,
  the r20-part2 lobby handlers (OnSendChat, OnPrivateChatSend,
  ShowServerInfo, OnChatCommandButton, CLobbyManager::EnterState,
  StartGame, SetOption, Update), OnGameEnded 0x496190,
  OnRemovePlayerCell 0x48c8b0, OnCloseSlotCell 0x48cfd0, OnChatCell
  0x48d620, CConnectionDialog::OnGameSelected 0x47ecc0, CGameSetupDialog::
  OnTeamSetupSelected 0x486ea0, CConnectionDialog::OnIdle 0x47e270,
  ApplyTeamSetup 0x48a150, UpdateControls 0x488dc0. In-process only:
  ~CLobbyClient 0x5dca40 and framework-r11's ~CWin32WaitableBag return the
  EAX of ~CObject, which the tests stub with our `void` function (the
  emulator specs compare it).

- **Original bugs not reproduced (unreachable from valid data or a real
  game):** png_chunk_warning / png_chunk_error 0x5a9f80 / 0x5a9ea0
  (libpng 1.0.2's 0x50-byte buffer gets up to 82 bytes for a non-letter
  chunk name, overwriting the return address; ours has room),
  png_do_read_interlace 0x5af7f0 (an 8-byte pixel buffer; ours 32),
  CGameData::PushUiFeedback with world +0x15394ac outside 0..10 (the
  original faults at 0x4febef), ProcessEvents' CountMilitaryBuildings with
  an owner >= 20 (writes into the chat buffer), CNetSession::SendTypedKeys
  with more than 1022 keys (overflows the original's frame; ours copies
  1022 and sends the same size), CNetSession::OnCreatePlayer with a map
  name over 255 characters (overruns the packet in both, into different
  neighbours).

- **Kept as the original has them (no difference, for reference):**
  ReadSettings 0x40d700 reads "CDAudio" twice and has an impossible
  ScrollSpeed check; RenameOldMultiplayerMaps 0x406420's "other error"
  branch is unreachable (rename returns 0 or -1); WideToNarrowString's
  quirks (each wcstombs piece replaces the text; a remaining text that
  starts with a zero character loops for ever; an unconvertible character
  leaves the buffer unterminated); OnPrivateChatButton 0x444f50 opens a
  chat only when the last slot is not -1; the inlined Watcom appends and
  index checks of ApplyTeamSetup / UpdateControls go through the
  equivalent insertAt 0x428d10 / PtrVector_Index (the empty error hook
  0x59f200 left out); the never-taken null checks of strings built from
  constant texts are left out (CMainMenu, CFTPThread::Main,
  CCampaignDialog).


- **Windows' exceptions through our real classes** (found 2026-12-22): MSVC 6's frames destroy bases and members on every exception
  that passes, access violations included; ours only on C++ exceptions. It matters only after a fault that is caught
  (the threads of the 32-bit build turn faults into CStructuredException, 0x610380). Done by hand
  (`msvc6::DestroyingBaseOnFault`) in ~CGameRemotePlayer and ~CGameNetSession; about 50 others were not checked.
