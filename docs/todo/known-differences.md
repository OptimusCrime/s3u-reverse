# Known differences and postponed work

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

## Known differences to clean up
- Some replacements leak temporaries on fatal error paths because they have
  no exception-unwind frames (std::string `_Xlen`/`_Xran` paths, the throw
  helpers 0x5ffcc0 / ThrowOutOfMemory, ...). Harmless today (the game
  ends), but worth fixing for the standalone build. List: inventory notes
  containing "Known difference".

- **AI::SendPrioritizeSite 0x58e510 (round 13, ai_prioritize_site.cpp):**
  the PrioritizeSite message's bytes 3, 6 and 7 are the stack leftovers at
  entry ESP - 0xfc, and the handler reads byte 6 as the player. Ours reads
  exactly those bytes (naked thunk), so it matches the original given the
  same stack; but the leftovers were written by earlier, deeper calls of
  its caller COMP_EmergencyPowersActStone (ours) and that caller's
  callers, whose frames differ from the original's. So the byte can differ
  from the original's in a game. Settle it by observing the byte in an
  original game (computer players in a stone emergency) and, if it is
  stable, reproduce that value.

- **Win32::CRegistryKey (wip/app-r4, win32_registry.cpp):** after
  ERROR_NO_MORE_ITEMS, EnumKey copies an uninitialized FILETIME local
  (every caller passes null) and GetValueInfo goes on with an
  uninitialized type and an unwritten name buffer (callers stay below
  GetValueCount); ours use zeroed locals. The tests' fakes avoid these
  paths. GetSubKey's local key is closed while an exception unwinds (as in
  the original); if that RegCloseKey also fails, both terminate.

- **Flaky in-process test WatcomIsvSList_MatchOriginal (found in
  wip/app-r4, also fails on main's Release build about one run in three):**
  the arena comparison relocates every word that points into an arena, so
  a random fill word that happens to fall inside one side's arena (heap
  addresses differ per run) is rebased on that side only. Fix: relocate
  only the words the functions wrote as links, or fill with values outside
  both arenas.

- **CLogicThread::Step (wip/logic-r8, logic_step.cpp):** in the game's own
  F12 fast-forward, the step where the countdown reaches 0 compares the
  original's "signalled" local, which that branch never writes (a stack
  leftover: the last wait of an earlier step, unless other code reused the
  slot); ours keeps the last wait's result in g_lastSignalled. The
  unwritten bytes of Step's network messages (0xf1/0xfb/0xfc/0xfd) are
  stack leftovers in the original, 0 in ours (the recorder ignores bytes
  9..11; byte 3 is 0 in every recording; bytes 5..7 of 0xfc/0xfd can hold
  an earlier sprintf text in the original). The emulator spec and the
  in-process test avoid both on purpose.

- **Logic thread functions still original (after wip/logic-r9):** the
  lobby members (SendGameStatusToLobby 0x540500, PollLobbyStatus,
  PollLobbyChat, CheckLobbyConnections; the two Watcom vectors of
  LogicInit.cpp are done: index 0x5415b0 in round 13, insertAt 0x5419f0
  in small-r9; round 13 left the four lobby members as network code) and the lobby
  callees OnStart calls as originals (0x452390 the lobby client's group,
  ~CGroup 0x5dac50, the member getters 0x5da3b0 / 0x618250, 0x5dd3a0, the
  member vector's resize 0x44d0d0, GamePlayerSetup's name copy 0x5db260).
  OnStart (wip/logic-r9) has no exception unwinding of its player setup,
  lobby group and name strings, and passes 0..1 as CComputerPlayer's 4th
  argument where the original leaves ECX's upper bytes from operator new
  (the constructor reads the byte).
- **CLogicThread constructor (wip/logic-r9, logic_thread_ctor.cpp):** the
  chat wstring's allocator byte (+0x3f8) is an uninitialized stack byte in
  the original, 0 in ours; no unwinding of the members built so far when a
  base constructor throws.
- **LobbyClient::CPlayer::CPlayer() 0x5d9e20 (lobbyclient-r14,
  net/lobby_client_objects.cpp):** the two strings' allocator bytes (+0xc,
  +0x1c) are an uninitialized local of the original's frame, 0 in ours
  (never read; ignore_bytes and a self-test pairing).
- **CLobbySession::CreateGroup 0x5cab50 (r20-part5,
  net/lobby_create_group.cpp):** the three strings' and their
  temporaries' allocator bytes are uninitialized frame bytes in the
  original, 0 in ours (the message's constructor only reads the texts).
  The other r20-part5 lobby members (OpenPrivateChat, LogonToServer,
  the CLobbySession constructor, GetLobbyServer, SendChatMessage) mirror
  the original's frame instead, so theirs match.
- **lobby_frames.h `Cleanups` and catch blocks (r20-part5):** a
  `catch (...) { Leave(); throw; }` is modelled as an unwind entry; if
  that entry itself threw (a new exception out of the catch block), the
  older entries would not run, unlike the original. Only reachable when
  LeaveCriticalSection throws (it cannot), so the tests' Leave stubs
  never throw. Likewise the tests never throw from a stub while the
  function's own exception unwinds (the original would call terminate()).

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
- **Confirm the x87 control word at runtime** (the floating-point rule,
  CLAUDE.md, assumes 53-bit precision, round to nearest): log
  `_controlfp(0, 0)` once per game thread (e.g. a pass-through on
  `CLogicThread::Step`, original-mode tooling: bump the version), in a
  normal game run. Details: docs/reimplementation_notes.md.
- **Prove the third-party library identifications** (zlib 1.1.3,
  libpng 1.0.2, PaintLib; category `thirdparty`, re/picture_code.md)
  against the published sources. Low value: only the online lobby's
  banner uses them. Do it if the lobby is ever taken up, or for the
  standalone build. Open Watcom's container sources may be read as a
  reference for the `WC*` classes, but not copied (its licence is not
  GPLv3-compatible); our layout-compatible versions stay in
  `src/s3re/watcom/`.

- **catch (...) { unlock; throw; } as SEH filters (wip/dialog-r11,
  game/ui/ui_surface_draws.cpp):** CVScrollBar::Draw 0x41e580 and
  CDialog::FillBackground 0x427b80 unlock the dialog surface in an SEH
  filter that returns EXCEPTION_CONTINUE_SEARCH (as directx_surface_copy.cpp
  and directx_draw_thread.cpp): the exception continues unchanged (no
  rethrow of our own), but the unlock runs before the frames inside the
  try are unwound, not after. None of the callees inside those try blocks
  has unwind actions, so the order can't be observed there.

- **CDrawThread::OnStart's catches as one SEH filter (wip/dialog-r12,
  game/graphics/draw_thread_start.cpp):** the "DRAW: Error during Init
  %s" DebugLog (with the exception's description) and the DirectDraw
  exception's code test run in the filter, before the frames inside the
  try (the base OnStart, PostThreadMessage, SignalFrameDone) are unwound;
  the original unwinds first. The rethrows are EXCEPTION_CONTINUE_SEARCH.
  MSVC 6's catch (...) also takes structured exceptions; ours logs those
  the same way and lets them go on.

- **UI control constructors without SEH unwinding (session 57,
  game/ui/controls.cpp):** CControl, CButton, CImageButton, CTextButton,
  CAnimatedButton, CScreenGroup, CGroupControl and CScreen constructors
  have exception frames in the original that destroy the members built so
  far if a callee throws; ours have none (the callees don't throw in
  practice; only an out-of-memory in a string or vector would). Add
  cleanup if a whole-game check or a crash ever points there.

- **UI range left after wip/ui-gdi:** CScreenGroup::~CScreenGroup 0x416da0
  (needs WCIsvSListBase::clearAndDestroy 0x60b560 / base_next 0x60b400)
  unblocks the CGroupControl, CDialog, CVScrollBar, CProgressBar, CUpDown,
  CTextView destructors; CStaticText::SetText 0x41c810 unblocks
  CUpDown::UpdateText/SetValue/SetRange and CProgressBar::SetProgress;
  CListBox::UpdateLayout 0x41f550 (OnResized); the remaining GameConfig
  members (0x412380, 0x4125c0, 0x412830, 0x411bc0, 0x411d10 serial check,
  0x413f20); CEventFile, CCreditsDialog::OnMessage20 0x492750,
  CMenuSharedData::IsRequestSuperseded 0x4682d0, the reciprocal table
  (0x4a1eb0, the CGameData constructor: done in wip/logic-r4).

