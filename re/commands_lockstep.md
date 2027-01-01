# Commands and lockstep

Moved out of `CLAUDE.md` on 2026-11-24.

How player commands reach the simulation (verified by recording and
replaying, see `src/s3re/tooling/replay/command_log.h`):

- The logic thread talks to a network thread through two `MessageQueue`s
  (ring buffers of dwords; `Push` `0x4309c0`, `Pop` `0x430980`): it pushes
  on `CLogicThread+0x3c4` and reads replies from `CLogicThread+0x3c8`.
  Messages start with a type byte; byte 2 is the size in bytes.
- Commands (player input, computer players, sync checks) are pushed as type
  `0x21` messages, byte 1 = command id. Each ExecuteStep,
  `CLogicThread::ExecuteCommands` (`0x535990`) pushes a `0x20` step message.
- In single player the network thread is `CNetBounceThread`
  (`0x46f6f0`): it sends the commands back in order (as type 1), batched
  with the reply to the next step message, plus a type 2 message that allows
  the logic to run up to step+5. `ExecuteCommands` executes the batch.
  Multiplayer uses `CNetThread` (commands become 0x12 "announce" packets
  with an ExecuteStep, `CNetThread::OnNetAnnounce` `0x46cbd0`).
- So the order of 0x21 and 0x20 messages on the logic->net queue fully
  determines which commands run at which step. Our recorder keys each
  command by the number of 0x20 messages before it.
- Bytes 9..11 of 12-byte command messages are often uninitialized stack
  memory (they differ between runs); the simulation doesn't depend on them
  as far as tested.
- The game's own `-record`/`-play` (`Siedler3.evt`, class `CEventFile`)
  record the same commands, but `-play` adds the file's commands to the live
  ones instead of replacing them, so computer-player commands run twice and
  the replay diverges. Don't use it for verification.

## Two instances on one machine (2026-12-09, wip/l5)

For a real multiplayer check (docs/history/lobby_server_plan.md step 5) two
`S3.EXE` run at once. Starting them works (no single-instance check), but
only the instance in front is active: the other gets WM_ACTIVATEAPP 0 and
its game threads that wait while inactive (DirectX::CGameThread +0x29)
stop stepping.

**Which threads pause (2026-12-10, from the code; checked by the in-process
test `LanTooling_OnlyDrawThreadsPauseWhileInactive`).** Deactivation runs
WM_ACTIVATEAPP 0 -> CSiedlerMainWindow::OnActivateApp 0x45c780 (DirectInput
mouse unacquired) -> CDirectXMainWindow::OnActivateApp 0x5b9000 ->
CGameApp::SetActive 0x5b5620 (the app's +0x1c, which DirectDraw and
DirectSound restores test) -> CGameThread::SetActive 0x5b64b0 on every game
thread (request bit 2 and its event reset). CGameThread::Main 0x5b63d0 then
calls the thread's slot 10 OnActivate and, while inactive, waits instead of
stepping only if +0x29 is set. Only the two draw threads set it
(CDrawThread::CDrawThread at 0x42c2ff, Menus::CDrawThread at 0x49309c). The
logic thread (vtable 0x65a14c) and the net threads (CNetThreadBase
0x65752c, CNetBounceThread 0x6576d0, CNetThread 0x657568, Menus::CNetThread
0x6572fc) keep +0x29 = 0 and the base OnActivate 0x5b6520 (it only stores
the flag), so **the simulation and the network keep running in the
background**; the logic step waits on its timer or the draw request, not on
the draw thread. What stops in the background is drawing (and the sounds,
which the drawing code plays) and the menus, because the menus' logic runs
in the menus' draw thread (Menus::CDrawThread::Update). A frame that meets
the focus loss (lost surfaces -> CDirectDraw::RestoreLostSurfaces 0x5bee30 ->
CAppNotActiveException) is caught by CGameDrawThread::Step 0x5b66a0; a game
draw thread that starts in the background fails its init with the caught
CAppNotActiveException / DDERR_NOEXCLUSIVEMODE (CDrawThread::OnStart
0x42c390) and retries it when activated. The DirectDraw object and its
exclusive cooperative level belong to the console thread and survive the
menus -> game switch (released only on exit, CConsoleThread::LeaveState).

