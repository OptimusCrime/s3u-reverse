# Logbook archive: December 2026

Session entries moved out of `LOGBOOK.md`, newest first. Nothing here is
current: the plan is in `LOGBOOK.md`. Search it (`grep`), don't read it whole.

### 2026-12-03 (64, part 3): round 16 part 3 (two agents), merged

From 771dde6. lobby-r16 11 (the CGamePlayerStatus vector members,
WCValSortedVector<unsigned int>::insert, the server-data and image
vectors' assign / insertAt, CLMGameStatus ctor, CUDPSession::AddSender,
the two list readers 0x5ec000 / 0x5ea0f0, whose copied strings get the
low byte of a local's address as allocator byte, reproduced), net-r16 12
(GamePlayerSetup chat line / typed keys / SendSetup, CNetBounceThread
ctor, CNetThread::SetTimesFromPing, CNetSession::OpenGame,
Menus::CNetThread OpenConnection / SelectSession, a vector index fix;
CNetBounceThread::Step 0x46f6f0 registered UNVERIFIED: the single-player
command echo, needs whole-game replays incl. -record / -play). Known
differences: unwinding when a constructor's callee throws, uninitialized
allocator bytes. Merge: append conflicts in five files. Evidence: Debug
build, full `--test` (due this part) 1656/1656.

### 2026-12-03 (64, part 2): round 16 part 2 (two agents), merged

From 62c9099. netdialogs-r16 14 (the destructors of seven big menu
dialogs incl. ~CConnectionDialog, Menus::CDrawThread ctor / dtor,
CLoadGameDialog::FillList, CListViewFunctor::Invoke, two vector index
fixes, a skip-list insert), session-r16 31 (the CLMGeneric /
CPlayerIndex / CLMMessageBlock vectors, CLobbyProtocol player members,
CPlayerProtocol Reset / Open / Answer / send / receive helpers). No known
differences. Leftovers listed in docs/todo/ui.md and
known-differences.md ("Session group left after round 16"). Merge: one
append conflict in specs/watcom.py. Evidence: agents' filtered tests and
`run.py --changed`; Debug build after the merge (full `--test` skipped
by the new policy). 14,300 verified, 74.00 % of the bytes.

### 2026-12-03 (64): round 16 part 1 (two agents), merged

Resumed with a smaller round to save tokens: two agents from 0504778.
lobbyclient-r16 15 (CGroup ctors / dtor / operator= / Clear / getters /
RemovePlayer, CLobbyClient::GetGroups, CChatMessage ctor / dtor, the
CImageDescription vector's bare_resize and base copy), lobbydialogs-r16
10 (CLogonStatusDialog Close / RunDownloadDialog, the create dialogs'
GetTexts, Lobby_ClearSerial, CLobbyManager UnlinkGameGroups /
GetSelectedText / JoinStateGroup, LobbyKeyedText, CLMGameDescription::
GetName). Known differences: uninitialized string allocator bytes and
CGroup::Clear's sin_zero (unread). Blockers noted in the backlog:
0x4570f0 / 0x457790 need an operator new stub for test buffers;
MoveSelection 0x457330 reads an uninitialized stack dword. Merge: append
conflicts only; fixed three re/functions.csv rows (0x5ed970, 0x5ee0c0,
0x5ee0e0) with an unquoted comma that crashed `source_files.py apply`
(inventory check doesn't catch it). Open: `run.py --self-test` stops at
"WrongDescribe: 0 matching symbols in s3re.map"; CDrawer_DrawPanel
needs `--full` time (cleanup phase). Evidence: Debug build, `--test` 1620/1620.

### 2026-12-03 (63, part 3): round 15 (network, part 2), merged; paused

Six agents from fa643c7; 347 functions verified, none unverified:
netdialogs-r15 76 (net help types, Menus::CDrawThread / CDrawer members,
dialog members and destructors), session-r15 56 (DirectX netsession:
CConnectionShortcut, CRunningSession, CGameNetSession, CPlayerIndex,
CGameLocalPlayer / CGameRemotePlayer; in-process tests only; new test kit
test/scene.*), net-r15 22 (CNetThread Step / ProcessLogicMessages /
ReceivePackets, Menus::CNetThread, CNetSession small members; the
lockstep loops and CThread::Execute left original on purpose), lobby-r15
78 (CLM field getters, CSocketError, CSocketAddress Resolve / compare,
CUDPSession), lobbydialogs-r15 78 (lobby record vectors, CLobbyManager
and dialog members / destructors, CSiedlerMainWindow ctor / dtor /
Create), lobbyclient-r15 37 (CHelperThread lifetime, ~CLobbySession,
CPlayer / CLobbyClientError, lobby vector members). Found: our
ThrowGameException leaks the exception block when the exception's
constructor throws (known-differences.md). Merge fixes: kLpPlayer and
kWCValOrderedVector_CChatMessage declared twice; superseded backlog
items removed. Evidence (minimal policy): Debug and Release build,
`--test` 1610/1610. The user paused the work after this round.

### 2026-12-03 (63, part 2): round 14 (network, part 1), merged

Five agents from 0ef498a; 342 functions verified, none unverified:
lobby-r14 83 (WinSock loader and wrappers, CLMMessageHandler dispatch and
the 35 unhandled handlers, CLM request constructors, CSocketAddress),
session-r14 34 (WinINet wrappers, CInternetHandle / CInternetConnection /
CFTPSession, DirectPlay CLocalPlayer / CRemotePlayer), protocol-r14 73
(CLMGeneric and protocol messages, CLMMessageBlock, CPlayerProtocol /
CLobbyProtocol small members, the Watcom skip-list operations, also used
by CMapFile and the sound cache: base_random_level counts a run of zero
bits in one step, same result), net-r14 65 (CNetThread / CNetBounceThread
/ CNetSession small members, CRC32, CEventFile, GamePlayerSetup network
members, net vectors), lobbyclient-r14 87 (CLobbyClient forwarders,
record getters / setters, CPrivateChat, CLobbySession small members,
lobby containers). Known differences added: CPlayer() string allocator
bytes, a leak of two strings before a protocol fatal error. Merges: only
append conflicts (specs, CMakeLists, texts / vtables / globals, csv,
backlog), kept both sides. Evidence after the merge (minimal policy):
Debug and Release build, `--test` 1552/1552.

### 2026-12-03 (63): round 13 (non-network leftovers), merged, evidence

Four agents from 98de2c4; verified 13,437 -> 13,546 functions (80.59 %
excluding the platform library; 69.06 % of those bytes), identical in a
whole-game check 11,968 -> 11,997 (51.97 %).
- wip/game-r13 -> 36a4007: 8 functions: AI::SendPrioritizeSite (naked
  thunk copying the original's uninitialized stack bytes 3, 6, 7; the
  blocker is resolved, differences in docs/todo/known-differences.md),
  T_ECONOMY_AGENT::Run / UpdateMaterialShortages,
  COMP_EmergencyPowersActStone, CSiedlerMainWindow::SetGameCursor /
  OnMessage, the chat vector's index, Credits::FileHandle::Destroy.
- wip/ddraw-r13 -> 21f19ac: 54 functions: DirectX::CDirectPlay and
  CPlayer, the DirectX exceptions, the lobby error classes (SoundData.cpp
  range), CLobbyServer, CHelperThread OnStart / Main. Corrections:
  DPConnect / DPLConnect return ThrowIfDPFailed's EAX; Connect's try covers
  only DPLConnect; CPlayer::operator< compares case-folded copies.
- wip/console-r13 -> babdc8e: 26 functions: CMenuSharedData locks and
  lobby state, CNetThreadBase, GameConfig WriteCampaigns / serial / lobby
  login, the WinINet loader, the waitable bag waits.
- wip/libs-r13 -> a7aa2c6: 25 functions: the scanf engine _input and
  helpers, the float conversion internals, atexit, _CxxThrowException,
  __EH_prolog / _chkstk / _longjmp, Watcom deleters, PaintLib raiseError;
  every CRT `report` candidate is done. Harness: Outcome registers st0 /
  eflags / stack / fs0, RaiseException probe, Spec.debug_log_bare /
  changes_registers. CStaticText_MatchOriginal crashed after a heap
  change in one filter combination (backlog, evidence.md).
- Merges: only append conflicts (specs framework.py / net.py,
  CMakeLists.txt, globals.csv, evidence.md), kept both sides.
- Evidence on the merge: `--test` 1512/1512 twice (once with the CPU
  idle); full emulator suite 13,545 functions, 0 mismatches, 3 incomplete
  (the bounded DrawPanel, RenderTerrain, ProcessEvents); `--self-test`
  49/49; whole-game checks (saves 1-3, random maps 384,0 / 448,3, both
  replays) all identical; call counts recorded.

### 2026-12-02/03 (62): full evidence run, order of the next stages

The user decided the order: full evidence run, round 13 for the
non-network leftovers, then network/lobby rounds (current focus). The
complete evidence set on 4dbcc96 (no code changes since round 12), no
shortcuts:
- `--test` run 1, nothing else on the CPU: 1469/1469 passed (44 min).
- `--test` run 2, next to the full emulator suite: 1469/1469 passed.
  DirectXDrawer_MatchOriginal and ConsoleThreadState_MatchOriginal passed
  in both runs (not reproduced; still listed in docs/todo/evidence.md).
- Full emulator suite (`--full --require-coverage`): 13,436 functions,
  0 mismatches, 3 incomplete (the bounded DrawPanel, RenderTerrain,
  ProcessEvents specs). `--self-test`: 48/48 caught, RAM "separate".
- Whole-game checks against the original: check_save slots 1-3 (2,000
  ticks), check_random_map 384,0 and 448,3, scripted-seed127 (3,000
  ticks) and random768-seed4321-input7 (1,500 ticks) replays: all
  identical (the replays log live-vs-recorded differences in command
  bytes 3 and 9 only, the known uninitialized bytes). Call counts
  recorded (unchanged: 11,968 seen, 1,459 tests only, 10 never measured).

### 2026-12-02 (61): round 12 merged, evidence

Four agents from 84ce4f0; verified 13,376 -> 13,437 functions, 68.05 %
of the bytes excluding the platform library (415 rows), identical in a
whole-game check 11,953 -> 11,968 (51.71 %).
- wip/console-r12 -> b7a6ebd: 8 functions: GameConfig registry
  (ReadSerial / WriteSerial / ReadCampaigns / WriteSettings),
  CWin32Waitable waits, CTimer::TimeProc, the CD audio window procedure.
- wip/dialog-r12 -> c8bd46e: 23 functions: the rest of dialog.cpp
  (setters, list items, text view, destructors, OnKeyDown),
  CDrawThread::OnStart, CTeam slot functions.
- wip/framework-r12 -> 522ac51: 12 functions: CStructuredException and
  the SE translator, HandleUnhandledException (CThread, CApplication),
  CGameThread ctor, CMessagedThread::Start, DetachFromMedium.
- wip/libs-r12 -> c43b9e6: 18 functions: operator new / delete and
  malloc (Spec.not_intercepted), the RTTI runtime, _Xlen / _Xran,
  _output and helpers, strftime, _setjmp3; free / calloc platform;
  Credits::TextStyle::TextStyle rename. Merge c2a7e7e: CSV rows merged
  three-way by address (no conflicting rows), header and self-test
  conflicts were keep-both.
- Evidence on c2a7e7e: full emulator suite (`--full --require-coverage`):
  13,436 functions, 0 mismatches, 3 incomplete (the bounded DrawPanel,
  RenderTerrain, ProcessEvents specs); `--self-test` 48/48 + RAM
  "separate"; `--test` 1468/1469: DirectXDrawer_MatchOriginal failed once
  (Initialize, EAX only) and passed 3/3 alone; the second full run was
  stopped on the user's request (backlog item). Whole-game checks against
  the original: check_save slots 1-3 (2,000 ticks), check_random_map
  384,0 and 448,3, scripted-seed127 (3,000 ticks) and
  random768-seed4321-input7 (1,500 ticks) replays: all identical; call
  counts recorded.
- GitHub reports the repository moved to OptimusCrime/s3u-reverse (push
  still works through the redirect; remote not changed yet).