- **Framework throwers and VERIFY wrappers (session 58,
  wip/framework-errors):** ThrowWin32Error / ThrowHResult / ThrowTimeout /
  ThrowMMError / ThrowMCIError leak their message while unwinding (no
  exception frame, as ThrowOutOfMemory); CHResult::Describe of a
  non-Win32 HRESULT whose FormatMessageA fails reads an uninitialized
  pointer in the original (ours: null, text skipped). Still open in the
  framework: the CRegistryKey members, CTimer Start/Stop, CThread::Start,
  CMessageQueue::ProcessMessage and the other ThrowWin32Error callers in
  0x5b0000..0x620000 (same VERIFY shape as win32_synchronize.cpp; the
  ThrowLastError helper there fits them).

- **png_chunk_warning / png_chunk_error 0x5a9f80 / 0x5a9ea0 (wip/images-r4,
  thirdparty/png_error.cpp):** libpng 1.0.2's stack buffer is 0x50 bytes,
  but png_format_buffer writes up to 82 (four non-letter chunk name bytes
  as "[XX]" plus ": " plus 64 message bytes), overwriting the low half of
  the return address; the original png_chunk_warning then returns to a
  wrong address. Ours has room for 82 bytes. Only a corrupt PNG with a
  non-letter chunk name gets there (and only the lobby banner uses PNG).
- **Stack garbage in libpng / zlib outputs (wip/png-r6):** huft_build
  0x5b2410 copies a stack temporary into every Huffman table entry, so
  bytes 2..3 of each entry (union padding, never read) hold the original's
  stack contents; ours writes 0. png_handle_tIME 0x5ae970 passes a stack
  png_time whose padding byte png_set_tIME copies to info->mod_time[7]
  (ours: 0). png_read_finish_row 0x5afe20 leaves zstream.next_out pointing
  at a byte of its own stack frame. Tests and specs leave these bytes out.
- **png_do_read_interlace 0x5af7f0 (wip/png-r6):** the original copies a
  pixel through an 8-byte stack buffer; pixel depths above 64 bits (not
  possible from a valid IHDR) would overrun it. Ours has 32 bytes.

- **WideToNarrowString 0x60b6a0 (wip/menus-r5, framework/wide_strings.cpp):**
  the result's allocator byte is an uninitialized stack byte in the
  original, 0 in ours (an empty allocator, never read; ignored in the
  emulator spec). Quirks kept: each wcstombs piece replaces the text
  instead of appending; a source whose remaining text starts with a zero
  character loops for ever; an unconvertible character leaves the buffer
  unterminated, so string(buffer) reads the uninitialized heap block.

## Postponed by decision
- **Network and lobby code** (CNetThread, Lobby::*, LobbyClient::*,
  DirectPlay, CLM* messages): skipped since 2026-11-09 (single player
  against computer players is easier to verify; online play may not matter
  today). Revisit when the single-player game is far along.
- **DirectX/Sound leftovers that are network code (wip/drawer-r11; mostly
  done in ddraw-r13):** the DirectPlay wrapper (CDirectPlay, CPlayer,
  CDirectPlayException), the lobby error classes and their throwers,
  CLobbyServer and CHelperThread's OnStart / Main are verified now; what
  is left of that range is listed in docs/todo/evidence.md ("Lobby helper
  thread and session"). Also left on purpose: the skip-list
  base_destroy_node 0x4a8f10 (like 0x472eb0, its pair destructor is
  folded into DebugLog's `ret` and called with a stack word as format).
- **The "net" group after wip/net-r14** (`python tools/round_groups.py
  net`: Dirk/Net.cpp, MenuNetThread.cpp, nethelp.cpp; 99 of 166 left):
  the threads' OnStart / Main / vf09 (the lockstep loops of CNetThread
  and CNetBounceThread), the event play/record code (0x46b080, 0x46b270,
  0x46ada0), the combined step 0x46dc60, CNetSession's DirectPlay setup
  (0x4700e0 GetConnectionSettings + flags, 0x471510 session flags),
  Menus::CNetThread's session and FTP handling, the running-session vector
  (0x463510 bare resize and 0x463dd0 copy: 0x60-byte elements with inlined
  MSVC 6 strings), GamePlayerSetup's wstring members (0x49f620,
  0x49f750) and SendSetup 0x49fdf0. Small and medium ones first.

## Console, startup and game-setup code left (wip/console-r8, updated wip/console-r9 and wip/console-r10, 2026-11-29)
- **Startup (CConsoleThread::OnStart 0x40b3f0 and its callees), still
  original after console-r12:** the registry reader App_sub_40d700
  (~2,400 instructions: Win32::CRegistryKey calls per value, std::string
  temporaries; it calls the done GameConfig::ReadSerial 0x40fb40 and
  ReadCampaigns 0x410370, whose SEH pattern (nested __try/__finally for
  the unwind actions, __except with msvc6::MatchPointerCatch for the
  catches) fits its try blocks too), the iostream file readers
  App_sub_405e50 / 406420 / 410da0 (MSVCIRT inlines; their ifstream vbase
  destructor 0x411520 is done, console-r11), CConsoleThread::vf04
  0x404b60 (617 instructions, the startup: creates the objects named in
  console_thread_layout.h) and OnStart itself. The emulator has the probes
  these need except the CRT's _access (0x61f874 runs) and GetDriveTypeA's
  per-root answers (already there). Done in console-r12: ReadSerial /
  WriteSerial (0x40fb40 with its false start 0x40fdec, 0x40ff70),
  ReadCampaigns 0x410370, WriteSettings 0x40f4a0; in console-r13:
  WriteCampaigns 0x410910 (false starts 0x410acd / 0x410d65); in r20-part1:
  OnStart 0x40b3f0, ReadSettings (was App_sub_40d700) and
  GameConfig::ParseCommandLine 0x410da0.
- **CConsoleThread::OnStart 0x40b3f0 (r20-part1):** when
  GetModuleFileNameA fails the original takes the game folder from its
  uninitialized 1024-byte stack buffer (up to the last backslash found in
  whatever is there); ours starts the buffer empty, so the folder is the
  whole (empty) text. Also, an exception thrown by a callee (ThrowOutOfMemory
  for the CEvent, a string allocation) leaks the live local strings where
  the original's unwind map destroys them. Neither happens in practice.
- **GameConfig::ReadSettings 0x40d700 (r20-part1):** the original reads
  "CDAudio" twice (+0x5e = v != 0, +0x5f = v > 1) and its ScrollSpeed range
  check (below 1 and above 10) can never be true; both kept as they are.
- **GameConfig::ReadCampaigns 0x410370 (console-r12):** the original's two
  value types (ebp-0x48 / ebp-0x4c) are uninitialized: when a value is
  missing (or its QueryValue throws) while the other one exists, the
  original tests stack garbage for REG_BINARY (3) and would decode the
  buffer's template text if it happened to be 3; ours start at 0. The
  in-process test scrubs the stack first, the emulator spec zeroes the two
  slots.
- **CSiedlerMainWindow (mainwindow.cpp) left after round 13:**
  Window_sub_45dff0 only (a map checksum check over the table
  0x69aba8..0x69af50, 12-byte entries {name pattern, checksum, size}; it
  calls the lobby functions 0x444580 and 0x441690, so it waits for the
  network work). SetGameCursor (was vf28) and OnMessage (was vf30) were
  done in round 13.
