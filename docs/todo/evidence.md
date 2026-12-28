# Evidence and testing

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

## Evidence and testing
- **System-level checks for the network and lobby code: what is left.**
  Done: `tools/check_lobby.py` (our Go lobby server; logon, zone,
  channel, chat) and `tools/check_multiplayer.py --against-original`
  (two instances, DirectPlay TCP/IP on localhost, traces of host, guest
  and the original compared; `--computers N` adds computer players).
  Left: player input in a network game (the command recorder is
  single-player: record each instance's own commands keyed by step and
  replay them there, with `--net-fixed-delay` so the steps don't depend
  on timing), 3-4 human instances, comparing the packets. Done
  2026-12-10: lobby games (`--lobby`), and ours vs original with
  commands through `--net-fixed-delay` (re/commands_lockstep.md).
- **ConsoleThreadState_MatchOriginal failed once in a full `--test`
  (2026-12-11, session 72):** case 586 (function 9, DestroyMembers):
  image byte 0x1e8 had bit 0x10 set after the original's run only.
  DestroyMembers only calls stubs there, so something else wrote into
  the freshly allocated image (probably a thread or a stale pointer left
  by an earlier test writing into a reused heap block). Seen 3 times on
  2026-12-11, each time one byte of the image (original/ours): 0x1e8
  0x93/0x83 (DestroyMembers), 0x74 0x00/0xf0 (EnterMenus), 0x15c
  0xdd/0xad (LeaveGame; 0xdd is the Debug CRT's freed-memory fill); 2 of 5
  runs of `--test "Hook|ConsoleThread"` while other game checks loaded
  the machine, 0 of 16 when idle (with and without the direct-call
  stubs, `S3RE_NO_DIRECT_COUNT`). Timing-dependent, so probably another
  thread writing through a stale pointer. Find the writer (a hardware
  breakpoint on the image, or check which threads run in `--test`).
  Again 2026-12-14: case 1353 (function 3), byte 356 0x4f/0xe7, in a
  `--test "ConsoleThread|HostCrtLocale|NetThreadBase"` run; the next two
  runs of `--test "ConsoleThread"` passed.
- **ConnectionDialog_Destroy fails in the emulator with `--build Debug`
  only (2026-12-10):** case 0, ours reads 0x401ed4 (S3.EXE code, unmapped
  there) inside a string split; Release passes (2000 cases, 46/46
  blocks). Seen before and after the wip/clock-unwind merge. Probably
  the Debug build reaches a callee differently (find what reads
  0x401ed4).
- **Static-initializer stubs, what is left (small-r9, 2026-11-28).** The
  28 leftovers of stubs-r5 are done by hand (msvc6/static_stub_others.cpp,
  StaticOtherStubs_*), except the import thunk 0x5b8fb0 (`jmp [CoUninitialize]`:
  Detours follows such a jump into the DLL, so it can't be hooked; it is a
  forwarder, nothing to reimplement). (The eh vector element constructors
  0x5469a0 / 0x58f910 are done, libs-r10, manual rows of
  re/extra_functions.tsv; the iostream initializers 0x61ca14, 0x61ca85,
  0x61d626, 0x61d697 are named and `platform`; the function at 0x615bd0
  that 0x615bb0's spec stops before is a manual start since console-r12.)
- **C runtime depends-on list (2026-11-27, re/crt_dependencies.md).**
  Status `platform` exists (300 crt rows; tools/crt_dependencies.py).
  Done (libs-r10): strlen, strcmp, strncmp, strncpy, strchr, strrchr,
  memset, memchr, memmove (msvc6/crt_strings.cpp), _xtoa, _itoa, _ultoa
  (msvc6/crt_convert.cpp).
  Done (libs-r11): the 64-bit helpers, _ftol, rand / srand, isdigit,
  isspace, atol, atoi, wcslen, wcscpy, strcpy, type_info ==,
  _set_se_translator, _ltoa, vsprintf / sprintf / sscanf, the exception
  class, std::length_error, the __non_rtti_object / bad_cast constructors,
  the eh vector iterators and __ArrayUnwind; 110 rows platform by decision
  (crt_dependencies.py DECIDED; re/crt_dependencies.md "Decided").
  Done (libs-r12): operator new / delete, malloc, the RTTI runtime,
  std::_Xlen / _Xran, _output and its helpers, strftime, _setjmp3; free
  and calloc platform by decision (group "heap").
  Done (libs-r13): _input and its helpers, _cfltcvt, _fassign, __frnd,
  ___add_12, __fload_withFB, _mbsnbicoll, atexit and the CRT's two
  registrations, _CxxThrowException, __EH_prolog, _chkstk, _longjmp.
  Left: nothing among the `report` candidates of this list.
- **DirectDraw renderer: evidence gaps (wip/ddraw-render, 2026-11-26;
  trimmed ddraw-r13).** Every function the old list named is verified now
  (CGameDrawer, the Watcom device/mode vectors, the drawer tree,
  CTextSurface, SetMouseCursor, CDrawThread). Left as evidence gaps:
  CDrawer::DrawPanel 0x4b4d00 (slot 1.sav ran it 529 times identically; a
  recording with its menus open would cover more) and
  WideToNarrowString's rejected-character path (wcstombs -1: an
  unterminated buffer, errno through TlsGetValue).
- **Netsession emulator evidence: what is left (b1-part1).** Every hooked
  function of framework/directx_netsession*.cpp has an emulator spec now
  (specs/framework.py), and Menus::CNetThread::CreateSession /
  OpenSession have theirs through their catch continuations
  (specs/net.py); catch handlers are exempt (C++ exceptions end an
  emulator run) and stay with the in-process tests. Left: the
  EnumSessions / EnumPlayers callbacks 0x5bc580 / 0x5bc5f0 have no
  inventory rows (Ghidra missed them); the EnumSessions spec ignores the
  copied names' allocator bytes (the known stack-byte difference) without
  a `--self-test` pairing yet.
- **Lobby and net-thread code with in-process evidence only (b2-part3
  count: 43 hooked functions in net/ without an emulator spec).** All
  verified in-process. b2-part3 added 76 specs (specs/net.py, the
  "b2-part3" sections; the pattern: probe every callee whose effect the
  case needs, run the Watcom vectors and the string code as code, record
  stack addresses as "stack"/"local", exempt the inlined range checks'
  unreachable fallbacks with reasons). A thrown CDataError / CSyncError
  ends a run as a compared outcome, so the assertion paths are covered
  up to the throw. Left, and why:
  - the large CLobbySession message handlers (vf18/21/22/27/29/31/34..39
    _sub48, OnResult, OnChatMessage(2), OnAddGroupToGroup(2),
    OnAddPlayerToGroup, OnMessage14/37/38, OnClanLogon,
    OnRemovePlayerFromGroup, OnConnectionClosed, RunChatCommand,
    AddChatMessage, ToggleChatLog, IgnorePlayer, OpenPrivateChat,
    SendChatMessage, CreateGameGroup, Logon, GetPatchInfos,
    GetLobbyServer, LogonToServer, the CLobbySession / CLobbyClient
    constructors): each needs a fake session with its message objects,
    groups and players; no blocker, just size (vf18_sub48 is still
    unverified and hangs in-process);
  - CFTPThread::Main, MenuCNetThread::Step, CUDPSession::Receive,
    CPlayerProtocol::Update, CLMMessageBlock::GetMessages,
    HoldBackMessagesFrom (needs GetMessages' message vector faked with
    CLMGeneric elements): big state machines over WinINet / WinSock /
    skip lists; doable with the same pattern;
  - CPlayerProtocol::ReceivedOpenConnection: ours destroys the message
    string before the throw, the original during unwinding, so the
    operator delete calls differ up to the throw (the emulator stops
    there); it needs the harness to run the unwinding, or a spec that
    ignores that delete.
  Found while writing the specs: CLobbyProtocol::SendMessage called
  GetSize before GetId in its statistics (the compiler's order for
  `bytes[GetId()] += GetSize()`; pure getters, fixed anyway);
  CLMLobbyServerList::GetServers' unreachable null-text branch gives a
  different allocator byte (noted in its spec), and its spec fails with
  `--build Debug` only: the name's allocator byte comes from a
  never-written frame byte (mirrored frame), 0 in the emulator's fresh
  original frame, leftovers in ours (no behaviour; Release passes). A
  harness option to pre-fill both frames alike would settle it.
  CUDPSession::Open now zeroes its CSocketAddress(0, port) temporary
  (the original copies stack leftovers into sin_zero; visible only
  after a failed socket / bind). Also still open: the
  CLobbySession fields in lobby_session_logout.cpp's LogoutFields
  (+0x7d, +0xdc, +0xf8, +0x115, +0x118, +0x1a4, +0x1a8, +0x1b8) belong
  in lobby_client_layout.h.
- **ExecuteCommands whole-game evidence (session 47).** Reimplemented and
  verified (in-process + emulator); the recordings contain ids 0x01, 0x03,
  0x04, 0x05, 0x09, 0x0b, 0x0c, 0x0f, 0x10, 0x11, 0xfb. Run the round-end
  replays/saves against the original and record the call count; the
  multiplayer/UI paths (0x06 text, 0xf4, 0xf7..0xff, messages 3..0x22)
  have tests only. The user's full game (fullgame-20261124-0055-seed10779,
  session 49) adds ids 0x06, 0x07, 0x08, 0x0e, 0x14, 0x15, 0x18, 0xf1 and
  0xf5 (identical to the original over 138,402 ticks); ExecuteCommands is
  one hook, so per-id counts would need a temporary counter.
