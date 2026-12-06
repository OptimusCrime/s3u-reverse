# Evidence and testing

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

## Evidence and testing
- **System-level checks for the network and lobby code (cleanup phase).**
  Single player covers only part of it (CNetBounceThread echoes the
  commands; the lockstep path runs). Ideas, cheapest first: (1) a local
  multiplayer game, two instances on this machine over DirectPlay TCP/IP
  on localhost, original vs ours, comparing the determinism traces and
  the packets; (2) for the lobby, whose servers are long gone, a small
  fake lobby server built from the reversed protocol (re/), driven by a
  script, comparing the original's and our client's traffic and UI
  state. Until then the network/lobby code has function-level evidence
  only (in-process tests and emulator specs with WinSock / DirectPlay /
  WinINet stubbed).
- **`run.py --self-test` stops early (found in round 16).** It raises a
  KeyError "WrongDescribe: 0 matching symbols in s3re.map" before it
  reaches the later pairings, so a wrong-implementation pairing whose
  function is gone or renamed breaks the whole run. Fix the pairing (or
  make missing symbols a reported failure) before the cleanup phase.
  Also `inventory.py check` doesn't flag rows of `re/functions.csv` with
  the wrong field count (three such rows broke `source_files.py apply`).
- **Full evidence set after round 13 (user, 2026-12-02).** Run the
  complete set without shortcuts once round 13 is merged: `--test` (all,
  twice, once with nothing else using the CPU), the full emulator suite,
  `--self-test` and every whole-game check (session 62 did this for
  round 12). Flaky in-process tests to watch: `DirectXDrawer_MatchOriginal`
  (failed once in the full round-12 run, op DirectX_CGameDrawer_Initialize,
  arg kind 4: only EAX differed, original 0xdddd0001 vs ours a pointer
  into the arena; probably state left by an earlier test, bisect the test
  order if it recurs) and `ConsoleThreadState_MatchOriginal` (round 10,
  cases 1918 and 81). Both passed in two full runs in session 62.
- **Emulator specs for the netsession code (session-r15, cleanup phase).**
  The 56 functions of framework/directx_netsession*.cpp were verified with
  in-process differential tests only (DirectXConnectionShortcut_*,
  DirectXGameNetSession_*), no emulator specs. Medium functions get full
  emulator evidence by policy: write their specs in the cleanup phase.
- **EDX results in the emulator (console-r11).** run.py compares EAX only;
  Win32::priv::ChecksumBlock 0x61b6a0 and Win32::ChecksumModuleCode
  0x61b6e0 return EDX:EAX (the sum half in EDX is compared in-process only,
  Win32Checksum_MatchOriginal). A `Spec.edx_mask` (Outcome.edx in emu.py,
  compared in run.first_difference) would close it, together with the CRT's
  64-bit helpers.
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
- **DirectX/netsession.cpp session code (session-r15).** session-r15
  verified 56 functions (framework/directx_netsession.cpp,
  directx_netsession_game.cpp; tests on the deterministic scene kit
  test/scene.h). Left in netsession.cpp: CTCPConnectionShortcut's
  constructor 0x5bacb0 (a local CDirectPlay, DPLCreateCompoundAddress,
  "Internet connection to " + host strings), EnumSessions 0x5bbd60 (a
  WCValSortedVector<CRunningSession> returned by value, ret 0x58) and its
  callback 0x5bc310 (370 instructions), GetPlayers 0x5bbfe0 (the second
  argument is a CRunningSession*, not a bool: GetInstance 0x5bb200 is
  called on it; EH map 0x6465aa: a catch(...) clearing +0x90, the result
  and temporary vectors unwound by 0x462b00 / 0x5bdf70 / 0x423a10) and
  OnDestroyPlayer 0x5bcad0 (slot 4: builds a temporary CPlayer from two
  by-value std::strings for nothing, removes the index entry). The
  EnumSessions / EnumPlayers callbacks 0x5bc580 / 0x5bc5f0 have no
  inventory rows yet (Ghidra missed them). Also left: the five
  Dsound.cpp CHelperThread/CLobbySession items above.