- **Win32 leftovers after wip/console-r10:** done in console-r12
  (manual starts in re/extra_functions.tsv): the CD callback window's
  procedure 0x615bd0, CTimer's TimeProc 0x60d640; and
  CWin32Waitable::WaitForDispatchingMessages / MsgWaitFor 0x60c2c0 /
  0x60c3e0; the bag's own waits 0x60da30 / 0x60dcd0 in console-r13
  (their catch(...) that frees the handle array and rethrows is a
  __finally in ours: the array and the CTimeout's message string are freed
  when the outer handler unwinds, not before it is searched for; the
  CTimeout block is not freed if a message string constructor throws).
  HandleUnhandledException x2 and CStructuredException were done in
  framework-r12.
- **CTimer, CCDAudio::CreateCallbackWindow, DetachModule,
  CMessageQueue::ProcessMessage, the main window's button handlers
  (wip/console-r10):** the VERIFY locations are not freed when the throw
  unwinds (as in the other ThrowLastError users); CTimer::CTimer deletes
  its CEvent block in the original's unwind map if the CEvent constructor
  throws (it can't), ours doesn't.
- **Network-side GameParams.cpp functions skipped by decision:**
  RemoteSetup 0x4322e0, ResolveTeamRequests 0x4360e0 (called by
  GameSetup_sub_435820 / Net_sub_49f5a0), GameSetup_sub_4342a0 / 434690 /
  434a00 / 434ec0 / 435820 / 435e90 (the GameConfig lobby accessors
  0x412380 / 0x4125c0 were done in console-r13).
- **Unverified callees used as original code:** GameSetup_sub_4382a0 (a
  team vector resize) from GameSettings::TeamLayoutKind (its team test
  Dirk::CTeam::FitsPlayerCounts 0x4a0950 is ours since wip/dialog-r12).
- **CConsoleThread::EnterMenus 0x405450:** the original's EH frames free a
  block whose constructor throws; ours has none (only on the way to a
  fatal error, as the string temporaries in msvc6/string.h).
- **CGameData::PushUiFeedback with an out-of-range count (wip/events-r8):**
  with world +0x15394ac outside 0..10 the original faults at 0x4febef,
  our replacement doesn't (found by the ProcessEvents specs on random
  worlds; the specs keep the count in range). Never in a real game.
- **ProcessEvents frame leftovers (wip/events-r8):** the command bytes the
  original never writes (byte 3, the tails), the chat message bytes 6/7,
  F5's slot158, the work-area and area-search tiles read before they are
  written in a call are the caller's stack in the original, 0 in ours
  (re/process_events.md "Locals that live across events").
- **ProcessEvents CountMilitaryBuildings overflow (wip/events-r8):** an
  owner >= 20 writes past the 20 counts into the frame's chat buffer in
  the original; ours has room for 256 (no overflow). Can't happen in a
  real game.
