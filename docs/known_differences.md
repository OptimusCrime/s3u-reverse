# Known differences from the original

Reference (until 2026-12-28 part of the backlog): where our code knowingly does something else than S3.EXE, and why
that is accepted. None of it changes a game that runs normally: they are bytes nobody reads, the order of clean-up while
the program ends with an error, and bugs of the original that valid data never reaches. What is still open is in
`docs/todo/`.

They are grouped by the decided rule they fall under (`docs/reimplementation_notes.md`); the details are at each
function (comment, inventory notes). A new one: add the function to the matching group in one line.
What is said here of tests, masks and stack slots comes from the 32-bit build, whose functions were compared one by one
with the original's; it was dropped on 2026-12-29 (`docs/cleanup_plan.md`, step 5).

## Differences with a reason of their own

- **AI::SendPrioritizeSite 0x58e510 (`ai_commands.cpp`; the only one that could change a game):** a computer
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

- **The internet lobby (2027-01-02):** the original talks to it over UDP, with passwords and the serial number in clear text. Ours puts the same messages through an encrypted TCP
  connection to our own server, without the serial number, and opens no port; only towards the test server on the same computer, when a check asks for it, does it do as the original
  (`docs/network_layer.md`, "Encryption"). So it can't use servers made for the original, and the original can't use `s3lobby`.
- **Updates from a lobby server (portable program, 2026-12-28):** an update is a Windows program that changes S3.EXE. The original starts it
  at its next start; our program downloads it as the original does, but never starts it (as with the original's `-nopatch`).

- **Closing a network session (`CGameNetSession::DPClose`, 2027-01-01):** the original (0x5bb950) deletes the players' records by their place in
  the index, out of which the local player takes itself meanwhile; the record that moves up into its place is never deleted (lost memory). Ours
  deletes every record once.

- **Damaged maps and savegames (`map_file.cpp`, `file_check.cpp`, 2027-01-01):** a damaged file normally fails its checksum and is refused, by
  both. The lists of saved games open files without that check, and a file made by another program can have a right checksum. There S3.EXE
  (a) searches for ever when a chunk on the way says it has 0 bytes (`GetChunk` 0x4a60f0 steps on by the size as it stands, backwards too);
  in ours the file ends at a chunk smaller than its header or larger than 2 GB, and a wanted chunk larger than the file isn't there;
  (b) reads from address 0 or past a chunk's end when one is missing or shorter than its own counts say (`ReadPartySetup` 0x4a67c0,
  `LoadSaveGame` 0x508fa0, the computer players' state 0x596380, ...; missions and the tutorial don't look at the error of opening either). Ours
  looks the file over first and refuses it as both refuse an unreadable one: the map selection and the two ways to load a game with their own
  message, missions and the tutorial with the map selection's, `-map` by ending the program, a guest of a network game as when its file isn't the host's; the lists leave out a saved game with a header that is too short. All 250 maps of the game's folder and all
  173 savegames found on the development machine count as whole. All of those are of version 160; of the older ones that are still accepted (150 to 159)
  none was at hand. The chunks that S3.EXE does without in an older savegame are asked for from the same versions on; it reads all others
  in full at every version, without a default.

- **Choosing a team by clan (`FindTeamForClan`, clean-up, 2026-12-29):** when a player of the same clan has no team
  yet, the original never leaves its loop (the game hangs); ours goes on to the free teams.

- **The lobby's banner (`banner_picture.cpp`, clean-up, 2026-12-31):** read with stb_image, no longer with our copies of PaintLib, libpng
  1.0.2 and zlib 1.1.3. 355 generated files of every colour type, depth and interlacing gave the same colours, and 1,779 damaged ones are
  refused by both. Differences: a file whose chunks have right checksums but whose compressed data is wrong inside (its own checksum,
  bytes after the end) is shown, where the original leaves the banner as it was; grey pictures of 16 bits are shown (our copy of the old
  decoder wrote beyond its row there and could crash); a picture that can't be opened no longer changes Windows' error mode.

