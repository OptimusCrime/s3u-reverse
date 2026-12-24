# Known differences and postponed work

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

Accepted differences are grouped below by the decided rule they fall
under (`docs/reimplementation_notes.md`); the details are at each
function (comment, inventory notes). New ones: add the function to the
matching group in one line instead of a paragraph of its own, unless it
needs a decision.

## Known differences to clean up

- **One startup hang in host mode (seen once, 2026-12-19, 0a1365f3):** in
  `allchkm.sh`'s `saveduring` check our direct build (`--host`, loading
  `slot 1.sav` copy) stopped after the CD-music MCI open (`mci: device 257
  message 0x80d`) and was killed by the launcher's timeout; the rerun
  passed (8 s per run). Not seen before. If it comes back, keep the
  s3re.log of the hung run and attach a debugger before the timeout.

- **One crash at game launch in host mode (seen once, 2026-12-20, 43484f69):**
  menu script `input-single-player`, our direct build exited with
  0xC0000409 (fast fail / stack-cookie) right after the game-setup screen,
  before game-launch; all screens until then equal to the original's. The
  rerun passed. Its s3re.log was overwritten by the next check: next time
  keep it (and a crash dump). With the startup hang above, two one-off
  host-mode failures in two days: watch for a pattern.

- **Lobby patch check's time limit (2026-12-21, f10cd278):** after the
  registry error box (the patch key refused by `--ftp-dir`) the game waits
  3 to 51 s before "Survived" and the logon dialog, in the original and in
  ours alike; with check_lobby's default 75 s first the original, then ours
  missed the last step (every other log identical). `build/allchkm.sh` now
  runs it with `--seconds 120` (passed). What the game waits for there
  (a thread join with a timeout?) is not looked at; if the patch check
  fails again at that step, look there before suspecting the code.

- **One lobby-script stall in host mode (seen once, 2026-12-20, 705a2a04):**
  `allchkm.sh`'s lobby feature check, our direct build stopped at the
  script's `/s3re invite` step (no 'lobby-script: done'; the server logs end
  there, the peer bot's private chat never opened), on an idle machine; the
  original finished. Two reruns alone passed. Same step as the heap bug
  of 1dbf1136 (fixed by `msvc6/host_crt_heap.cpp`), which failed twice in
  a row. The log was overwritten; `build/allchkm.sh` now keeps every check's
  s3re.log as `build/all-<name>.log`. Third one-off host-mode failure in
  two days.

- **EH audit (2026-12-10):** its two missing catches are done
  (std::wstring::_Copy 0x4289e0, WString_CopyOutOfMemory_*;
  CGameThread::CGameThread 0x5b5f60 with its unwind states,
  GameThreadConstructorThrows_*). The audit's method (S3.EXE's FuncInfo try maps against our
  replacements; 104 functions with try blocks, 148 catches) and table:
  the session 69 LOGBOOK entry. Note: an emulator spec's exempted
  blocks often are catch handlers, so an exemption is no proof; the
  CloseSession bug hid that way.

- **AI::SendPrioritizeSite 0x58e510 (round 13, ai_prioritize_site.cpp;
  can change the simulation):** the PrioritizeSite message's bytes 3, 6
  and 7 are never written by the original, and the handler
  (ExecuteCommands 0x53a608) reads byte 6 as the player: the command does
  nothing unless it equals the site's owner. Ours reads the same eight
  bytes (entry ESP - 0xfc, naked thunk), so it matches the original given
  the same stack. Static analysis (b1-part5): with the only caller
  COMP_EmergencyPowersActStone 0x573560 entered at E, byte 6 is E - 0x11a;
  none of the code that runs between T_ECONOMY_AGENT::
  UpdateMaterialShortages 0x56aa60 and the send writes there (HasBasicEconomy
  0x5720b0, GetBuilding 0x58e170 and BuildingArea 0x599610 have no frame;
  SendSetBuildingWorking 0x58eac0's message covers E - 0x124..E - 0x11d and
  leaves E - 0x11a unwritten; COMP_EmergencyPowersActWood 0x573670 sends the
  same way). So the byte is a leftover of whatever deeper call ran earlier
  in the logic step (or an earlier step), in frames that are ours now:
  not reproducible by mirroring a few frames. Next step: observe the byte
  in an original game (a stone emergency with a stonecutter site, never
  reached in the recorded whole-game checks: 0x58e510 has 0 calls) and,
  if it is stable (e.g. always some other player number), reproduce that
  value. Until then a computer player's site prioritization may work in
  ours where it doesn't in the original, or the other way round.
  **Observed (2026-12-11, tools/check_spells.py):** in four runs of the
  original (random map 384, seed 1234, the Asian computer player 1, its
  stone emergency at step 458) the message was `21 f5 08 00 00 05 00 00`:
  bytes 3, 6 and 7 were 0, so byte 6 named player 0 and the command did
  nothing for player 1's site. Ours (Debug) sent 0xcc 0xcc there (also a
  no-op; the traces stayed identical). One game only: not yet enough to
  call the 0 stable.

