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

**Next (updated in session 65).** The user's priority: function batches;
each round followed by the next right away. The **network/lobby code**
is being finished in rounds up to 100 % coverage. **Evidence (user,
2026-12-03): minimal** per round: the agents' own filtered tests and
their specs run by name (`run.py <filter> --build Debug`; `--changed` in a
fresh worktree selects the whole suite), after the merge the build and
one `--test`. The second `--test`, the full emulator suite, `--self-test`
and the whole-game checks wait for the cleanup phase after all code is
reversed.

**Budget (user, 2026-12-04): tokens no longer limited; as many parallel
agents as reasonable.** Rounds 17-19 (seven agents each) are merged.
Left: 110 classified game functions (`python tools/round_groups.py` or
the inventory), all large: dialog constructors with many EH states, the
CLobbySession vfNN_sub48 handlers (shared ASSERT helper in
net/lobby_text_reply.cpp), lobby readers with uninitialized allocator
bytes, the FTP thread, console startup, CMenuSharedData requests,
CNetThread / CNetSession correction loops. Left original on purpose:
CNetBounceThread::Step 0x46f6f0 (unverified, needs a whole-game replay).
**Round 21 merged (session 66): every game function has a hook.** Left
unverified on purpose: CNetBounceThread::Step 0x46f6f0 (needs a
whole-game replay). The network/lobby rounds are done. Next: the cleanup
phase (user, 2026-12-03): the full evidence set on the round-20/21 code
is done and clean (session 66, part 4). **Decided (user, 2026-12-06):
first the backlog in parallel rounds (backlog round b1: five agents,
one per area; b1 and b2 merged in session 66; **stopped there by the
user, 2026-12-07**), then the 2,045 `identified`
compiler rows and 150 trivial game rows as verified reimplementations,
so nothing original remains.** Phase 2 planning comes after that.
**Where to pick up (2026-12-07):** the backlog left after b2 (about 830 lines,
`TODO.md`): CLobbyDialog::OnIdle 0x4465e0 and the large menu/dialog
functions still `identified` (ui.md), CNetThread::OnStart 0x46a710,
~37 large CLobbySession handlers without emulator specs (evidence.md),
CLogicThread::OnStart / CConsoleThread::OnStart / EnterMenus unwinding
(known-differences.md), 186 provisional game names and ~200 `unk`
fields (naming.md), the whole-game evidence items (need game runs: ask
the user first). Then plan step 2 (compiler/trivial rows). **The user
asked (2026-12-07) how far a standalone exe is:** answered that besides
the 2,045 compiler + 162 trivial rows our code still depends on
S3.EXE's data (globals/tables/texts/vtables at fixed addresses, ~1.6 MB
.data/.rdata, which can't be committed: load from the user's install),
~100 direct calls to original addresses (CallAt, GameFunction<>), the
original's vtables, the `platform` CRT, startup and resources. Proposed
path: finish step 2 -> an intermediate exe that runs only our code but
maps S3.EXE's data/resources from the install -> own data and classes ->
Phase 2 (SDL, macOS). Offered to write that plan in `docs/`; no answer
yet.
Agents tend to stop early on large functions: tell them
to use the whole time and register S3RE_HOOK_UNVERIFIED rather than
skip.

**Decided 2026-12-04 (user):** uninitialized stack data may be replaced by
a fixed value under documented conditions, and the scene kit
(`test/scene.h`) is the test heap for code that allocates
(`docs/reimplementation_notes.md`).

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

### 2026-12-06/07 (66, part 6): backlog round b2 (five agents), merged; stopped

- part1 (UI): 16 functor targets verified (CLogonDialog::OnPoll,
  CLobbyDialog chat/room/group cells, CConnectionDialog OnSearchGames /
  OnNewGame, CMapSelectDialog OnTabButton / OnMapSelected,
  CGameSetupDialog OnTeamCountChanged / OnLadderButton /
  OnPlayersPerTeamChanged, CGameLaunchDialog::OnRaceButton); helpers
  ui/inline_message_kit.h, game_setup_inline_index.h. Left: OnIdle
  0x4465e0 and the large dialog functions.