- **Lists of the lobby and of the network menu (clean-up, 2026-12-29):** the original's list grows by an empty entry when
  an empty list is read at some index; most of ours read an empty value and leave the list as it is.

- **Out of memory (clean-up, 2026-12-28):** ends the program with `std::bad_alloc` instead of the original's own
  "out of memory" exceptions with file and line.

- **ProtectCD_RunEmbeddedCheck 0x5b2f70 (s5):** when GetVersionExA fails
  (never with the correct size) the original reads the platform id from
  uninitialized stack; ours from a zeroed structure. Everything else,
  including every filler GetModuleHandleA / timeGetTime call of the
  obfuscation, is reproduced in order.

- **What happens while an exception passes (clean-up, 2026-12-29):** every object is destroyed by its own destructor and
  every `catch (...)` is C++'s. Until then the frames of S3.EXE were imitated state by state (how far that went is in this
  file's history). The order of frees can differ from the original's, only on the way to an error message or the program's end.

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
  - Record bytes: LobbyClient::CGroup::Clear 0x5dadf0 (the group's
    entry +0x68..+0x77, i.e. the record's +0x38..+0x47: copied from its
    local CGroupInfo, whose constructor 0x5e2d20 writes only up to +0x37;
    ours 0; masked in the spec; found 2026-12-17 when the local became a
    typed `GroupRecord`, the old byte buffer was 8 bytes too small).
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
    exception above.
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
    0x494990 (code 8: GameConfig::FirstLogon's flag passed as a dword whose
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
  game):** CGameData::PushUiFeedback with world +0x15394ac outside 0..10 (the
  original faults at 0x4febef), ProcessEvents' CountMilitaryBuildings with
  an owner >= 20 (writes into the chat buffer), CNetSession::SendTypedKeys
  with more than 1022 keys (overflows the original's frame; ours copies
  1022 and sends the same size), CNetSession::OnCreatePlayer with a map
  name over 255 characters (overruns the packet in both, into different
  neighbours).

- **Kept as the original has them (no difference, for reference):**
  ReadSettings 0x40d700 reads "CDAudio" twice and has an impossible
  ScrollSpeed check; RenameOldMultiplayerMaps 0x406420's "other error"
  branch is unreachable (rename returns 0 or -1); OnPrivateChatButton 0x444f50 opens a
  chat only when the last slot is not -1; the inlined Watcom appends and
  index checks of ApplyTeamSetup / UpdateControls go through the
  equivalent insertAt 0x428d10 / PtrVector_Index (the empty error hook
  0x59f200 left out); the never-taken null checks of strings built from
  constant texts are left out (CMainMenu, CFTPThread::Main,
  CCampaignDialog).

- **The C runtime of 2000** (2026-12-31): its functions are the standard library's now, or small ones of ours (`msvc6/format.h`,
  `random.h`, `dates.h`, `characters.h`, `truncate.h`), compared with the old ones before those went. What differs, none of it
  in a game's own texts: a date before 1970 is an empty text (the original crashed on it); a letter after a % that the
  game's formats do not use (e, g, n, p, S...) writes nothing (`%n` wrote to memory); a text with a zero character inside
  is converted up to it for an edit field (the original looped for ever); no double-byte code pages (never reached: the
  portable program always has 1252); hundredths above a billion may round differently in the last digit (2 of 20 million; all up
  to 10 million are the same); the character 0xFFFF can be typed into an edit field (no keyboard sends it).

- **Windows' exceptions through our real classes** (found 2026-12-22): MSVC 6's frames destroy bases and members on every exception
  that passes, access violations included; ours only on C++ exceptions. It matters only after a fault that is caught
  (the threads of the 32-bit build turn faults into CStructuredException, 0x610380). Done by hand
  (`msvc6::DestroyingBaseOnFault`) in ~CGameRemotePlayer and ~CGameNetSession; about 50 others were not checked.