- **CLogicThread::Step 0x53db30 in the game's own F12 fast-forward
  (wip/logic-r8, logic_step.cpp):** at the step where the countdown reaches
  0 the original tests its "signalled" local, which that branch never
  writes: it still holds the result of the last wait of an earlier step
  (the same stack slot; only a call made by CGameThread::Main between two
  steps, e.g. OnActivate after an Alt+Tab, could overwrite it). Ours keeps
  the last wait's result in g_lastSignalled, which equals the original's
  unless such a call reused the slot. Single player only (F12 is refused in
  multiplayer).

- **Game functions still original:** none of the net thread's (CNetThread::
  OnStart 0x46a710 is verified since t6; its EH
  states 2/3 around Net_LinkInit call a folded empty function, DebugLog
  0x428720, for the link while unwinding: ours skips that call). (The lobby members of CLogicThread and PlayEventsFromFile
  0x46b080 are verified since b2-part2.) CNetBounceThread::Step: see the
  "net" item below.

- **Win32::CThread::Execute 0x60e2d0 (u1): no difference.** Kept original
  until u1 (s5's reasoning: typed MSVC 6.0 catches of the game's own
  exceptions); now replaced without imitating the catches: ours mirrors
  the original's frame and hands its own copy of the funcinfo (the same
  five clauses, type descriptors, catch-object offsets and unwind map, our
  catch blocks) to the game's __CxxFrameHandler 0x61ec26, as the
  compiler's stub 0x6527aa does. So type matching, rethrows, the SE
  translator, catch (...) of Windows exceptions (breakpoints excepted),
  unwinding order and thrown-object lifetimes are the original runtime's.
  The frame handler is listed in s3re.dll's SafeSEH table through MASM's
  .SAFESEH (win32_thread_execute_safeseh.asm). The allocator byte of the
  static copy's message is read from the same never-written frame byte.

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
  today (the game ends or the lobby drops the connection), but to do for
  the standalone build, with the pattern of the fixed ones (a `__finally`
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

- **Test-side gaps (the evidence backlog has the rest):** the
  CConnectionDialog constructor 0x47bf20's test doesn't combine a failed
  allocation with a stub throwing during that unwind (terminate());
  OpenSelectedMap 0x483760's test fails only the vectors' blocks;
  CUDPSession::Receive 0x5ee5d0's SOCKET_ERROR case is not tested;
  ReceivedOpenConnection 0x605e90 and the r19-part7 protocol leftovers
  (GetMessages, HoldBackMessagesFrom, SendMessage, OnOpenConnection,
  ReceivedAcknowledge) have no emulator specs; the lobby_frames.h tests
  never throw from a stub while the function's own exception unwinds.

## Libraries and the standalone build
- **C runtime functions the game code calls, and which behaviour must be
  copied exactly (session 51).** In hook mode the game's statically
  linked MSVC 6.0 CRT keeps running; the standalone build will use
  today's CRT, which differs in details. List every CRT function
  (category `crt`, ~0x61e4ef onwards) called from game code, first the
  simulation range 0x4c0000..0x560000 (`python tools/asm_tools.py
  callers ADDR`, or a script over build/s3.asm), and mark for each
  whether its exact behaviour matters: `_ftol` 0x61fe98 (truncation),
  `qsort` (order of equal elements), `sprintf` formatting, `rand`/`srand`
  (the simulation uses CGameData::Random instead?), string/memory
  functions (no difference). The result becomes a short list in `re/` of
  CRT behaviour our code must reproduce.
- **PaintLib's identification** (category `thirdparty`): zlib 1.1.3 and
  libpng 1.0.2 are proven against their published sources (b1-part5,
  re/picture_code.md); PaintLib rests on its RTTI names and strings. Low
  value: only the online lobby's banner uses it. Open Watcom's container
  sources may be read as a reference for the `WC*` classes, but not
  copied (its licence is not GPLv3-compatible); our layout-compatible
  versions stay in `src/s3re/watcom/`.
- **Extract S3.EXE's data into a separate file instead of reading S3.EXE
  (user request, 2026-12-08).** The standalone build (and macOS) must not
  need `S3.EXE` at runtime. The data our code reads at fixed addresses
  (the `GameGlobal` declarations in `game/globals.h`, `tables.h`,
  `texts.h`, `vtables.h`, recorded in `re/globals.csv`; ~1.6 MB of
  `.data`/`.rdata` in total, but only what we use is needed) is part of
  Blue Byte's copyrighted program like its code and assets, so it is not
  committed or compiled into our executable (ground rule, the repo may go
  public). Instead: a one-time import step, run on the user's own install
  (a tool or the game's first start), that checks the SHA-256 of `S3.EXE`,
  copies the needed ranges into a versioned data file (e.g.
  `s3data.bin`, gitignored, next to the game data), and our code loads
  that file. Start with a script that turns `re/globals.csv` into the list
  of ranges, then switch `GameGlobal` from a fixed address to an offset
  into the loaded block. Facts we already name in code (enum values,
  constants, single numbers we understood) stay in the source as they are.
  Fits the standalone-build plan (LOGBOOK, "Where to pick up").

## Postponed by decision
- **The "net" group after wip/net-r14** (`python tools/round_groups.py
  net`: Dirk/Net.cpp, MenuNetThread.cpp, nethelp.cpp; 99 of 166 left):
  the threads' OnStart / Main / vf09 (the lockstep loops of CNetThread
  and CNetBounceThread), the event play/record code (0x46b080, 0x46b270,
  0x46ada0), the combined step 0x46dc60, CNetSession's DirectPlay setup
  (0x4700e0 GetConnectionSettings + flags, 0x471510 session flags),
  Menus::CNetThread's session and FTP handling, the running-session vector
  (0x463510 bare resize and 0x463dd0 copy: 0x60-byte elements with inlined
  MSVC 6 strings), Dirk::CPlayer's wstring members (0x49f620,
  0x49f750) and SendSetup 0x49fdf0. Small and medium ones first.

