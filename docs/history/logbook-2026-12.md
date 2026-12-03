# Logbook archive: December 2026

Session entries moved out of `LOGBOOK.md`, newest first. Nothing here is
current: the plan is in `LOGBOOK.md`. Search it (`grep`), don't read it whole.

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