- **UpdateSettlers handlers with tests only (session 45).** The
  whole-game checks (two replays, three saves, a random map) never reach
  these UpdateSettlers jobs; the user's full-game recording
  (fullgame-20261124-0055-seed10779, session 49) is identical to the
  original and recorded; which of these jobs it reached is unknown until
  a per-job hit count exists. A per-job hit count needs a temporary counter
  in update_settlers.cpp's dispatch. Jobs (hex):
  building 0x38, 0x6a; drinks 0xe2..0x127 (rice farmer, winegrower,
  distiller/brewer/powder maker, charcoal burner); food 0x6c..0x73,
  0xce..0xd3, 0x131, 0x132; metal 0x32..0x34, 0x3a..0x41, 0x52..0x54,
  0x56, 0x5c..0x5f, 0xd6..0xe1, 0x6b, 0x7d..0x82, 0xaf, 0x128..0x139,
  0x186..0x18f; special 0x134, 0x136, 0x13a..0x14f, 0x150..0x160,
  0x164..0x171, 0x17c..0x185, 0x190..0x194; units 0xae and the walking
  jobs 0xe5, 0xe8, 0xed, 0xf1, 0xfe, 0x102, 0x133, 0x135, 0x140, 0x141,
  0x147..0x14a, 0x165, 0x168; the 20 no-op jobs.