**`--stay-active`** (tooling, also `--original`; src/s3re/tooling/lan_start.cpp)
therefore only clears the menus' draw thread's +0x29 from the menu Update
hook: a background instance's menus go on handling their events and net
results; its drawing ends in the caught CAppNotActiveException each frame.
It touches no simulation code or state, so it cannot change a game's
results. The in-game draw thread keeps the original behaviour.
In practice that was not enough (2026-12-10): with two full-screen
instances the one behind cannot restore its surfaces at all
(DDERR_NOEXCLUSIVEMODE: the other owns the exclusive mode), so any
surface work of its menus throws, e.g. CGameSetupDialog's constructor
after New Game, and the dialog never appears. The two-instance check
therefore runs both in windows (`--windowed`, docs/tools/runtime_checks.md),
where nothing is lost and WM_ACTIVATEAPP 0 is swallowed.

**Host and guest worlds differ only in the local view.** In an original
two-instance LAN game (random map 384, seed 127) the world dumps of host
and guest at ticks 31/32 differed only in the local player (+0x2d2d4),
command_attempts (+0x2d2d8), tile bytes +0x09 / +0x0d (fog, sight) and
the minimap image; with those left out (`--trace-skip-local-view`) the
traces were identical over 1,500 ticks. So the lockstep simulation is
the same on both machines, and those fields are view state.

**The game's seed in multiplayer.** The host's GameSettings::NewGame
(0x431ab0, from CGameSetupDialog::OnOk 0x488300) stores `rand()` as the
seed (GameSettings +0x88). CNetSession::OnCreatePlayer (vf03 0x470490)
sends it to the guests with the setup (GameSettings::RandomMapParams
0x436f80 returns it as `settingsSeed`), and each guest's
GameSettings::RemoteSetup (0x4322e0, store at 0x4323d5; only caller
0x470e10) copies it into its own +0x88. Both then seed the world RNG in
CLogicThread::OnStart (`SeedRandom(GetRandomSeed())`, 0x53ce44..0x53ce55).
So host and guest start with the same seed, and `--seed N` (our SeedRandom
hook replaces every seed) must be given to **both** instances: on the host
alone the host would use N and the guest the host's rand(). The check
passes the same `--seed` to all four instances (ours and original pairs).

## Command steps in network games (2026-12-10)

In a network game the host decides when a command runs:
`CNetThread::OnNetRequest` 0x46c8d0 stamps each request with the execute
step max(last_step + 1, MinActivePlayerStep() + ping_steps (+0x22c)).
MinActivePlayerStep is the lowest step the host has heard of from the
players, so the step depends on how fast the instances run and how fast
their messages travel: two runs of the original with two computer players
already differed from tick 46 (the computers' commands ran at other steps;
host and guest of each run stayed equal). Without commands (idle humans)
the game is the same in every run.

The issuing instance's request (`CNetThread::OnLogicRequest` 0x46c3d0) is
the logic's 0x21 message, 4 bytes longer: byte 4 the player slot, byte 5 a
sequence number (the pair is the request's key), bytes 6..7 left as the
heap gave them, the payload from +8.

**Timing-independent schedule (tooling, `--net-fixed-delay D`,
`tooling/net_schedule.cpp`):** the issuer writes its logic step (its own
net step, `player_steps[local_index]`) into bytes 6..7, and the host
makes the execute step max(last_step + 1, issuing step + D) by raising
ping_steps for the call; when the original's lower bound is higher (the
instances more than D steps apart) it stands and "net-schedule: missed"
is logged. Evidence: `check_multiplayer.py --against-original
--computers 2 --fixed-delay 40 --ticks 2000`: ours = original, host =
guest for both pairs, no misses (2026-12-10).