## Standalone stage 3, step 1 (calls): leftovers (rounds d and e, 2026-12-12/14)

The round converted 8,724 calls by address to `S3RE_CALL` /
`S3RE_CALL_AS` (game/call.h). Left, from the agents' reports:
- **Untyped sites:** about 1,100 `S3RE_CALL_AS` sites keep the old
  hand-written type, and about 2,700 helper sites (`Call(k, ...)`,
  `CallThis`, `CallAddress(S3RE_CALL(...))`, ...) take their type from the
  helper. Correct (same ABI as before), but not checked against our
  function's type. Make them typed where the replacement's signature
  allows it (careful: a change of signedness or width changes behaviour,
  e.g. `rand() % 8` became unsigned in d5 and the emulator caught it).
- **Round e (2026-12-14, three agents by folder)** converted 485 of the
  494 calls by address left after round d (9,229 S3RE_CALL sites);
  types moved out of anonymous namespaces into headers (TimerFields:
  framework/win32_timer.h; ui::Message: ui/ui_message.h; the ui control
  field structs: ui/ui_control_fields.h; DisplayOptions; LogicRecord24;
  CrtTm; NetThreadBase and the net message structs; GroupRecord;
  SlotInfo; ...). Byte-returning callees keep `static_cast<uint8>` /
  `& 0xff` where callers read AL; NewGame and ReadSettings name the real
  replacement (the tooling hooks stay in the injected build). **Left
  (8; CButton_OnMouseLeave converted in step 2, 2026-12-14):**
  - on purpose (tests that run the original): `directx_gamebase_tests`
    RunOriginalMain, `host_crt_eh` 0x62a9c1, `zlib_inflate_tests`
    StartStream (and inflate, not counted);
  - callers that return the callee's EAX while our replacement is void:
    lobby_player_records.cpp `CallTidy` (`String_Tidy`) and
    `~CLobbyClientError` (`Win32_CObject_Destroy`);
  - `WaitFor` 0x463100 in menu_net_thread_step.cpp and
    net_thread_step.cpp: only the `--fast` tooling hook is registered
    there (tooling/fast.cpp); name a game replacement first;
  - console_enter_state.cpp: the CLobbyClient constructor takes
    `ClientArgs` by value, anonymous in net/lobby_client_construct.cpp;