- **Lobby session constructor (ddraw-r13).** Left of the
  DirectX\Dsound.cpp-range lobby code: CLobbySession's constructor
  0x5c4930 (283 instructions: the Watcom members, a port retry loop on
  0x2740 with catches, three `new`s). CHelperThread's constructor,
  destructor and OnIdle 0x5c4520, StopHelperThread 0x5c4f30 and
  ~CLobbySession are verified (lobbyclient-r15: net/
  lobby_helper_thread_lifetime.cpp, lobby_session_lifetime.cpp).
- **DirectX/netsession.cpp session code (session-r14).** Left of the
  "session" group after session-r14 (which did the WinINet wrappers,
  Win32 internet handles and DirectX::CLocalPlayer/CRemotePlayer,
  game/framework/win32_internet.cpp, directx_play_players.cpp): 60
  functions in 0x5ba380..0x5bdcb0 (CConnectionShortcut,
  CTCPConnectionShortcut, CRunningSession operators, CGameNetSession,
  CGameLocalPlayer/CGameRemotePlayer, CDirectPlay::DPClose /
  EnumSessions / GetPlayers and the Net_sub_* helpers around them) and
  the Dsound.cpp CLobbySession constructor above. Small
  ones first (0x5bac70, 0x5bac80, 0x5bb200, 0x5bb800, 0x5bd220,
  0x5bd240, 0x5bd260, 0x5ba970, 0x5bb340, 0x5bb3a0, 0x5bb060); the
  fake IDirectPlay4 of directx_play_players.cpp's test can be reused.
- **Lobby client, rest of Dirk\lobbyclient.cpp (lobbyclient-r14, -r15,
  -r16).** Verified so far: net/lobby_client*.cpp, lobby_private_chat.cpp,
  lobby_session*.cpp, lobby_player_records.cpp, lobby_helper_thread*.cpp,
  lobby_group.cpp, lobby_chat_message.cpp, watcom/lobby_containers.cpp,
  watcom/lobby_vector_members.cpp, watcom/lobby_image_vectors.cpp. Left (65
  functions): the CLobbySession virtuals vfNN_sub48 (the lobby protocol's
  message handlers, 140..2700 instructions; 0x5cbad0..0x5d96b0), its
  members Login 0x5c50a0, GetLobbyServer 0x5c5730, Logout 0x5c5e80,
  TakeChatMessages 0x5c6160 (EBP frame with catch(...) that unlocks and
  rethrows), SendChatMessage 0x5c62b0, GetPrivateChats 0x5c9e20 (a local
  CPrivateChat vector filled by insert-at 0x5df950 and returned),
  SendPrivateChatMessage 0x5c9f60, AnswerPrivateChat 0x5ca210, JoinGroup /
  LeaveGroup / CreateGameGroup / CreateGroup / OpenPrivateChat
  (0x5ca430..0x5cb0b0), GetTextMessage 0x5cb4d0 and the Lobby_sub_*
  helpers 0x5c5c10, 0x5c67a0, 0x5c8630, 0x5c8e50, 0x5cb7e0, 0x5cbd00,
  0x5d0690; CGroup members 0x5db390 (a string from the entry 0x5ecee0
  through a local), 0x5db880, 0x5dbb60, 0x5dbf80; CLobbyClient 0x5dc870 /
  0x5dca40, GetLobbyServerNames 0x5dccb0 (a local WCValSortedVector<String>
  with real virtual finds), 0x5dce50, 0x5dd090; the Watcom members with
  inlined element copies: bare resizes 0x5deca0 (CSocketAddress),
  0x5df470, 0x5e1460, base copies 0x5e0cc0, 0x5e1280, and 0x5e0ab0,
  0x5e0ea0 (the CImageDescription pair 0x5de720 / 0x5e07b0 in
  watcom/lobby_image_vectors.cpp is the pattern); (lobby-r17 did the
  upper half's 0x5deca0, 0x5df470, 0x5e1460, 0x5e0cc0, 0x5e1280,
  0x5e0ab0, 0x5e0ea0 (watcom/lobby_pair_vectors.cpp,
  server_data_vector.cpp), CGroup::GetAddressText 0x5db390
  (net/lobby_group_address.cpp) and CLobbyClient's constructor 0x5dc870
  (net/lobby_client_construct.cpp) and destructor 0x5dca40
  (net/lobby_client_destroy.cpp); still left there: the handlers
  vf07..vf31 0x5d2790..0x5d96b0, CGroup 0x5db880 / 0x5dbb60 / 0x5dbf80,
  GetLobbyServerNames 0x5dccb0 (0x5dce50 done: SetTexts),
  0x5dd090); also the group's
  Sound_sub_5c45e3, CLobbySession::CLobbySession 0x5c4930 (in Dsound.cpp's
  range), Win32_sub_5c4f9e, CHelperThread::vf00_sub1c 0x5e1680. The
  CPrivateChat find pattern (inlined in ClosePrivateChat and others) is in
  lobby_session_chats.cpp / lobby_vector_members.cpp. Known differences
  so far: CGroup() leaves its strings' allocator bytes from an
  uninitialized frame byte; CGroup::Clear's entry sin_zero comes from an
  uninitialized local (both ignore_bytes + self-test pairings).
