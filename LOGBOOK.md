# Logbook

What is in progress and what comes next. Read this at the start of every
session; update it before stopping (see `CLAUDE.md`, "Session routine").

**Keep this file short (under ~400 lines).** It holds only the current
focus, the open questions and the session entries of the last three
sessions. At the end of a session, move older session entries to
`docs/history/logbook-YYYY-MM.md` (newest first, by the month they were
written), and remove "Current focus" text that is done or out of date
(history goes to the archive, facts to `CLAUDE.md`/`docs/`/`re/`, chores
to `docs/todo/`). The archive is for searching, not for reading whole.

## Current focus

**Next (updated in session 63).** The user's priority: function batches;
each round followed by the next right away. **Order (user, 2026-12-02):**
round 13 (non-network leftovers) is merged with full evidence; now the
**network/lobby code** in rounds (~1,000 functions) up to 100 % coverage.
**Evidence for the remaining rounds (user, 2026-12-03): minimal.** Per
round: the agents' own tests and `run.py --changed` specs, then after the
merge the build and one `--test` run. The second `--test`, the full
emulator suite and the whole-game checks wait for one complete pass in
the cleanup phase after all code is reversed.

**Saving tokens (user, 2026-12-03): small steps, two agents at a
time.** Round 16 is run in parts: part 1 (lobbyclient, lobbydialogs:
25 functions), part 2 (netdialogs, session: 45) and part 3 (lobby, net: 23) are merged. After a merge only the build is required; the
full `--test` run comes every few parts, not after each (user,
2026-12-03); a failure found later is bisected over the per-part
merge commits. Next: part 4 on what is left (about 360 functions: net ~89,
netdialogs ~73, lobbyclient 65, lobbydialogs 52, session 38, lobby 10;
`python tools/round_groups.py`), the next full `--test` at part 6.
Parts got smaller (25 -> 45 -> 23 functions for similar tokens). Two
things that would unblock many leftovers, offered to the user (no
decision yet): an operator new stub in the test kit handing out blocks
of the test buffer, and one documented rule for uninitialized stack /
string allocator bytes. What is left is mostly large: the backlog items
of rounds 14-15 in docs/todo/evidence.md, ui.md and known-differences.md
list each group's leftovers, mostly large dialog constructors, the
CLobbySession protocol handlers, the protocol.cpp state machine, and the
lockstep loops left original on purpose), then the cleanup phase with
the complete evidence set (full `--test` twice, `--full` emulator suite,
`--self-test`, whole-game checks; also emulator specs for the
netsession code, backlog evidence.md).

Backlog of the rest: `TODO.md` and `docs/todo/*.md`.

**Standing decisions** (details in `CLAUDE.md` and the archive):
core gameplay first, no network/lobby code (2026-11-09); reimplementation
coverage may run ahead of verification (`S3RE_HOOK_UNVERIFIED`,
2026-11-09); new code follows `docs/coding_style.md`; x87 floating point is written
as `double` in the original's order with `_ftol` truncation (decided
2026-11-24, CLAUDE.md "Floating point").

**Simulation state (2026-11-22):** CLogicThread::Step's three world
updates (`UpdateEnvironment` 0x4e7810, `UpdateEconomy` 0x4e05e0,
`UpdateSettlers` 0x4e9670) and all their callees are ours and verified;
so are ExecuteCommands 0x535990, CheckGameEnd 0x511c50 and all 32 spells.
Since round 8 CLogicThread::Step 0x53db30 and ProcessEvents 0x524fa0
are ours too; left in the step: PrepareDrawData 0x51f110. Jobs and spells with tests only: backlog "Evidence and
testing".

## Open questions and loose ends

- Original source files: refine the code ranges (they run from the first
  to the last voting function; unnamed files sit in the gaps and maybe
  inside ranges, e.g. `WinMain` lands in LobbyManager.cpp). Does the
  alphabetical link order of the named files predict the names of unnamed
  ones? (`re/source_files.md`; corrections in the backlog.)
- The 128-slot position list at world+0x1195dd4 is changed per logic step
  (g_recentPositionsCursor, 0x7ace60), not per tick. Does it affect the
  simulation, and is it in the determinism hash? (found in batch 9)
- Where does the game seed (`g_gameSettings+0x88`) originally come from?
  It's copied from the settings struct at `[0x7e2eb0]+0x364` by `0x567910`.
  Not traced further. Recording the seed is enough for replays.
- `CLogicThread::Step` stores the RNG state every 256 ticks into
  `g_syncRandomHistory` (`0x7dfb58`) and sends it via `0x4309c0`. This is
  probably the multiplayer desync check, more evidence for lockstep.
- Tick pacing is understood (2026-11-10, see CLAUDE.md "Tick pacing and
  `--fast`"): a 64 ms CTimer, Step ticks only when it fired. Per-step work
  (`0x524fa0`, `0x51f110` PrepareDrawData) still runs a timing-dependent
  number of times; volatile/UI world fields known so far: `+0x2d2c8`,
  `+0x2d2e4..+0x2d2eb`, `+0x2d301` (skipped by the trace hash). Normal
  speed and `--fast` gave identical traces on the recording and one save;
  other saves/longer games may still find more such fields. `+0x2d2d8`
  (incremented by Step before every ExecuteCommands attempt, also when the
  network allowance stops it) was identical in those runs but is a
  candidate.
- Tile byte 15 is a "visited" stamp shared by the simulation's searches
  (CGameData::NextSearchGeneration) and the UI overlays. Safe as long as
  every search bumps the generation before marking; only spot-checked
  (0x4fd540 compares with 0 but runs only in OnStart).
- Byte 3 of command messages varies between runs for the same command
  (seen 3, 4, 0xa, 0xcc); possibly uninitialized like bytes 9..11.
- Bytes 9..11 of 12-byte command messages are uninitialized stack memory
  in many commands (vary between runs). Replay feeds the recorded bytes, and
  no effect on the simulation has been seen, but confirm per command id
  when decoding them.
- `ProcessEvents` (`0x524fa0`) does extra work when the game's `-record`
  flag (`0x7a800a`) is set (mouse positions scaled by `0x7acf84`, pushed
  somewhere). Not analyzed; we don't use `-record`.
- The `-record` file header value is the last ExecuteStep + 5; `-play`
  sends a type 4 message when reaching it (probably "end of movie").
- Determinism has only been tested on one 2-player map without input.
  Test other maps, computer opponents, and longer runs.

- `0x51f110(0)` (PrepareDrawData) is called between the world update
  phases when `g_stepCountdown` is 0 (session 50: fills the draw data).
- Where is the `CGameData` object allocated, and how big is it exactly?
- 84 virtual functions are shared by unrelated classes (linker folding); only
  `_purecall`, `DebugLog` and the empty `NoOp_retN` ones are named.
- The exact boundary between game code and the C runtime in `.text` is
  unknown (somewhere around `0x61e4ef`).
- `CThreadData`, `CTrace` and `CTextException` are categorized as game
  classes by default; they might be library code.

## Session log (recent sessions; older ones in docs/history/)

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