- **Full serial emulator run as a cross-check of `--jobs`:** the parallel
  runs (3 schedules: specs.py order, longest first, slow specs split into
  parts) gave identical output; `--jobs 1` runs were stopped after 70 specs
  (session 45) and after 969 specs (b1-part2, 2026-12-06, ~4.5 h: all 969
  identical to the parallel full run on 7fd4190, without the `[...s]`
  times). A whole serial run takes ~30 hours at that rate; run it only if a
  schedule dependence is suspected (e.g. start it on an idle machine and
  compare the prefix it reaches). (Session 45 found and fixed one schedule
  dependence: stale translated code after a spec's stub over FindPath;
  `--self-test` now checks split runs.)
- **Verified functions that no whole-game check has called**
  (`python tools/whole_game.py`; grouped 2026-12-25). Not reachable in the
  game: ProtectCD_RunEmbeddedCheck, libpng's gamma / background / dither,
  the lobby's base message handlers, unused destructors (mostly Watcom),
  exception copies, the launch by a DirectPlay lobby. Reachable, but no way
  found yet: ShadeSpan16_Level01..08 (very low brightness),
  CGameData::FloodFillTileByte10, AI::FieldMap::erase, the overlay mouse,
  CDownloadDialog's cancel button, CDirectSound::RestoreIfActive (needs a
  lost sound buffer), host migration in DirectPlay.
- **Integration play:** the user hasn't played a normal game with all
  hooks active yet (CLAUDE.md workflow step 8).

- **Longer and more varied fast runs:** with `--fast` a 10,000-tick
  recording takes about a minute; record one (synthetic input records at
  normal speed, so a long one takes real time once) and check whether
  more replacements get called late (first-call ticks, `tools/first_calls.py`).
- **Run normal vs `--fast` on the other savegames** ("slot 2/3.sav") once;
  only "slot 1.sav" and the recording are shown identical so far. Watch
  `+0x2d2d8` (per-step counter, see LOGBOOK open questions).
- **Normal vs `--fast` on a random map:** check_random_map.py uses
  `--fast` by default, but normal vs fast has only been compared on file
  maps and a savegame.