- **Lobby client below 0x5d2790 after lobbyclient-r17.** Done in r17
  (net/lobby_session_vectors.cpp, lobby_session_chats.cpp,
  lobby_session_logout.cpp, msvc6/string_search.cpp): TakeChatMessages,
  GetPrivateChats, SendPrivateChatMessage, AnswerPrivateChat, LeaveGroup,
  Logout, GetTextMessage, JoinGroup, CreateGameGroup, Logon (was
  Lobby_sub_5c5c10), vf00_sub48 (send datagram), std::string::find_cstr
  0x5d0690. Their CLobbySession fields not yet in lobby::LobbySession
  (+0x7d, +0xdc, +0xf8, +0x115, +0x118, +0x1a4 (inside statusList's
  declared span: statusList is probably shorter), +0x1a8, +0x1b8) are in
  lobby_session_logout.cpp's LogoutFields; move them into
  lobby_client_layout.h. Left below 0x5d2790: CreateGroup 0x5cab50 (many
  string temporaries whose allocator references are uninitialized frame
  bytes), OpenPrivateChat 0x5cb0b0, SendChatMessage 0x5c62b0, Login
  0x5c50a0, GetLobbyServer 0x5c5730, Lobby_sub_5cbd00,
  0x5c67a0, 0x5c8630, 0x5c8e50, the vfNN_sub48 handlers 0x5cd820..0x5d5990
  (0x5cb7e0, 0x5cc840 and 0x5d2420 done in r19-part6),
  CLobbySession::CLobbySession 0x5c4930; the pattern for all of them (stub
  every callee, the scene kit for operator delete, a stage variable for
  the EH map's unwinding, the inlined string destruction
  DestroyStringInline) is in lobby_session_logout.cpp.
- **Lobby handlers after r18-part6.** Done (net/lobby_text_reply.cpp):
  vf34_sub48 0x5d8270 (the GetTextMessage reply), vf31_sub48 0x5d96b0,
  CGroup::AddVisibleGroup 0x5db880 (was Lobby_sub_5db880). The file has
  a reusable inlined-ASSERT helper (AssertFailed: file and condition
  strings through two temporaries each, the 8-stage EH unwinding shared by
  these handlers, ThrowDataError or ThrowSyncError); the other handlers
  (vf05..vf39) have several assertions, some built with 0x401a10 /
  0x407880 instead (a second helper variant is needed), plus CGroup
  record work (0x5e3aa0, 0x5da8a0, 0x5dac50, 0x44d600).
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
  parts) gave identical output; the `--jobs 1` run was stopped after its
  first 70 specs (all identical). Run `python tools/emutest/run.py
  --require-coverage --jobs 1` once overnight and compare it (without the
  `[...s]` times) with a parallel run's output. (Session 45 found and
  fixed one schedule dependence: stale translated code after a spec's
  stub over FindPath; `--self-test` now checks split runs.)