- **Step 2 (compiler stubs), 2026-12-14:** callees named (static
  initializer stubs, deleting destructors, thunks; docs/standalone_plan.md).
  Left for later: the import thunks (S3.EXE's import table, step 4), the
  C initializer/terminator tables the host still reads from S3.EXE's data,
  the anonymous five-word `Message` views outside game/ui (net files have
  their own `Message`s of other shapes), real static objects and virtual
  destructors instead of the stubs (after steps 3 and 4).
- **Step 3 (vtables), mechanical part, 2026-12-14:** our copies of the
  586 RTTI vtables (docs/standalone_plan.md). Left for later: the
  vtables `game/vtables.h` doesn't name (our code never stores them; an
  object that has one, e.g. from S3.EXE's initial data, still works in
  the host, whose code range jumps from each slot address to its hook;
  `tools/standalone_deps.py` lists what is left), the
  vbtables, throw infos and type descriptors (data: steps 4-5), the
  RTTI locator in slot -1 (S3.EXE's data until step 5), real C++
  classes with virtual functions instead of the tables.
- **Step 4 (globals), first part, 2026-12-14:** variables in our copy of
  .data (docs/standalone_plan.md). Left: (1) poison the original copies
  of the moved variables in the host (direct build) to catch any reader
  of the old address, e.g. pointers in S3.EXE's initial data that point
  at variables; (2) `standalone_deps.py` counts texts in .data (texts.h)
  and GameGlobal objects kept in our data as "global" references: make
  it tell them apart; (3) real C++ variables (per variable, typed)
  instead of offsets into one copy of the section.
- **Step 5 (constant tables and texts), parts 1 and 2, 2026-12-14:** our
  copy of .rdata, texts and tables mapped; the pointers inside both
  copies relocated (tools/data_pointers.py, host/data_relocation.cpp);
  since 2026-12-15 (step 6) S3.EXE's address range is not used at all
  (docs/standalone_plan.md). Left:
  - 8 code pointers keep S3.EXE's address (C runtime startup functions
    we don't provide; the host skips them);
  - pointers into the middle of functions (the exception tables' catch
    blocks, about 12,000 words) are not relocated: dead code;
  - win32_thread_execute.cpp's `kHandlers` (catch table with type
    descriptors) is no longer `constinit` and gets a dynamic initializer
    in the direct build (runs at DLL load, before any game code).
- **Step 6 (no image range), 2026-12-15.** Left:
  - about 50 files whose tests are mixed with the code or unmarked are
    not wrapped in `#if S3RE_WITH_TESTS` (they compile in the direct
    build, unused): wrap them when a file is touched, or split the tests
    into `*_tests.cpp`;
  - not run on the direct build without the image yet: lobby
    games, the fault and focus-loss checks (`check_scripted.py --host`).
- **Release-only test failures:** 34 in-process tests fail in the Release
  build (before and after the round: HostEh, PngGamma, DirectDrawDevices,
  SurfaceCopy, lobby readers, EventQueueOverflow, ...) and pass in Debug
  (checked for 18 of them). Find out why (uninitialized stack/heap bytes
  compared, optimizer-dependent EAX?) or document that --test is a Debug
  check.

- **Real classes and Windows exceptions (found 2026-12-22, s5/roots).** MSVC
  6's frames destroy bases and members on every exception that unwinds
  through them, access violations included; our `/EHsc` code only on C++
  exceptions. So where a converted constructor or destructor calls something
  that faults, the base part isn't destroyed. It only matters after a fault
  that is caught or compared (the game's threads translate faults to
  CStructuredException, 0x610380, so they can be caught). Fixed by hand
  (`msvc6::DestroyingBaseOnFault`) in ~CGameRemotePlayer and
  ~CGameNetSession; the other real classes (about 50 destructors outside
  headers) were not checked. To try first: building `src/s3re` with `/EHa`,
  which would cover all of them at once (measure code size and speed, run
  the full suites; check what the translator then does in our frames).