- part2 (missing starts, net): 11 missed starts added and verified
  (ostream_Flush 0x406410, ~wstring 0x409a50, AI::PairVector::Destroy
  0x596540, CTextException copy ctor 0x5a42c0, the PNG read/error
  callbacks, the DirectPlay enum callbacks, ~CLobbyServer 0x5c5a70,
  0x60e480, the WinINet status thunk 0x618a30); CLogicThread's four lobby
  members (logic/logic_lobby.cpp) and CNetThread::PlayEventsFromFile
  verified (not called in the whole-game checks). Left: CNetThread::OnStart.
- part3 (emulator evidence): 76 network/lobby specs (net functions
  without a spec ~105 -> 43); fixes: CLobbyProtocol::SendMessage calls
  GetId before GetSize; CUDPSession::Open zeroes its temporary address;
  the SendAcknowledgements Debug mismatch was a spec problem.
  Lobby_CLMLobbyServerList_GetServers mismatches under `--build Debug`
  only (allocator byte from an unwritten frame byte; noted).
- part4 (unwinding): catch(...) cleanups after unwinding (~15 functions:
  CDrawThread::OnStart, CCDAudio::Init, surface copies, GetEffect,
  ...), UI control constructors, CLogicThread's constructor (7 states),
  CTimer, VERIFY location strings; helpers framework::UndoOnUnwind /
  DestroyedOnUnwind, test/unwind_marker.h.
- part5 (naming): GamePlayerSetup -> Dirk::CPlayer (`DirkPlayer`, 71
  files); constructors named `Class::Class`; lobby::LobbySession merged
  (no overlay structs); g_minimapLeft/Top/Bottom; Player flags /
  town_placed; hex-compare lint enforced (all three lints at 0).
- Merges: texts.h keep-both; specs/net.py rebuilt from part3's version
  plus part2's block (a plain keep-both broke a list).
- Evidence on f9a153c2: full `--test` 2134/2134; full emulator suite
  14,494 functions, 0 mismatches, 3 incomplete (the bounded DrawPanel,
  RenderTerrain, ProcessEvents). No whole-game checks this round.

### 2026-12-06 (66, part 5): backlog round b1 (five agents), merged

User decision (2026-12-06): backlog in parallel rounds first, then the
compiler/trivial rows as verified reimplementations. Round b1, one agent
per backlog area; the backlog went from 1,910 to about 850 lines.
- part1 (network/lobby evidence): 70 emulator specs (every hook in
  framework/directx_netsession*.cpp, Menus::CNetThread CreateSession /
  OpenSession, three lobby functions); `__except`-filter destructors ->
  `__try/__finally` + AbnormalTermination in about a dozen files;
  CGameNetSession::ReportError returns its code in EAX, OnDestroyPlayer
  takes strlen of the writable "" 0x7a7868. CollectSession's copy
  constructor 0x45ffd0 reads its allocator byte from a stack slot it
  doesn't own (differs Debug/Release): excluded in the spec.
- part2 (evidence tooling): **CNetBounceThread::Step 0x46f6f0 verified**
  (replay scripted-seed127 3,000 ticks, slot 1 2,000, random 384,0
  1,000: identical) -- no unverified game function left. EDX compared
  for the two checksum specs; `--self-test` reports a broken pairing and
  goes on (54/54); `inventory.py check` flags rows with the wrong field
  count; heap checker `S3RE_TEST_HEAPCHECK=1` (found the CStaticText
  double free: the DLL's runtime already destroys the caught game
  exception); the `--test` filter and S3RE_SKIP_HOOKS are read with the
  wide API (GetEnvironmentVariableA in S3.EXE returns nothing over ~256
  chars); per-process temp file names; check_random_map caches the
  original's trace, `trace_cache.py prune`.
- part3 (UI and naming): 32 missed function starts added (functor
  targets), 15 verified (ui/dialog_small_functors.cpp,
  main_menu_network_buttons.cpp, game_launch_team_cell.cpp); renames
  OnMinMissingAcknowledge / OnCloseConnection, g_config has_mission_cd /
  has_amazons / cd_found, MenuSharedData player_name / password,
  CPlayerProtocol states, NetThread::average_ping.
- part4 (file formats, AI, readability): g_activePlayerCount,
  `PlayerStatistics` in g_playerInfo (g_playerTallies gone), world
  regions named after the savegame labels (timers, warmap_a/b,
  active_settlers, digger_footprints; AddTimer), GrowCrops,
  GoodAllowedForRace; `source_files.py` OVERRIDES (about 240 cells
  fixed); the magic-category lint is enforced by `inventory.py check`.