- **186 verified functions have only test evidence** (never called
  in a whole-game check; see the progress page's tests-only list). Done
  so far: random maps (session 40) and an 8-player recording
  (fun8-seed2024-input31.bin). Still missing: longer games (10,000+ ticks,
  needs faster runs), a human-race variety, the user's late-game savegame
  (promised for later). 41 of them may run uncounted (called directly
  by our own replacements); `--skip-hooks CALLER` counts them (the
  original caller then calls our callee through the thunk).
- **Integration play:** the user hasn't played a normal game with all
  hooks active yet (CLAUDE.md workflow step 8).

- **Longer and more varied fast runs:** with `--fast` a 10,000-tick
  recording takes about a minute; record one (synthetic input records at
  normal speed, so a long one takes real time once) and check whether
  more replacements get called late (first-call ticks, `tools/first_calls.py`).
- **Run normal vs `--fast` on the other savegames** ("slot 2/3.sav") once;
  only "slot 1.sav" and the recording are shown identical so far. Watch
  `+0x2d2d8` (per-step counter, see LOGBOOK open questions).
- **Trace cache refinements:** cache the original's runs for
  check_determinism.py and check_random_map.py too; prune old entries.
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
- **Spec parts: duplicate top-level names (found session 56).** `null_string_count`
  is defined in common.py and again (differently) in ui.py; ui.py's wins for
  every part at call time (msvc6.py's string specs included). Also
  duplicated: PLAYER_LIST_LENGTHS, PLAYER_LISTS, ring_offsets,
  PLAYER_RECORDS, CAMPAIGN_MISSION, GAME_TICK, SETTLER_HIGH_WATER (ai.py vs
  common/logic/settlers). Check whether the values differ and rename; this
  is the LOGBOOK's "tooling guard" item.
- **Missing function start 0x41f6b0 (found by wip/menus-r5):** a CListBox
  member right after CListBox::UpdateLayout (ret 8: stores +0x410, the
  listener +0xb8's slot 0, Invalidate) is not in re/*_functions.tsv;
  CListBox_UpdateLayout's spec uses cover_until=0x41f6a1. Add it as a
  `manual` row of re/extra_functions.tsv (changes every spec's harness
  fingerprint, so together with other list changes).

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
- **CStaticText_MatchOriginal crashes after a heap change (libs-r13,
  2026-12-03):** with `--test "Static|Watcom|Png|Paintlib|UiControlMembers"`
  it faults in the game's free (0x6289f2, __sbh_free_block reading a null
  region) when PaintlibRaiseError_MatchOriginal frees the thrown
  CTextException's text copies (operator delete, correct by itself); it
  passes alone, with other filters, and when the copies are leaked (what
  the test does now). Probably the CStaticText test's string set-up
  (count bytes 0xfd..0xff, allocator byte from the rectangle's address)
  frees or shares a block wrongly and only some heap layouts show it.
  Start: free the copies again in paintlib_errors.cpp and step through
  CompareStaticText's case at the crash.
- **WatcomSortedFind_MatchOriginal is flaky in the full `--test` run
  (found round 8, 2026-11-28):** it failed in two agents' full runs
  (0x499b30, cases 159 and 372; also on main at 46e3d71) and passes when
  run alone. Probably heap-address or order dependent like
  GamePlayerSetup_Assign_MatchesOriginal. Start: run the full `--test`
  with the same seed and look at what case 159 compares.

- **Lobby.cpp, rest of the lobby group (lobby-r14, lobby-r15, lobby-r16).**
  r14 did 83 functions, r15 78, r16 11 (the CGamePlayerStatus vector's
  resizes / index check 0x5f4740 / 0x5f4830 / 0x5f4610, the sorted dword
  insert 0x5f3fc0, the CServerData vector's assign / insertAt 0x5f40b0 /
  0x5f40f0, the CImageDescription insertAt 0x5f4390, CLMGameStatus 0x5ec280,
  CUDPSession::AddSender 0x5ee8a0 (net/lobby_udp_senders.cpp), the list
  readers 0x5ec000 / 0x5ea0f0 (net/lobby_message_readers.cpp)). 10 of
  `tools/round_groups.py lobby` left, all larger and full of string
  temporaries whose allocator bytes come from uninitialized stack bytes
  (exclude them in the tests, as server_data_vector.cpp does):
  CLMLobbyServerList::GetServers 0x5e1710 (string pairs into a
  WCValOrderedVector<CServerData>; uses the now-replaced 0x5f40f0 / 0x5f40b0
  and the unreplaced base copy 0x5e1280 / resize 0x5df470); message readers
  0x5e8640, 0x5e8a40, 0x5e9220, 0x5e9b70 (size asserts that build their
  texts with String temporaries; 0x5e9b70 uses 0x5f3fc0); 0x5eae00 /
  0x5ebbb0 (size assert "GetSize () >= pos + GetUserDescriptionDatasize ()"
  0x7a28ac, line 0x643; they use CLMUpdateGroup::GetCount 0x5eac10);
  0x5eca70 (CAddress from a "host:port" string: find ':' 0x5f3bf0, substr,
  atoi-like 0x409b40), 0x5ecee0 (CSocketAddress to text, optionally with
  ":port" via _ltoa); CUDPSession::Receive 0x5ee5d0 (recvfrom 0x5ec990,
  CSocketAddress temporaries, the sender looked up / inserted (0x428d10),
  *lplpFrom out-of-memory check line 0x9bc). Note for the readers: the
  base copies 0x5e07b0 / 0x40a380 give copied strings the low byte of the
  source vector's address (a local of the reader) as allocator byte;
  lobby_message_readers.cpp reproduces it from the return slot
  (_AddressOfReturnAddress() - 0x28). The CUDPSession
  constructor/destructor/Open/RemoveSender have in-process evidence only
  (no emulator spec: WinSock fakes, Watcom vector and the exception-frame
  unwind actions); an emulator spec with WinSock wrapper probes and a
  vector preset would add to it.
  lobby-r17 did 0x5eca70 (CSocketAddress from "host:port",
  net/lobby_address_parse.cpp) and 0x5ecee0 (CSocketAddress::GetText,
  net/lobby_address_text.cpp); left in the lobby group: GetServers
  0x5e1710, the readers 0x5e8640 / 0x5e8a40 / 0x5e9220 / 0x5e9b70, the
  size asserts 0x5eae00 / 0x5ebbb0 (the same code with other getters) and
  CUDPSession::Receive 0x5ee5d0 (the scene kit's fake heap now makes
  their string temporaries comparable).
  size asserts 0x5eae00 / 0x5ebbb0 (the same code with other getters)
  (the scene kit's fake heap now makes their string temporaries
  comparable; their pair/list strings take allocator bytes from
  uninitialized frame bytes, so a test must mask those heap bytes).
  r19-part7 did CUDPSession::Receive 0x5ee5d0 (net/lobby_udp_receive.cpp).
- CLobbySession::vf18_sub48 (0x5d2420, r18-part6, unverified): its CompareGroupIds run in lobby_text_reply.cpp matched the first 116 cases and then hung (probably a real ~string / operator delete on the stubbed text vectors or the inline destruction loop with a large `filled`); find the hang, re-add it to LobbyGroupIds_MatchOriginal and switch to S3RE_HOOK.

- Destructors run inside `__except` filters (search phase) give the wrong
  free order whenever an inner frame has a `__finally` (found with
  ReadNetPlayerData, round 21): net/lobby_game_description.cpp
  (AppendFields), framework/directx_netsession*.cpp,
  directx_play_players.cpp, msvc6/crt_eh_vector.cpp. Check each against
  the original's unwind map; use `__try/__finally` + AbnormalTermination.
- Tests that run real operator new must keep vector `filled` within
  `capacity` (LobbyVectorMembers overflowed a real heap block, round 21);
  audit other vector tests for the same.
- Lobby code with in-process evidence only (rounds 20/21, C++ EH frames):
  emulator specs if the harness learns C++ throw/catch and mirrored
  frames; no whole-game check reaches the lobby.

- **Lobby_CPlayerProtocol_SendAcknowledgements mismatches under
  `run.py --build Debug` (found b1-part3, 2026-12-06).** It passes with
  the default Release build; in Debug the uninitialized stack local it
  compares is filled with 0xcc by the runtime checks. Either make the
  spec ignore that local or document Debug as unsupported for it.