- **Framework classes left after framework-r12:** Win32::CThread::Execute
  0x60e2d0 stays original on purpose: it is the body of every thread
  (OnStart, Main, OnExit) under a try block with four catch clauses
  (CException*, a CStructuredException copied by value into the static
  0x7e8e30 by the guarded static initialization at 0x60e353, `...` and
  STL exceptions, each passing a kind to slot 8 HandleUnhandledException);
  it is hookable (the hooks are installed in DllMain before any thread
  starts, and no branch enters its first five bytes), but our replacement
  would have to catch the game's own C++ exceptions by type (MSVC 6.0
  throw infos, catch by value with the copy constructor 0x6103c0). The
  same holds for CCDAudio::Init 0x615520 (+ its false start 0x615601: two
  catch blocks for CException* that log "CD: Error during open: " and
  close the device). Both need a way to reproduce the original's catch of
  game exceptions (e.g. an SEH filter that matches the throw info's
  catchable types) before they can be replaced. framework-r12 did the
  rest: HandleUnhandledException (both), the CStructuredException members
  and the SE translator, CGameThread::CGameThread, CMessagedThread::Start
  and CApplication::DetachFromMedium. Known difference of those: their
  operator new blocks are not freed by an unwind when a constructor throws
  (the original's EH frames do; only on the way to a fatal error).
  framework-r11's in-process tests stub CObject's destructor, so the EAX
  of ~CWin32WaitableBag (0x60b5a0's, passed through ~CObject) is compared
  by the emulator spec only.

- **Lobby protocol checks (protocol-r14, net/protocol_messages.cpp):** a
  failed check (CheckFailed / CheckFailedFormatted before ThrowDataError
  0x5ffcc0 / 0x5fff00) leaked its two std::string temporaries; the
  original's EH frames free them. Fixed in r21-part4 (a __finally frees
  them while the exception unwinds, message first, as the originals'
  unwind maps do), since the receive loop 0x6075b0 catches the CDataError
  and the lobby goes on. The "leaks the two strings" notes below on
  CheckFailed users are out of date for these two strings.
- **ThrowIfDPFailed / ThrowIfDDFailed (graphics/directx_surface.cpp,
  ThrowGameException) do not free the exception block when the
  exception's constructor throws** (found by session-r15): the originals
  0x5bb890 / 0x405d10 have an EH state that deletes the 0x20-byte block
  then (e.g. an allocation failure inside CDirectPlayException's string
  members). CGameNetSession::DPClose's inlined copy does it
  (ThrowDirectPlayError, directx_netsession_game.cpp); give
  ThrowGameException the same unwinding and a test with a failing
  allocation inside the constructor.
- **Session group left after round 16 (session-r16):** session-r16
  verified 31 functions of `python tools/round_groups.py session`
  (watcom/protocol_vectors.cpp: the CLMGeneric / CPlayerIndex /
  CLMMessageBlock vectors' bare_resize, index checks, copy and insertAt;
  game/net/protocol_index.cpp: scalar deleting destructors, CLobbyProtocol
  HasPlayer/GetPlayerKeyAt/GetPlayer/OpenPlayer/AnswerPlayer, the message
  block dictionary helpers; game/net/protocol_player_state.cpp:
  CPlayerProtocol Reset/Open/Answer/ReceiveBlock/TakeNextBlock/
  SendAcknowledgements/SendQueuedMessages/AcknowledgeUpTo). 38 remain:
  netsession 0x5bacb0, 0x5bb753 (Startup tail), 0x5bbd60, 0x5bbfe0,
  0x5bc310, 0x5bcad0 (see evidence.md, session-r15); protocol.cpp
  0x601500, 0x601550, 0x601810, 0x602e40, 0x603580, 0x603c20, 0x603f20
  (CPlayerProtocol constructor), 0x604120 (destructor), 0x604790,
  0x6049c0 (calls SendQueuedMessages), 0x6051d0, 0x605600, 0x605a40,
  0x605e90, 0x606050, 0x606310 (the send/receive state machine),
  0x606630 / 0x606ae0 (CPlayerIndex copy / operator=), 0x606970 /
  0x606a10 (CPlayerIndex open / answer), 0x606e00 / 0x606ef0
  (CLobbyProtocol constructor / destructor), 0x606ff0, 0x607390 (a loop
  over the index calling 0x6049c0 and removing closed players: checked
  index inlined three times, straightforward with the kit), 0x6075b0,
  0x6079d0, 0x6081b0, 0x6091c0, 0x609420, 0x609600; 0x60b2d0, 0x60b840
  NarrowToWideString. No known differences found by session-r16.
- **Menus::CNetThread::ResetSessions 0x461a20 (neta-r17,
  net/menu_net_thread_lists.cpp):** the original resets the chosen session
  (CMenuSharedData +0xcc) from a local CRunningSession whose bytes +4..+0x4f
  NetSession::Init_5bb040 never writes, so 0x4c bytes of its stack land in
  +0xd0..+0x11b; ours writes zeros (uninitialized stack data rule). The
  menus read the chosen session only after SelectSession 0x460420 has
  overwritten it. The in-process test masks those bytes and does not record
  the local passed to string::assign (its padding bytes are stack leftovers
  too).
- **net group, rows below 0x466230, left after neta-r17:** done in
  neta-r17: 0x460120, 0x461a20, 0x462650, 0x4653f0
  (net/menu_net_thread_lists.cpp), 0x463510 / 0x463dd0
  (watcom/running_session_vector.cpp), 0x434690, 0x434a00, 0x434ec0,
  0x435820 (ui/game_settings_player_update.cpp), 0x435e90
  (ui/game_settings_request_stamp.cpp), 0x4342a0 (AddNetPlayer). Left, all with C++ EH frames
  around many string temporaries or DirectPlay calls with catch blocks:
  the CConsoleThread startup/registry code (0x404b60 (0x405e50
  ParseCommandLine done in r18-part1),
  0x406420, 0x407c30, 0x408f10, 0x409270 (0x40b3f0, 0x40d700, 0x410da0 done in r20-part1),
  0x4116c0: a WinSock check with a catch(...) that clears +0x39), GameSettings::RemoteSetup 0x4322e0, ResolveTeamRequests 0x4360e0,
  Window_sub_45dff0 (map-name strings), Menus::CNetThread vf09 0x45f4c0,
  OpenSession 0x4605f0, 0x460e80 (connection start), CreateSession
  0x4611e0 (a try/catch whose continuation Ghidra split off as 0x461410)
  and 0x461f60 (likewise: 0x462127 and 0x46241f are its catch
  continuations, not functions; 0x4609a9 / 0x460b2a are inside
  OpenSession), the CFTPThread constructors 0x464a10 / 0x464df0 and its
  Run 0x465520 (0x465e2d is inside it). The identified rows of the list
  (the _tail false starts, NoOp_ret8, vf25, 0x40a810, 0x466200) need no
  work. Good next step: ResolveTeamRequests with the member
  test kit (game/ui/member_test_kit.h) as in game_settings_player_update.cpp.
- **CLobbyManager::MoveSelection 0x457330 (lobbydialogs-r17,
  ui/lobby_manager_members.cpp):** when the move is impossible (up at the
  first entry, down at the last, or an invalid direction whose assertion
  returned) the original never writes its local key and then stores that
  stack dword into +0xf28 (selected key) and returns it, or (when the
  selected entry is in the skip list) searches the entries for it and
  stores the found index in +0xe00. Ours uses 0 (rule "Uninitialized stack
  data in general"). Harmless: the lobby dialog's scroll buttons go through
  GetSelectionPosition 0x457570 first, and the result is only the lobby
  list's selection (UI state). The in-process test scrubs the stack before
  each call, the emulator starts with a zeroed stack, so that path is
  compared with key 0. GetSelectedStrings 0x457790 and MergeGroupLists
  0x4570f0 (same file) drop the original's SEH frame: when a callee throws,
  the original destroys its local vector and the half-built result, ours
  doesn't (a leak only, after an exception the lobby doesn't survive).

- **Menus::StopBriefingAudio 0x4979e0 (netdialogs-r17):** the allocator
  bytes of its two local strings are uninitialized stack bytes in the
  original (`[esp+3]`, `[esp+0Bh]`), 0 in ours. They never leave the
  function (the strings are destroyed before it returns; MSVC 6's
  allocator is never read), so nothing is masked; rule "Uninitialized
  stack data in general" (docs/reimplementation_notes.md).
- **Lobby_ShowMessage90159 0x439f40 (netdialogs-r17):** the same for its
  local message string and the two temporaries (`[esp+0Fh]` copied into
  each): 0 in ours, never read, nothing masked.
- **CDrawer::StopVideo 0x498d60 (netdialogs-r17):** the same for its
  alias string and temporaries (0 in ours, never read).
- **CMapSelectDialog::GetSelectedMap 0x481e90 (netdialogs-r17):** with
  +0x2690 set the original returns AL = that flag with the upper bytes
  of the SEH chain head (a stack address) its prologue loaded into EAX;
  ours the flag zero-extended. Its callers (CGameSetupDialog 0x487988,
  0x487cb9) do not read EAX; the test compares AL on that path.
- **CMainMenu::OnHelpButton 0x4763c0 (netdialogs-r17):** the allocator
  bytes of its three local strings (uninitialized `[esp+9]`..`[esp+0Fh]`
  passed to the default constructor 0x407880): 0 in ours, never read.
- **Session group, round 17 (session-r17, net/protocol_lifetime.cpp,
  framework/wide_strings.cpp):** CPlayerIndex::Open / Answer 0x606970 /
  0x606a10 do not free the 0x2ac-byte CPlayerProtocol block when its
  constructor throws (the original's EH frame does; same class as the
  first item); CLMMessageBlock::GetSize 0x601550's failed check leaks its
  two strings (as the "Lobby protocol checks" item); NarrowToWideString
  0x60b840 writes 0 as the result's allocator byte, the original copies
  an uninitialized stack byte (reimplementation_notes.md, uninitialized
  stack data; masked in the test and spec). CPlayerProtocol::
  ReceivedOpenConnection 0x605e90 (verified r18-part7; the heap byte
  that differed was the erase of ~string 0x401b60, now called as the
  original's unwinding does). Ours also destroys the message string just
  before the throw (the original's unwinding does it after), a throwing
  CReparseError constructor leaks the block and the string, and the
  state-1 path without the flag returns 0 (the original leaves its SEH
  frame pointer's upper bytes in EAX, AL 0). No emulator spec yet (the
  emulator ends the run at _CxxThrowException, so it never sees the
  original's unwinding delete).
  CLobbyProtocol::AdjustPlayerTimeout 0x6091c0: its failed check leaks
  the two strings (as the other protocol checks).
  CLobbyProtocol::AcknowledgeMessageIds 0x609420: an exception inside
  (an allocation failure in the vector copy, or a callee throwing) leaves
  the local id vector's block; the original's EH frame frees it.
  CPlayerProtocol::CheckIdle 0x606310: its failed check (ThrowSyncError)
  leaks the two strings, whose allocator bytes are 0 in ours and stack
  leftovers in the original.
  CPlayerProtocol::ReceivedCloseConnection 0x606050: its failed check
  leaks the two strings. Its check text names the states: 3 is
  iStateOpen and 5 iStateCloseMe, so protocol_player_state.cpp's
  kStateRefused (3) and the kStateCloseFrom3/4 / kStateClosedFrom3/4
  constants should be renamed (backlog for the merge or the next round).
- **CNetSession (netb-r17):** the constructor 0x46f9c0 stores an
  uninitialized frame byte as the allocator byte of the strings +0x108 /
  +0x118 (ours: 0; never read). SendPlayerSetups 0x4718b0 sends the
  header's byte 3, each 24-byte entry's byte +0xb and one byte past the
  last entry (the size is 5 + 24 * count) from frame bytes it never writes
  (ours: 0); the tests mask exactly those bytes. OnDeletePlayer 0x470980's
  catch (...) { log "LOB: GetPlayerFromId.5"; throw; } around GetPlayer
  logs from an SEH filter in ours (search phase, before the unwind).
- **Lobby string allocator bytes (lobby-r17):** CSocketAddress::GetText
  0x5ecee0 (net/lobby_address_text.cpp) gives its result the allocator
  byte of an uninitialized frame byte (ours 0; masked in the test and the
  emulator spec); the pair insertAt 0x5e0ea0 has the appended element's
  second allocator byte from an uninitialized frame byte, as 0x5f40f0
  (ours 0). Allocator bytes carry no behaviour (the empty allocator).
  Not reproduced either: the unwinding of 0x5eca70 / 0x5ecee0 /
  0x5dc870 on a throw (out of memory only). CLobbyClient's constructor
  0x5dc870 reproduces the inserted addresses' allocator byte (the low
  byte of its local's stack address) from _AddressOfReturnAddress().
- **~CLobbyClient's EAX in-process (lobby-r17):** 0x5dca40 returns the EAX
  of its last vector destructor (~CObject 0x610330 leaves EAX alone; the
  emulator spec compares it). In-process the original calls our
  Win32_CObject_Destroy, which is `void` (EAX whatever the compiler left),
  so LobbyClientDestroy_MatchOriginal does not compare EAX. The only
  caller, the scalar deleting destructor 0x5dca20, ignores it.
- **RequestCreateSessionTCP's by-value string (r18-part3):**
  CMenuSharedData::RequestCreateSessionTCP 0x467c80
  (net/menu_shared_create_tcp.cpp) passes the CTCPConnectionShortcut
  constructor 0x5bacb0 a std::string by value whose first dword is the
  allocator byte plus three uninitialized frame bytes (ours 0); the
  constructor never reads them. The test masks exactly those bytes.
- **SendStepMessages' frame bytes (r18-part3):** CNetThread::SendStepMessages
  0x46b270 (net/net_thread_send_steps.cpp) passes Net_sub_46b5d0 its
  flag as a dword whose upper three bytes are uninitialized frame bytes
  (ours 0; the callee tests the low byte only), and its 0x58-byte status
  buffer is uninitialized unless FillPingInfo filled it (ours zeroed;
  0x46b5d0 reads it only with the flag; Net_sub_46b940 gets it on the
  client path, not analysed yet). The test masks both.
- **EnterSession's allocator bytes (r18-part3):** Menus::CNetThread::EnterSession
  0x460e80 (net/menu_net_thread_enter.cpp) builds two empty strings whose
  allocator bytes come from never-written frame bytes (ours 0); the test
  compares CreateLocalPlayer's string arguments without that byte.
- **LeaveSession's allocator byte (r18-part3):** Menus::CNetThread::LeaveSession
  0x461c00 (net/menu_net_thread_leave.cpp) builds string("") with the
  allocator byte of a never-written frame byte (ours 0); its only user,
  CLobbyManager::ChangeState, never reads it.
- **CDirectPlay::EnumSessions' name allocator bytes (r18-part5):**
  0x5bbd60's result is filled by CopyPart 0x463dd0, which gives every
  copied name the low byte of the source vector's address as its
  allocator byte; the source is EnumSessions' stack temporary, which sits
  elsewhere in our frame (game/framework/directx_netsession_game.cpp), so
  that byte differs (masked in DirectXGameNetSession_MatchOriginal).
  Could be reproduced from _AddressOfReturnAddress() as CLobbyClient's
  constructor does. Allocator bytes carry no behaviour.
- **CGameNetSession::OnDestroyPlayer's temporary (r18-part5):** 0x5bcad0
  builds a CPlayer temporary from two by-value strings; the second one's
  allocator byte is an uninitialized frame byte (ours 0). It only reaches
  the temporary on the stack, which is destroyed unused.
- **Win32::CCDAudio::Init 0x615520 (r18-part7,
  framework/win32_cdaudio_init.cpp):** its catch (...) around
  SetTimeFormatTMSF (Close, rethrow) runs Close in the SEH filter, i.e.
  before the frames below Init are unwound (they have nothing to unwind)
  and still before any outer filter, as after the original's rethrow.
  The CMCIException catches run after the unwinding, as in the original.
- `LobbyClient::CLobbyClient::GetLobbyServerNames` 0x5dccb0 (r18-part7,
  `net/lobby_server_names.cpp`): when a callee throws (only on an
  allocation failure), the original's unwinding destroys the temporary
  server vector and the local name vector; ours leaks them.
- **CNetSession::SendTypedKeys 0x471ed0 (r18-part4):** the type 0x1b
  packet's bytes +1 and +3 are never written by the original (two bytes
  of its frame are sent); ours sends 0 (the test masks them; the
  receiver reads the type and the keys only). More than 1022 keys would
  overflow the original's frame; ours copies at most 1022 and sends the
  same size.
- **CNetSession::SyncPlayerList 0x471a60 (r18-part4):** the Del-Sync
  loop searches the dictionary with the id of the last settings record
  (a stale local); with no record at all that local is uninitialized in
  the original, ours uses 0. The settings always hold the local player
  while a session runs; the test always has at least one record.
- **CNetSession::SendAliveToPlayers 0x4715b0 (r18-part4):** the type
  0x10 message's bytes +1, +3 and +5..+7 are never written by the
  original (frame bytes are sent); ours sends 0 (masked in the test).
- **CLobbySession handlers' ASSERT(lpFrom == lpServer) allocator bytes
  (r18-part6).** In vf35_sub48 0x5d7d60 (and the handlers built the same
  way) the assertion's file and condition strings take their allocator
  byte from uninitialized frame bytes; ours use 0 (rule "uninitialized
  stack data in general"). Only the thrower's copies (the exception
  object) could carry them; the in-process tests stub the thrower.
- **CLobbyManager's constructor 0x4506c0 (r19-part2).** The allocator
  bytes of the member strings +0x10 and +0xdb4 (and of the locals) come
  from uninitialized frame bytes ([esp+3], [esp+0xe], [esp+0xf]); ours
  stores 0 (rule "uninitialized stack data in general"; MSVC 6's
  allocator is empty, the byte is never read; the test clears both bytes
  after each run). The EH unwinding of a throwing member constructor
  (EH map 0x637814) is not mirrored, as in CLobbyManager::Start.
- **CCreatePlayerDialog's constructor 0x43bf90 (r19-part2).** The three
  empty strings passed by value to the CEditControl constructors are
  built in place by string_from_cstr 0x401a10, which leaves the
  allocator byte as it was on the stack; ours passes 0 (never read).
  The EH unwinding (funcinfo 0x6346c3) of a throwing member constructor
  is not mirrored.
- **String _Copy on allocation failure (fix-netsession, 2026-12-04):**
  the original `_Copy` 0x402270 keeps try state 0 active after `new`,
  and MSVC 6's `catch(...)` also catches access violations, so writing
  through a null block runs its catch (which allocates again); our
  `String_Copy` has no catch (its comment "the catch branch never runs"
  is probably wrong). Only on out of memory. Related fragility: unwinding
  inside an `__except` filter (`UnwindCall`) turns a fault during the
  unwind into infinite recursion. The DirectXGameNetSession test now
  fails only allocation 0 for TcpShortcutConstruct because of this.
- **CMainMenu button functors and CheckSerialNumber (r19-part4):**
  OnTutorialButton 0x4753c0, OnOptionButton 0x475640,
  OnCampaignButton 0x475a20 and CheckSerialNumber 0x476920 build local
  std::strings whose allocator bytes are uninitialized frame bytes in
  the original (OnCampaignButton's main string: the sender's low byte,
  reproduced); ours use 0 (rule "uninitialized stack data in
  general"). The bytes stay in the stack strings and never leave the
  functions; OnTutorialButton's ReadPartySetup flag byte is never read
  back. The in-process tests compare everything else (no emulator
  specs for these five).
- **Protocol leftovers done by r19-part7 (in-process scene tests, no
  emulator specs):** CLMMessageBlock::GetMessages 0x601810,
  CPlayerProtocol::HoldBackMessagesFrom 0x605600, CLobbyProtocol::
  SendMessage 0x606ff0, OnOpenConnection 0x609600, CPlayerProtocol::
  ReceivedAcknowledge 0x6051d0 (net/protocol_block_messages.cpp,
  protocol_send_message.cpp, protocol_open_connection.cpp,
  protocol_received_ack.cpp) and CUDPSession::Receive 0x5ee5d0
  (net/lobby_udp_receive.cpp; its SOCKET_ERROR case is not tested). Known differences, as in the other protocol
  checks: the failed checks' strings (GetMessages lines 311 / 323,
  ReceivedAcknowledge line 1291) leak in ours; the tests do not generate
  those cases. GetMessages' catch(...) dump is an SEH filter (it logs
  before the loop's temporary is unwound; the logs do not depend on it).
  Still left in protocol.cpp: CPlayerProtocol::Update 0x6049c0 (timeGetTime
  through the import 0x655358 and the skip-list iterator: needs a fake
  clock and a built dictionary), the receive path 0x6075b0 (catch blocks
  with funclets) / 0x6079d0 / 0x6081b0.
- **r19-part3: CheckMapChecksum 0x45dff0, CLobbyManager::CreateGame
  0x4542c0 and HostGame 0x454780 (ui/map_checksum_check.cpp,
  ui/lobby_manager_create_game.cpp):** the local strings' allocator bytes
  are uninitialized frame bytes in the original, ours 0 (they never leave
  the frame). CreateGame's stack group (CGroup_full 0x5da8a0) copies the
  entry fields CGroupEntry 0x5e3aa0 leaves unset (sin_zero +0x0c..+0x13,
  +0x38, +0x3c) from the frame before SwitchGroup gets it: the in-process
  test does not compare those group words (and the strings' allocator
  words, the padding after unk28). SwitchGroup copies the group into the
  manager, so these bytes differ there as stack leftovers do in the
  original; nothing reads them (the address part is sockaddr padding).
- **CConsoleThread::CheckWinsock 0x4116c0 (r19-part1):** the local
  CSocketAddress(0, 0) temporary's sin_zero bytes (+0x0c..+0x13) are
  never set by its constructor; the original copies its uninitialized
  frame bytes into the address passed to bind, ours zeros. bind ignores
  sin_zero; the test compares the rest of the sockaddr.
- **CLogonDialog::LogOn 0x43a130 (r19-part1):** the check box state is
  IsChecked's AL stored into the low byte of an uninitialized frame dword
  (0x43a2e5) and passed on as the whole dword (SetByte24, the
  CLogonStatusDialog constructor, SetLobbyLogin); ours has 0 above the
  low byte. The callees use the low byte; the test compares the low byte.
- **CGameLaunchDialog::CheckLobbyConnection 0x490f30 (r19-part5):** its
  five local strings (the lost-connection message, the empty login name
  and password and their temporaries) take their allocator byte from an
  uninitialized frame byte; ours use 0 (rule "uninitialized stack data in
  general"). The byte is only copied between the locals; the test records
  the strings passed to ShowMessageBox / SetLobbyLogin by contents.
- **CMapSelectDialog::SetCurrentMap 0x481ae0 (r19-part5):** the three
  temporaries of the map number's text take their allocator byte from an
  uninitialized frame byte; ours use 0 (rule "uninitialized stack data in
  general"); the byte is only copied between the locals, the test records
  the text passed to SetText by contents.
- **CLogonStatusDialog's constructor 0x43a5a0 (r20-part1).** The
  string passed by value to CStaticText::SetText (and the two
  temporaries the original copies the text through) take their
  allocator byte from the low byte of the argument's stack address;
  ours passes 0 (never read; the test leaves that byte out). The EH
  unwinding (funcinfo 0x6342a1) of a throwing callee is not mirrored:
  the shared data's lock would stay held and the members built so far
  undestroyed (the callees throw only on fatal errors).
- **CLogonDialog's constructor 0x438d70 (r20-part1).** The EH unwinding
  (funcinfo 0x633fed, states 0..0xd) of a throwing callee is not
  mirrored (members built so far stay undestroyed).
- **CDownloadDialog's constructor 0x43cad0 (r20-part1).** Its EH
  unwinding (funcinfo 0x63482d) is mirrored except state 4's action (a
  DebugLog call the original makes when the inlined resize of the first
  server string throws, i.e. only when that resize runs out of memory).
- **CCreateGroupDialog's constructor 0x43d9a0 (r20-part1).** The three
  captions' strings (and their temporaries) take their allocator byte
  from the low byte of the mostDerived argument's slot, which by then
  holds a stack address (0x43dad2); ours 0 (never read; the test leaves
  that byte out). The EH
  unwinding (funcinfo 0x634a99, states 0..0x1f) of a throwing callee is
  not mirrored (members built so far stay undestroyed).
- **CLogonStatusDialog::OnPoll 0x43adb0 (r20-part1).** Its message and
  status strings and their temporaries take their allocator byte from
  uninitialized frame bytes, and Login's result dword is uninitialized
  until Login writes it; ours use 0 (never read; the test records the
  strings by contents). When a callee throws inside one of the two try
  blocks while a message string is alive, the original's unwinding
  destroys that string, ours leaves it (the exceptions the catch blocks
  take come from Login / GetLobbyServerNames, before any string exists;
  the serial number string alive around SetTexts is destroyed as in the
  original); the function's locals (the three vectors and the lock) are destroyed on
  any exception leaving it, as in the original. The first catch block's
  `throw;` for unhandled error codes is a filter that passes them on
  (same outcome: the outer handler gets the same exception).
- **GameSettings::ResolveTeamRequests 0x4360e0 (r20-part1).** The EH
  unwinding of a throwing callee (the lock, the setup copy and the local
  vectors) is not mirrored.
- **GameSettings::RemoteSetup 0x4322e0 (r20-part1).** The substring
  temporary of the savegame folder takes its allocator byte from an
  uninitialized frame byte; ours uses 0 (never read). The EH unwinding
  of a throwing callee (lock, map file, strings) is not mirrored.
- **~CLobbyDialog 0x441850 (r20-part1).** No exception frames: a
  throwing member destructor doesn't run the rest. The two empty login
  strings' allocator bytes (uninitialized frame bytes) are 0 in ours.
- **CLobbyDialog's constructor 0x43e800 (r20-part1).** The local strings'
  allocator bytes (copies of whatever the original's argument slot
  [esp+0x78] holds at that point) and the edit lines' by-value strings'
  ones (uninitialized) are 0 in ours; the member string +0x5e38's is
  mirrored. CButton::SetChecked gets 0 / 1; the original pushes a whole
  register whose upper bytes are leftovers (the callee reads the low
  byte). The EH unwinding (funcinfo 0x63515f, states 0..0x86) of a
  throwing callee is not mirrored.
- **CConsoleThread::EnterState 0x404b60 (r20-part1,
  console_enter_state.cpp).** EnterMenus' argument is a dword whose low
  byte is the lobby flag; the original never writes its upper three bytes
  (an uninitialized frame dword), ours passes 0 there. The title string
  "S3" and its two temporaries take their allocator byte from an
  uninitialized frame byte (ours 0; freed before the function returns).
  The CDirectDrawException thrown on a failed SetCooperativeLevel /
  SetDisplayMode comes from DirectX::ThrowIfDDFailed 0x405d10 (the
  original inlines it; same object, throw info and frees).
- **CConsoleThread::RenameOldMultiplayerMaps 0x406420 (r20-part1,
  console_map_renaming.cpp).** The "other error" branch (a sprintf of the
  path string's four dwords and the result) is unreachable: the CRT's
  rename 0x61f2d0 returns only 0 or -1; ours keeps it.
- **CConsoleThread::RunPatches 0x407c30 (r20-part1,
  console_patch_runner.cpp).** The allocator bytes of fileName, keyName,
  folder, the sub key's name temporary and the VERIFY's location string
  are uninitialized frame bytes in the original, 0 in ours; the "KeyName"
  argument built by string(keyName, 0, npos) 0x408cc0 takes the low byte
  of keyName's frame address (different frames). All are freed unread.
- **CConsoleThread::InstallMissionCDGraphics 0x409270 and RunPatches
  (r20-part1).** The VERIFY location string's allocator byte is an
  uninitialized frame byte (ours 0, freed unread).
- **r20-part3 (net):** CNetSession::GetUsableConnections 0x46fca0
  (net/net_session_connections.cpp) and CNetThread::ReportSilentPlayers
  0x46de70 (net/net_thread_timeouts.cpp) and CNetThread::CorrectExecuteTo
  0x46d820 (net/net_thread_correct_execute.cpp) don't unwind their local
  vectors when a callee throws (DirectPlay errors, out of memory); the
  original's EH frames destroy them. Same class as the first item.
- r20-part3 (net): CNetSession::OnCreatePlayer 0x470490
  (net/net_session_add_player.cpp) sends zeros in the game setup packet's
  bytes the original leaves uninitialized (bytes 1 and 3, the map name's
  tail after its zero, and RandomMapParams' first four values when the map
  has no random-map chunk); a map name over 255 characters overruns the
  packet in both, into different neighbours.
- r20-part3 (net): CNetSession::ReceiveSetupMessage 0x470e10
  (net/net_session_receive_setup.cpp) sends zeros in bytes 1 and 3 of its
  LoadGameInfo request (uninitialized in the original) and passes zeros in
  the upper bytes of RemoteSetup's bool arguments 17 and 18 and of
  TypeChatKey's key (register leftovers in the original; the callees read
  the low byte / word). No unwinding of the map-name strings.
- r20-part3 (net): the CFTPThread constructors 0x464a10 / 0x464df0
  (net/ftp_thread_construct.cpp) don't unwind their bases, members and
  local strings when a callee throws.
- r20-part3 (net): Menus::CNetThread::RefreshSessionLists 0x461f60
  (net/menu_net_thread_sessions.cpp): when the selected session is
  reset, the original copies a fresh description whose words 1..19 are
  its own stack leftovers (words 4.. of the first one: the enumeration's
  description) into the shared data +0xcc; ours copies zeros for the
  leftovers (the same overlap otherwise). Exceptions other than
  CDirectPlayException* don't destroy the local vectors (no unwinding).
- r20-part3 (net): Menus::CNetThread::CreateSession 0x4611e0
  (net/menu_net_thread_create.cpp): the fresh session description copied
  into the thread's +0x74..+0xbf holds the original's stack leftovers
  (ours zeros); OpenGame's flag argument carries register leftovers above
  its low byte (ours zeros); no unwinding for other exceptions than
  CDirectPlayException*.
- r20-part3 (net): Menus::CNetThread::OpenSession 0x4605f0
  (net/menu_net_thread_open.cpp): a temporary string's allocator byte
  comes from a never-written frame byte (ours 0; no behaviour); no
  unwinding for other exceptions than CDirectPlayException*.
- **CLoadGameDialog::OnEntryChosen 0x47a860 (r20-part4):** the inlined
  string(string(text)) of the two savegame error messages passes an
  unwritten frame byte (esp+0x13) as the inner copy's allocator; ours
  uses 0 (rule "uninitialized stack data in general"). That temporary is
  assigned to the message and freed at once; its allocator byte is never
  read. The test records the message passed to ShowMessageBox by
  contents (and its own allocator byte, which comes from the index).
- **CLoadGameDialog::CLoadGameDialog 0x47a320 (r20-part4):** the
  SetChecked arguments are `sete al` / `mov cl, [+0x11c]` with the upper
  bytes left over from the previous call's EAX / ECX; ours passes 0 above
  the low byte (SetChecked reads only the low byte; the test compares the
  low byte).
- **CGameStatsDialog::CGameStatsDialog 0x491820 (r20-part4):** its local
  strings (the title's empty string, each row number's text and their
  string(string(chars)) temporaries) take their allocator byte from an
  unwritten frame byte (esp+0x13); ours use 0 (rule "uninitialized stack
  data in general"). Only copied between the locals; the test records
  the strings passed to the callees by contents.

- **CCampaignDialog::CCampaignDialog (0x478b90, r20-part4):** the inner
  string copies of the two text views take their allocator byte from
  graphicsData's argument slot, which the original reuses (text address,
  erase's leftover length); ours replicates that. The copies are freed at
  once and the byte is never read. The never-taken null branch of the ""
  constant is left out.
- **CDrawThread::PromptForCD 0x497040 (r20-part4):** the result string's
  allocator byte comes from an unwritten frame byte; ours 0 (rule
  "uninitialized stack data in general"). Never read.
- **CDrawThread::OnGameEnded 0x496190 (r20-part4):** CLogonDialog's
  `flag` and `extra` arguments are pushed as dwords whose upper bytes are
  unwritten frame bytes (only the low byte is set); ours 0 there. EAX's
  upper bytes are left over (AL = 1); ours 0. The local strings' allocator
  bytes (from esp+3 / esp+0x13) are 0 in ours.
- **CGameLaunchDialog::OnRemovePlayerCell 0x48c8b0, OnCloseSlotCell
  0x48cfd0 (r20-part4):** the message strings' allocator bytes come from
  unwritten frame bytes (esp+0x13, esp+0x37); ours 0. EAX is left over;
  ours 0 (CListViewFunctor::Invoke drops it).
- **CGameLaunchDialog::OnChatCell 0x48d620 (r20-part4):** TypeChatKey's
  character is pushed as EDX with only DX set (upper half left over);
  ours zero-extended (TypeChatKey reads the word). EAX left over; ours 0.
- **CMapSelectDialog::UpdateMapTypeTabs 0x482d00 (r20-part4):** the
  SetChecked flags are `sete` bytes whose upper bytes are left over from
  the previous call; ours 0 there (SetChecked reads the low byte).
- **CConnectionDialog::OnGameSelected 0x47ecc0, CGameSetupDialog::
  OnTeamSetupSelected 0x486ea0 (r20-part4):** EAX left over; ours 0
  (the functor's Invoke drops it).
- **CConnectionDialog::OnIdle 0x47e270 (r20-part4):** the local strings'
  allocator bytes come from unwritten frame bytes (esp+0x12, +0x13,
  +0x1b, +0x33); ours 0. EAX left over; ours 0.
- **CGameSetupDialog::ApplyTeamSetup 0x48a150 (r20-part4):** the inlined
  Watcom appends and index checks are made through the equivalent
  insertAt 0x428d10 / PtrVector_Index (the empty error hook 0x59f200
  calls they contain are left out). EAX left over; ours 0.
- **CMapSelectDialog::OpenSelectedMap 0x483760 (r20-part4):** the
  temporaries' allocator bytes come from unwritten frame bytes; ours 0.
  The two local WCValVector<int> are filled (random map) and destroyed
  unused, like the original. A string allocation failing inside it is not
  covered by the in-process test (it faults inside a recording stub); only
  the vectors' blocks fail there.
- **CGameSetupDialog::UpdateControls 0x488dc0 (r20-part4):** the
  temporaries' allocator bytes come from unwritten frame bytes (esp+0x12,
  +0x13); ours 0. The inlined Watcom index checks of the unchanged-count
  path are made through PtrVector_Index (the empty error hook 0x59f200
  calls left out). EAX left over; ours 0.
- **CConnectionDialog::CConnectionDialog 0x47bf20 (r20-part4):** the
  in-process test doesn't combine a failed allocation (which makes both
  versions fault on the null child) with a stub throwing during that
  unwind (terminate()).
- **CNationSelectDialog::CNationSelectDialog 0x476f10 (r20-part4):** in
  mode 1 the third text (0x90128) is built with allocator bytes from the
  argument string's own stack address (the original stores that address
  in the slot it reads them from); ours uses our copy's address, so the
  byte SetText receives differs. The test's SetText stub compares the
  contents only.
- **CMenuSharedData::RequestOpenConnection 0x467390 (r20-part2,
  net/menu_shared_requests.cpp):** the session description it resets is
  copied from a default CRunningSession (0x5bb040) that only sets its
  first dword and its name: the original copies 76 frame bytes (the
  destroyed local shortcut's and older calls' leftovers) into +0xd0..+0x11b
  of the shared data, ours zeros. The net thread opens a session with the
  description only when joining, after a chosen session or
  RequestJoinLobbyGame has overwritten it. The three requests' strings
  take uninitialized allocator bytes (ours 0); the by-value one reaches
  the CTCPConnectionShortcut constructor, which ignores it. Tests mask
  both.
- **CLobbyManager::TakeStatusMessage 0x452510 (r20-part2,
  ui/lobby_manager_status.cpp):** the group it builds from a status
  message (and the CGroup() it hands to ChangeState) live in the frame:
  the entry fields CGroupEntry 0x5e3aa0 leaves unset (group +0x3c, +0x40,
  +0x68, +0x6c), +0x78..+0x80 of CGroup() and the strings' allocator bytes
  are frame leftovers in the original, ours 0; operator= copies them into
  the chat or game group, where nothing reads them (sockaddr padding and
  unused words). The unwinding (73 EH states) is not mirrored; none of the
  callees throws in the lobby. Tests mask the words.
- **CLobbyDialog::UpdatePrivateChatSlots 0x44a590 and OnLeaveButton
  0x4427e0 (r20-part2):** the inline empty strings take uninitialized
  allocator bytes in the original (ours 0; freed before return, never
  read). UpdatePrivateChatSlots does not mirror the unwinding of its
  temporaries (26 EH states; only an out-of-memory in the text copies
  could throw).
- **CLobbyDialog::ProcessStatusMessages 0x4482d0 and OnJoinGame 0x4435f0
  (r20-part2):** the message-box strings take uninitialized allocator
  bytes in the original (ours 0; freed before return). The unwinding of
  their locks, groups and strings is not mirrored (only an out-of-memory
  could throw).

## r20-part2: lobby chat handlers (OnSendChat 0x443de0, OnPrivateChatButton 0x444f50, OnPrivateChatSend 0x445700)

- The local strings' allocator bytes are uninitialized frame bytes in the original; ours are 0.
- EAX of OnSendChat and OnPrivateChatSend is whatever the last `_Tidy` left (handler slots; callers ignore it); not matched.
- The unwinding (funcinfos 0x635b89, 0x635e0b, 0x635fa3) is not mirrored: only out-of-memory, or the "Invalid sender" assert of OnPrivateChatSend (which leaves only an empty string, no allocation), can throw.
- OnPrivateChatButton opens a chat only when the last slot (+0x5e78) is NOT -1 (sic, as the original tests it); kept.

## r20-part2: CLobbyDialog::ShowServerInfo 0x448d20, FillGameList 0x44aeb0

- The local strings' allocator bytes are uninitialized frame bytes in the original; ours are 0.
- ShowServerInfo's EAX is whatever the last `~string` left (its one caller ignores it); not matched.
- The unwinding (funcinfos 0x636894, 0x636d9b) is not mirrored: only out-of-memory can throw (ShowServerInfo's own ThrowOutOfMemory for the FTP thread is mirrored).

## r20-part2: CLobbyDialog::Refresh 0x449b40, OnChatCommandButton 0x446270

- The local strings' allocator bytes are uninitialized frame bytes in the original; ours are 0.
- OnChatCommandButton's EAX is whatever the last `_Tidy` left (a handler slot); not matched.
- The unwinding (funcinfos of Refresh and 0x636078) is not mirrored: only out-of-memory can throw.

## r20-part2: CLobbyManager::EnterState 0x451160

- The local strings' allocator bytes and the CGroupEntry's frame leftovers are uninitialized stack data in the original; ours are 0 (copied into the state's group by SetGroup, where nothing reads them).
- EAX is whatever the last call left (callers ignore it); not matched.
- The unwinding (funcinfo 0x637c9b) is not mirrored: only out-of-memory or the "Invalid zone" assert can throw, and the assert happens before anything is allocated.

## r20-part2: CLobbyManager::StartGame 0x455340

- The local strings' allocator bytes, the CGroupEntry's and CGroupInfo's frame leftovers and the bytes CGroup() 0x5da750 leaves unset in the option group are uninitialized stack data in the original; ours are 0 (the option group is passed to CreateGroup and copied by insert).
- EAX is whatever ~CGroup left (the one caller ignores it); not matched.
- The unwinding (funcinfo 0x638967) is not mirrored: only out-of-memory can throw.

## r20-part2: CLobbyManager::SetOption 0x4564a0

- The local strings' allocator bytes and the CGroupEntry's frame leftovers are uninitialized stack data in the original; ours are 0.
- EAX is whatever the last call left (the one caller ignores it); not matched.
- The unwinding (funcinfo 0x638c1f) is not mirrored: only out-of-memory can throw.

## r20-part2: CLobbyManager::Update 0x4532f0

- Verified in r21-part4 (in-process test LobbyManagerUpdate, emulator spec CLobbyManager_Update); the differences below remain.
- The local strings' allocator bytes, the CGroupEntry's frame leftovers and the bytes CGroup() leaves unset in the English theme group are uninitialized stack data in the original; ours are 0.
- A language (+0xde0) below 0 makes the original read its own frame below the seven theme names; ours treats it as no match (languages are 0..6).
- EAX is whatever the last destructor left (callers ignore it); not matched. The unwinding (funcinfo 0x6381e3) is not mirrored: only out-of-memory can throw.

## r21-part4: the lobby protocol's receive side (net/protocol_receive.cpp)

- CLobbyProtocol::ReceiveData 0x6075b0 passes three byte flags as dwords
  (ReceiveBlock's second argument, HandleBlockMessages' fifth and
  seventh); the original's upper three bytes are leftovers of its frame,
  ours are 0 (uninitialized stack data, 2026-12-04 rule). Every receiver
  reads the low byte only (ReceiveBlock, HandleBlockMessages, and deliver
  on through OnOpenConnection, ReceivedOpenConnection and Answer); the
  in-process test compares the low bytes, the spec records them by their
  low byte.
- ReceiveData and HandleBlockMessages 0x6079d0 return 0; the originals
  leave whatever the last call left (the callers ignore EAX).
- The failed checks' two strings (protocol::CheckFailed and
  CheckFailedFormatted) are now freed while the exception unwinds, with
  ~string 0x401b60 (message first, then the file name) as the originals'
  unwind maps do; earlier they leaked (see "Lobby protocol checks").

## r21-part3: CLobbySession handlers (OnRemovePlayerFromGroup 0x5d6af0, OnChatMessage 0x5d0800, OnChatMessage2 0x5d1610, OnAddGroupToGroup 0x5d2790, OnAddGroupToGroup2 0x5d3b50, OnResult 0x5cd820)

- The assertion strings', the inlined group searches' strings' and their temporaries' allocator bytes are uninitialized frame bytes in the original; ours are 0 (rule "uninitialized stack data in general"; only the throwers' copies and the local CGroup's copies see them). The in-process tests clear the stack below the call (test/stack_fill.h), so the original reads 0 there too.
- The local CGroup / CPlayer / CPrivateChat objects are zero-filled before their constructors in ours; the original's are uninitialized frame bytes, which the constructors overwrite (their stubs in the tests don't, and nothing reads them before an assignment).
- OnAddGroupToGroup / OnAddGroupToGroup2: the CStatusMessage and the CLMGetImageList request are built in reused frame slots in the original (the old strings' places); ours have their own locals. Only their addresses reach the callees (appended / sent by pointer); the tests record stack addresses as one marker.
- OnResult: the same (assertion strings' allocator bytes; status messages in reused frame slots in the original).

## r21-part1: Menus::CNetThread::Step 0x45f4c0

- The three local strings' allocator bytes are an uninitialized frame byte in the original; ours are 0 (passed by pointer to OpenSession / CreateSession, which assign from them; never read).
- The copy of the chosen session for OpenSession (0x45ffd0) takes the low byte of the local's address as its name's allocator byte; our local sits elsewhere (OpenSession owns and destroys the copy; never read).
- The unwinding (funcinfo of 0x6399f3) is not mirrored: when a callee throws (DirectPlay errors are caught inside the callees; only the asserts, VERIFY(PulseEvent) and out-of-memory reach here), the locals' buffers stay allocated.

## r21-part1: Menus::priv::CMainMenu::CMainMenu 0x474010

- The local strings' allocator bytes (the option button's texts, the static text's empty string, the version string passed by value to CStaticText::SetText) are an uninitialized frame byte in the original; ours are 0 (the callees copy or take over the text; never read).
- The original guards the construction of strings from constant texts with a null check that is never taken; ours leaves it out.

## r21-part1: Menus::priv::CFTPThread::Main 0x465520

- The allocator bytes of the local strings (folder, file), the VERIFY location strings and the temporaries built from texts are uninitialized frame bytes in the original ([ebp-0x11] / [ebp-0x12]); ours are 0. The by-value string passed to CRegistryKey::SetString is built over stack garbage in the original; ours has allocator byte 0. None of them is read.
- The original guards the strings built from constant texts with a null check that is never taken; ours leaves it out.

## b1-part1: DirectX::CDirectPlay::CollectSession 0x5bc310

- The CRunningSession copy constructor 0x45ffd0 takes its name's allocator byte from [esp+8] at entry, one slot past its only argument. In the original that slot is CollectSession's saved EDI (the low byte of its caller's register); in ours it is a slot of our frame (different in the Debug and Release builds). The allocator byte is never read. The emulator spec ignores those bytes (no self-test pairing yet).