- part5 (known differences): the throwers (DirectX, Win32, lobby,
  protocol) unwind like the original's EH maps; std::string::_Copy has
  the original's catch(...) retry; `msvc6::CatchAllCleanUpRethrow` for
  catch(...){cleanup; throw;}; x87 control word confirmed 0x027f at
  runtime; zlib 1.1.3 / libpng 1.0.2 proven against their sources;
  known-differences.md 922 -> ~330 lines, grouped by rule.
- Merge: parts 1 and 5 both rewrote the same six destructors (part5
  merged main and kept part1's versions); backlog conflicts by hand.
- Evidence on 266f862e: full `--test` 2092/2092; specs of the touched
  areas by name 0 mismatches (DirectX_C 312, Lobby_ 307, the throwers,
  String_Copy, CNetBounceThread). No full emulator run yet (round b2 adds
  function starts, which changes the harness fingerprint anyway).

### 2026-12-06 (66, part 4): full evidence run on round 20/21, all clean

The complete evidence set on 4eddc72 (Debug and Release rebuilt):
- `--test` run 1, nothing else on the CPU: 2078/2078 passed, exit 0.
- `--test` run 2, next to the full emulator suite: 2078/2078 passed.
- Full emulator suite (`--full --require-coverage`): 14,305 functions,
  0 mismatches, 3 incomplete (the bounded DrawPanel, RenderTerrain,
  ProcessEvents specs, as before).
- `--self-test`: 54/54 caught, RAM "separate".
- Whole-game checks against the original: check_save slots 1-3 (2,000
  ticks), check_random_map 384,0 and 448,3 (2,000 ticks),
  scripted-seed127 (3,000 ticks) and random768-seed4321-input7 (1,500
  ticks) replays: all identical. Call counts recorded
  (`whole_game.py summary`): of 14,599 verified, 12,089 seen in a whole
  game, 2,483 tests only (115 of them reachable through our own code),
  27 never measured (uncounted hooks: CRT helpers, HOOK_ALWAYS, and lobby
  code that only runs online).

### 2026-12-05/06 (66, part 3): round 21 (four agents), merged; two test fixes

From 37226c2 on the last 18 classified game functions + CLobbyManager::
Update's in-process test; no helper agents this time. All verified:
part1 3 (Menus::CNetThread::Step was vf09, CFTPThread::Main was
Menu_sub_465520 + tail folded, CMainMenu ctor), part2 5 (CLobbySession
IgnorePlayer, ToggleChatLog, AddChatMessage, GetPatchInfos (was Login: no
serial handling), RunChatCommand), part3 6 (the last sub48 handlers:
OnRemovePlayerFromGroup, OnChatMessage / 2, OnAddGroupToGroup / 2,
OnResult), part4 3 + 1 (CLobbyProtocol FilterReceivedBlock /
HandleBlockMessages / ReceiveData with specs; CLobbyManager::Update now
verified; protocol::CheckFailed frees its strings while unwinding, as the
original). Most have in-process evidence only (C++ EH frames). Merge fix:
part3 still used LobbySession::unk170 (renamed ignoredPlayers by part2).
Full `--test` on the merge: 2077/2078; fixed afterwards:
- GamePlayerSetupReadNetData (2ec8381): our ReadNetPlayerData (r18)
  destroyed its locals in `__except` filters (search phase), before the
  inner CheckFailed frame's `__finally`; now `__try/__finally` like the
  original's unwind actions. Same pattern elsewhere (backlog evidence.md).
- LobbyVectorMembers (cbb00b3): its assign case let `filled` exceed
  `capacity`, so both versions overflowed a real game heap block (crash in
  malloc 0x628a8c when run alone, 0xc0000005 at shutdown in larger runs);
  `filled` is now kept within capacity. The launcher prints S3.EXE's raw
  exit code when a test run exits nonzero (055add1).
Evidence: Debug + Release build; full `--test` 2077/2078 before the fixes;
after them the agents' filtered runs: "GamePlayerSetup|NetHelp|Lobby|
Protocol" 331/331, "Lobby" 303/303 with exit code 0. 14,599 verified
(86.85 % excluding the platform library).

### 2026-12-05 (66, part 2): round 20 (five agents), merged

From a74409f on the 109 classified game functions; three agents were cut
off by the 5-hour usage limit and resumed. 82 functions verified, 1
unverified: part1 17 + 2 folded (console Main / EnterState / OnStart /
RunPatches / map renaming / mission CD, GameConfig ReadSettings /
ParseCommandLine, GameSettings RemoteSetup / ResolveTeamRequests, the
logon / download / create-group / lobby dialog ctors, ~CLobbyDialog,
CLogonStatusDialog::OnPoll; it spawned three helper agents of its own,
against the 5-agent cap), part2 19 + CLobbyManager::Update unverified
(lobby dialog handlers, CLobbyManager EnterState / StartGame / SetOption /
TakeStatusMessage, the three CMenuSharedData requests), part3 11
(CNetThread CorrectExecuteTo / ReportSilentPlayers / UpdatePlayerPresence,
CNetSession GetUsableConnections / OnCreatePlayer / ReceiveSetupMessage,
CFTPThread ctors, Menus::CNetThread CreateSession / OpenSession /
RefreshSessionLists; five tail rows folded), part4 19 (all netdialogs
leftovers incl. PromptForCD), part5 17 (CLobbySession ctor /
GetLobbyServer / SendChatMessage / CreateGroup / OpenPrivateChat, five
sub48 handlers, LogonToServer, GetServers, CLMMessage18 lists,
CPlayerProtocol::Update). Many have in-process tests only (dialog ctors,
exception-heavy code). Merge fixes: append conflicts kept on both sides;
texts declared twice by different agents unified (kSaveMultiPath,
kMapFolder, kBackslash, kSlash); specs/net.py lost a `]` again; four
Latin-1 bytes in texts.h comments. Backlog from the reports: functor
targets without inventory rows 0x48d930, 0x48d9e0, 0x48ddf0, 0x48c530,
0x48c540, 0x47df70, 0x47efd0; specs for CreateSession / OpenSession;
long `--test` filters (~300 chars) are silently dropped by the launcher;
thunk 0x40a790 still identified. Evidence: Debug + Release build, full
`--test` 2046/2046. 14,581 verified (86.75 % excluding the platform
library).

### 2026-12-05 (66): full evidence run, all clean

The complete evidence set on 8a42a5e (plus one test-helper rename), no
shortcuts:
- `--test` run 1, nothing else on the CPU: 1900/1900 passed.
- `--test` run 2, next to the full emulator suite: 1900/1900 passed.
- Full emulator suite (`--full --require-coverage`): 14,272 functions,
  0 mismatches, 3 incomplete (the bounded DrawPanel, RenderTerrain,
  ProcessEvents specs). The two lobby-r17 leftovers
  (WCValListBase_CGameThread_DestroyLink, Win32_CStructuredException_Describe)
  pass with 2000 cases.
- `--self-test`: 53/53 caught, RAM "separate". Fix: lobby_socket_error.cpp's
  test helper `WrongDescribe` renamed `WrongSocketErrorDescribe` (two
  anonymous-namespace symbols of one name made the lookup find none).
- Whole-game checks against the original: check_save slots 1-3 (2,000
  ticks), check_random_map 384,0 and 448,3 (2,000 ticks),
  scripted-seed127 (3,000 ticks) and random768-seed4321-input7 (1,500
  ticks) replays: all identical. Call counts recorded: 12,077 of 14,499
  verified seen in a whole game, 2,407 tests only, 15 never measured.

### 2026-12-04 (65, part 3): round 19 (seven agents), merged

From 26e1b0a on the last 142 game functions; the agents were cut off by
the API rate limit for about two hours and resumed at 22:58. 31 functions
verified: part1 3 (CheckWinsock, DeleteDonePatchKeys, CLogonDialog::LogOn),
part2 5 (CLobbyManager and CCreatePlayerDialog ctors, LayoutColumns /
LayoutChatZone, std::string::equal_cstr), part3 3 (CheckMapChecksum with
the known-map table g_knownMaps, CLobbyManager CreateGame / HostGame),
part4 6 (CMainMenu button handlers, CheckSerialNumber, CBriefingDialog
ctor), part5 5 (CCreditsDialog / CMessageBox ctors, CheckLobbyConnection,
UpdateGameTypeOptions, SetCurrentMap), part6 3 (GetPrivateChatPartner,
OnConnectionClosed, vf18_sub48 now verified: the round-18 hang was a
stub throwing during an unwind), part7 6 (protocol GetMessages /
HoldBackMessagesFrom / SendMessage / OnOpenConnection / ReceivedAcknowledge,
CUDPSession::Receive). Missing inventory rows found: 0x439c20, 0x439f30,
0x4447a0, 0x475e70 (backlog ui.md).
The round-18 full `--test` had died in DirectXGameNetSession: a test
setup gap (a failed string allocation in TcpShortcutConstruct faults
inside an `__except`-filter unwind and recurses to a stack overflow);
fixed on wip/fix-netsession-test, backlog note in known-differences.md
(String _Copy's catch on allocation failure). Evidence: Debug build,
full `--test` on the round-19 merge 1900/1900. 14,499 verified
(86.26 % excluding the platform library, 82.27 % of those bytes).

### 2026-12-04 (65, part 2): round 18 (seven agents), merged; round 19 started

Round 18 from 272f657 on the last 214 classified game functions, split
by address: part1 7 (ParseCommandLine, Lobby_AskSerial, the create
dialogs' OnConfirm, CDownloadDialog::OnPoll, ApplySlotInfo), part2 9
(CLobbyManager::Start / UpdateGameGroup, lobby dialog handlers), part3
12 (CNetThread SendStepMessages / Bundle* / CheckPlayersOverdue /
OnLogicRequest, Menus::CNetThread Enter/LeaveSession, ConnectToLobby),
part4 11 (CNetThread / CNetSession lockstep message handlers,
SyncPlayerList, BecomeHost, CCampaignEndDialog), part5 7 (CDirectPlay
EnumSessions / GetPlayers / CollectSession, ReadNetPlayerData), part6 11
+ 1 unverified (CLobbySession vfNN_sub48 handlers with a shared ASSERT /
unwind helper in lobby_text_reply.cpp; vf18_sub48 0x5d2420 unverified:
its scene test hung after 116 cases), part7 15 (protocol readers,
CPlayerIndex copy / assign, UpdatePlayers, CCDAudio::Init,
ReceivedOpenConnection now verified). Merge fixes: kLpNew declared twice,
a use-before-declaration in a test, duplicate functions.csv rows from a
union merge, duplicated constants in menu_net_thread.cpp; the union
merge script now closes a specs block before the next one. Missing
inventory rows 0x439c20 / 0x439f30 (backlog ui.md). Evidence: Debug
build; full `--test` started on the merge. 14,468 verified (86.07 %
excluding the platform library, 80.94 % of those bytes).

### 2026-12-04 (65): round 17 (seven agents), merged; round 18 started

From d8fb25d; the user lifted the token limit. Two decisions first
(reimplementation_notes.md): the general rule for uninitialized stack
data, and the scene kit as test heap; they unblocked MoveSelection
0x457330 and the vector-copy members 0x4570f0 / 0x457790. Seven agents,
one per group (net split in two at 0x466230): neta 15 (GameSettings net
player members, Menus::CNetThread lists, CRunningSession vector; six
catch-continuation rows renamed as their parents' tails, re/false_starts.tsv),
netb 8 (CNetSession ctor / dtor / CloseSession / SendPlayerSetups /
OnDeletePlayer / CreateLocalPlayer, CNetThread ctor / dtor), session 13
+ 1 unverified (lobby protocol ctors / dtors, CPlayerIndex Open / Answer,
CheckIdle, AcknowledgeMessageIds, ...; ReceivedOpenConnection 0x605e90
unverified: one heap byte differs on its throw path), lobbyclient 13
(CLobbySession Logon / Logout / chats / groups, std::string::find),
lobby 13 (CLobbyClient ctor / dtor / SetTexts, CSocketAddress text,
lobby pair vectors), netdialogs 11 (briefing audio, StopVideo, help /
credits buttons, ...), lobbydialogs 5. Known differences added per
function. Merge: append conflicts kept on both sides; three times a
specs file lost the `]` between two appended blocks (fixed by hand).
Backlog: protocol state names, lobby session fields (naming.md).
Evidence: Debug build, full `--test` 1713/1713 (before the lobby merge),
lobby's 23 tests after it.