- **Live game vs its replay: header and rest hashes differ (session 49).**
  `compare_traces.py` of the user's live trace
  (`recordings/fullgame-20261124-0055-seed10779.s3rec.tsv`) against the
  original's replay of it: RNG state and map hash identical on all
  138,402 ticks, but the header hash differs from tick 192 (right after
  the player's first commands) and the rest hash from tick 4,992. Most
  likely world fields written by the live UI (mouse, menus) that the
  replay doesn't repeat and the trace doesn't skip yet; the replays of
  the original and ours are identical, so the verification evidence
  stands. To find them, the live game needs world dumps: let
  `play_game.py` pass `--dump-tick` at a few ticks (e.g. 200,5000;
  ~22 MB each), replay with the same `--dump-tick`, then
  `tools/diff_world_dumps.py`, check the writers and add skips
  (trace version bump).

## Spells: whole-game evidence
The dispatcher CGameData::ExecuteSpell 0x5480B0 and all spell handlers
of Volker\GodlyEvents.cpp are verified (spells.cpp, spells_land.cpp,
spell_units.cpp, spell_goods.cpp; packages S1/S2 of session 46). The
user's full game (fullgame-20261124-0055-seed10779, session 49) reaches
ExecuteSpell, HasManaForSpell, PayForSpell, SpawnSpellEffects,
SpellRevealSpot and SpellTransformLand; the other spell handlers still
have tests only. Note: SpellConvertGoods (0x549BD0) hangs the original game when
cast within ~8 tiles of the map edge (kept).
- **ProcessEvents open questions (wip/events-r8):** menu 2 pushes command
  id 9 with an area payload {1 or 2, player, area} (2 dwords) that
  ExecuteCommands runs as MoveUnits; menu 5 page 3 pushes 0x1a, which has
  no ExecuteCommands handler. Check what the network side / ExecuteCommands
  really does with them (a UI-only test in-game).
- **Library functions left by small-r9 (2026-11-28; frontier LIBRARY).**
  (The throwers std::bitset::_Xran and the _Doraise virtuals are done,
  libs-r10: Spec.thrown_object; so is the rest of Dawson's crash report.)
  PaintLib CPicDecoder::MakeBmpFromFile / MakeBmp / raiseError /
  CPNGDecoder::DoDecode (the whole-decode test thirdparty/png_read_tests.cpp
  is a start), png_create_read_struct (setjmp), and
  png_init_read_transformations / png_do_background / png_build_gamma_table
  (checked libs-r10: png_read_start_row 0x5b01c0 calls
  png_init_read_transformations on every decode, but png_build_gamma_table
  is only called under PNG_GAMMA 0x2000 (0x5a6345) and png_do_background
  under PNG_BACKGROUND 0x80; the game's DoDecode never sets either, so both
  are unreachable in the game: emulator-only evidence would do. raiseError
  is done (libs-r13, thirdparty/paintlib_errors.cpp; its emulator spec
  shows the fopen / fprintf / fclose probes with the message recorded by
  contents). Still open: MakeBmpFromFile / MakeBmp (their catch (...)
  deletes the source and rethrows: a C++ try/catch around the game's
  throws, or naked code), DoDecode and png_create_read_struct (setjmp in
  their own frame: our C++ can't call _setjmp3 and be returned to twice;
  needs assembly like crt_setjmp.cpp), and the three large
  transformation functions (x87 pow / gamma; libs-r13 ran out of time).
  **c7 (final round, 2026-12-08):** png_init_read_transformations and
  png_build_gamma_table are reimplemented (thirdparty/png_gamma.cpp;
  verified in t7, 2026-12-09): pow 0x621da0 (platform) and _ftol are called
  through inline asm in the original's x87 order, so an emulator spec
  should cover the GAMMA / BACKGROUND / BACKGROUND_EXPAND / SHIFT / 16-to-8
  combinations, gamma 0 / NaN (the fcomp-unordered branch) and every
  background_gamma_type. png_do_background 0x5a7900 followed
  (thirdparty/png_background.cpp; verified in t7, whose tests and spec cover
  every colour type / depth with and without the gamma tables, null
  trans_values for alpha types, and 16-bit background words above 255 in
  the 8-bit composites). **s4 (2026-12-09): the last three done.**
  png_create_read_struct 0x5a5030 (thirdparty/png_create_read.cpp: an
  assembly frame like the original's around the _setjmp3 call, C++
  helpers after it; the in-process test lets png_error longjmp back into
  both frames), CPNGDecoder::DoDecode 0x5a4680 and CPicDecoder::
  MakeBmpFromFile 0x5a4a00 (thirdparty/paintlib_decode.cpp; their handlers
  are catch (CTextException), not catch (...), and DoDecode never calls
  setjmp itself). Verified with in-process tests and emulator specs.
- **Frame drawer tree left after wip/drawer-r9:** CDrawer::InitSurfaces
  0x42e430 (1,588 instructions, an SEH frame with 5 unwind states; every
  callee is verified now except ShowPeerConnectionMessages 0x42de80,
  Net_sub_49d8f0 (mov eax,[ecx+2Ch]; ret), SurfaceCopy_SelectFastest
  0x5c3740 and __RTDynamicCast 0x61f9f0, which it can call as they are).
  Its three surface set-ups (config Byte5B: primary + offscreen back
  surface with SetCaps 0x800; Byte5A: the same without SetCaps; else a
  primary flip surface with its back buffer), the pixel-format check
  against CGraphicsData::GetPixelFormat, the GFX/SND reopening and the
  cursor/text/landscape surfaces follow; read the asm from 0x42e8b4 on.
  An in-process test needs FakeDDraw surfaces plus stubs for the
  CGraphicsData / CSoundData calls. Also left: ShowPeerConnectionMessages
  0x42de80 (~400 instructions; lobby/peer texts from g_gameSettings, network
  side), the SurfaceCopy family in DirectX\Dsound.cpp (SelectFastest,
  Cpu_Detect / Cpu_GetSignature (cpuid under SEH) / Cpu_HasMmx,
  SurfaceCopy_LockedCopy / CopyRectsFpu / CopyRectsMmx / MeasureTime:
  QueryPerformanceCounter timing, so the emulator spec needs QPC probes;
  the copies are bit copies through fild/fistp and movq), __RTDynamicCast
  (a crt candidate), CGameThread::OnStart 0x5b6160 and CApplication::OnStart
  0x5b8d40. RenderTerrain's emulator spec is bounded (631/644 blocks: rare
  (probably reached only with the GAMMA / BACKGROUND transformations,
  which the game's DoDecode doesn't ask for: check before writing them).
- **Frame drawer tree left after wip/drawer-r10:** CDrawer::InitSurfaces,
  the SurfaceCopy family and the thread OnStarts are done (wip/drawer-r10).
  Left: ShowPeerConnectionMessages 0x42de80 (~400 instructions; lobby/peer
  texts from g_gameSettings, network side), __RTDynamicCast 0x61f9f0 (a crt
  candidate: called directly by InitSurfaces and the UI code; the RTTI walk
  with its SI/MI/VI helpers), GetMemberDword2C 0x49d8f0 (a 4-byte folded
  getter, not hooked yet: InitSurfaces pushes ECX after `sete cl` as
  DetachFromMedium's argument, so its upper bytes are the getter's ECX;
  hooking it needs ECX kept or the tests masking that argument), Win32::CThread::OnStart 0x610370 /
  CWindowedApp::OnStart 0x60f880 (the base start-ups the OnStarts call;
  _set_se_translator, PeekMessageA). CGameDrawer::EnumDevicesCallback
  0x5b7430. RenderTerrain's emulator spec is bounded (631/644 blocks: rare
  terrain pairs and merge-chain combinations); a spec that picks the three
  terrains of each uncovered table entry would close it. DrawFrame's and
  RenderTerrain's catch (...) unlocks (as __finally) have no exception test
  yet.

- CLobbySession::vf18_sub48 (0x5d2420, r18-part6, unverified): its CompareGroupIds run in lobby_text_reply.cpp matched the first 116 cases and then hung (probably a real ~string / operator delete on the stubbed text vectors or the inline destruction loop with a large `filled`); find the hang, re-add it to LobbyGroupIds_MatchOriginal and switch to S3RE_HOOK.

- Tests that run real operator new must keep vector `filled` within
  `capacity` (LobbyVectorMembers overflowed a real heap block, round 21);
  audit other vector tests for the same.

## Tiny C++ replacements that may change registers the original leaves (2026-12-09)

Round s3's tiny replacements broke callers because the C++ bodies (behind
the counting thunk) changed EAX/ECX/EDX/flags that the original leaves
(fixed with naked copies, docs/reimplementation_notes.md "Tiny functions
that leave registers"). Earlier rounds may have the same pattern, e.g.
`String_MaxSize` 0x402260: list the hooked functions of at most ~8 bytes
with a C++ body and check whether any caller uses a register they change;
make those naked copies.
- **`player_actions.txt` depends on timing in the portable program** (2026-12-28; `docs/portable_plan.md`, "Linux"): where
  its click builds depends on the frames drawn between two actions (`MarkBuildingSite` works some tiles off per frame), so the
  same program gives 52 or 17 of 60 pictures. Make the script wait for the state (all marks worked out) instead of a time
  (`tooling/input_script.cpp`, `SyncDrawThread`). Not in the portable build only: a settled state needn't be the one in the original's kept
  pictures. So: a new action of the script that waits until `draw_call_counter` has gone round (16 frames: each tile once), used only by this script,
  and new pictures of the original, together with its `ctrl+b` (`docs/todo/ui.md`).
