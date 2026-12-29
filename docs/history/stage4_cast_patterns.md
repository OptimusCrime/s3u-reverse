# Stage 4: what the remaining items were (cast patterns; done 2026-12-25)

Analysis of 2026-12-19 on ad6a82fc (8210 of 10162 functions clean, 80.8 %),
made with `python tools/typing/cast_patterns.py` (rerun it; `--show
FAMILY` lists the places, `--area AREA` one area). It uses
`tools/idiomatic.py`'s own detection, so the totals are the measure's:
3009 items (2514 casts, 291 untyped objects, 194 `S3RE_CALL_AS`, 10 slot
calls) in 1994 functions. **1432 of those functions have exactly one item
left.** Text-based classification: counts are estimates for ranking.

The main finding: there is no second "deleting destructors" left. Casts
that are a whole argument of a typed call spread over 346 different
callee parameters (the most: 13); the root declarations of the rest are
mostly per-file. What repeats is a handful of idioms, below.

## Families

First match wins. *only*: functions whose items are all of this family
(clean if the family goes); *one*: of those, functions with a single item.

| Family | items | only | one | approach | risk |
|---|---:|---:|---:|---|---|
| argument of a typed call (the callee's parameter type is wrong) | 382 | 163 | 141 | `retype.py` per callee parameter; long tail (346 parameters) | low, per callee |
| pointer kept in a number (`reinterpret_cast<uintptr_t>`) | 287 | 123 | 114 | per file: arithmetic -> typed pointers, compares -> pointer compares | low |
| untyped self (`void*`/number object) | 287 | 209 | 209 | 75 always cast self to one class (30 hooked): `retype.py`; 184 never cast it (passed on as `void*`) need the class first | low/medium |
| parameter/local read as another type | 274 | 120 | 104 | file by file | - |
| pointer-to-number helpers (`Address`/`Word`/`Addr`/`Ptr`/`U`, 68 definitions + 135 calls) | 206 | 131 | 121 | the calls feed integer parameters of typed calls: retype those parameters, then `unused_helpers.py` | low |
| hand-written function type (`S3RE_CALL_AS`) | 194 | 140 | 134 | `typecall.py`: 71 fail on the argument count: folded functions (`NoOp_retN`, `JmpThunk_*`, `AdjustorThunk_*`) used with several signatures; needs a way to declare one address with several types | design decision |
| pointer arithmetic on bytes | 177 | 71 | 65 | file by file, struct fields | - |
| number turned back into a pointer | 151 | 57 | 54 | goes with "pointer kept in a number" | - |
| field read as another type | 126 | 66 | 60 | type the field (`infer2.py --fields`, hints) | low |
| forwarding helpers (call an address they are given) | 118 | 105 | 105 | **`forwarders.py` (this batch)**, the rest by hand | low |
| self cast to a class | 111 | 37 | 36 | retype self | low |
| call result read as another type | 87 | 44 | 43 | retype the callee's result | low |
| view cast to a `...Virtuals` struct | 81 | 41 | 33 | real virtual classes, class by class (stage 4 proper) | high, structural |
| virtual base table (vbtable) read | 77 | 22 | 14 | real virtual bases (old iostreams, lobby classes); else a documented exception | high |
| MSVC 6 string allocator byte from a register | 72 | 54 | 52 | **inherent**: the original stores a leftover register byte; documented exception (`docs/reimplementation_notes.md`) | measure decision |
| function address as data | 54 | 22 | 21 | typed function-pointer fields | low |
| address number | 47 | 15 | 12 | mostly CRT/thirdparty data | - |
| vector element as `Bytes() + i * size` | 47 | 23 | 21 | typed element vectors (as `vector_data.py`) | low |
| Win32 / COM / CRT API argument | 44 | 25 | 23 | partly inherent (`FormatMessage` ALLOCATE_BUFFER, `SetWindowLong`, `GetProcAddress`); the rest typed | exception |
| vtable word stored or read as a number | 43 | 16 | 13 | goes with real classes | structural |
| containing object by offset (container_of) | 42 | 14 | 6 | real bases (`inherit.py`) | medium |
| return address / stack slot (`_AddressOfReturnAddress`) | 12 | 7 | 6 | inherent (reproduces the original's stack) | exception |
| other / slot calls | 90 | 48 | 45 | - | - |

## Ranked sweeps

Ranked by functions that become clean per unit of risk and work.

1. **Forwarding helpers -> `S3RE_CALL`** (`tools/typing/forwarders.py`):
   105 helper functions, every call through them gets checked. First run
   (2026-12-19): the tool proposed 69 rewrites; the 18 in
   `msvc6/host_crt_iostream.cpp` / `host_crt_streambuf.cpp` were taken
   out (clang matched names that are declared only later in the file or
   in another namespace; the tool now checks the order, not yet the
   namespace), the rest went in with 3 calls by hand (52 `S3RE_CALL`s,
   helpers in tutorial, logic_step, logic_thread_calls, panel_drawer,
   ai_request_agents, dialog_construct_kit, game_settings_remote_setup
   deleted). Measure: 80.79 % -> 80.92 % (10162 -> 10146 functions, 2514
   -> 2498 casts). Left, by the tool's reasons: 39 not declared
   (CRT names in `host_crt_*`, `adddecl.py`), 20 address not a known
   function (a parameter or a vtable word), 19 argument count (folded
   `NoOp`, see 4), 16 argument type, 13 result type unknown (template
   `R`), 10 more casts, 6 result width, 4 result type. Next: the
   host_crt files with a namespace check, then the argument-type ones by
   hand. Smaller gain than hoped: most of the 105 helpers have callers
   the tool can't take yet.
2. **Untyped self that is always cast to one class**: 75 functions (30
   hooked, 45 file helpers such as `AsSurface(void*)`); `retype.py` for the
   hooked ones, delete the conversion helpers whose callers have the
   class. About +0.5 %.
   First pass (2026-12-19): a text check of the 285 untyped-self items
   (every use of self inside one `static_cast`/`reinterpret_cast<X*>`)
   found 73 with one target, fewer real ones than counted: many targets
   are byte or dword views (`std::uint8_t`, `std::uint32_t`: vbtable
   reads, container_of, the dword classes), folded getters that serve
   several classes (`GetMemberDword2C`, `GetMemberDword64`,
   `Lobby_EqualField4`, `Folded_GetMember8`, `GetterView`: sweep 4's
   typed aliases), and the generic `As<T>(void*)` templates. Done:
   9 hooked functions retyped (`std_multimap_empty_580230` ->
   `TreeHeader`, `DirectX::CApplication::SetActive`/`IsActive` ->
   `CDirectXApplication` (the file's `ApplicationView` deleted; the two
   callers of `DirectX_GetApplication` now call it as the `__cdecl`
   function it is and downcast its `CApplication*`),
   `CLocalPlayer::HasMessages`, `CLMPlayerdata::Text` -> `CLMGeneric`,
   `Net_CallSession5bb910` -> `CGameNetSession`,
   `Lobby_MessageBlockIterator_Value` -> `BlockIterator`,
   `HOUSE_REQUEST_NOTE_Init` -> `RequestNote`,
   `HOUSE_REQUEST_AGENT_TakeNote` -> `BlackBoardAgent`) and the helpers
   `AsLocal` (now a `static_cast` downcast from `CPlayer`), `AsCensus`,
   `AsRequest`, `AsPointer` deleted, `TakeNote`/`AddNoteUnder` typed.
   Measure 80.92 % -> 81.07 % (10146 -> 10142 functions, 8210 -> 8222
   clean; untyped 289 -> 275, casts 2498 -> 2490, `S3RE_CALL_AS` 194 -> 192). Left of the 73, worth doing: the
   conversion helpers whose callers are hooked functions with a `void*`
   self (`AsException`/`AsFileNotFound`/`AsAssertment` in the
   win32_* exception files, `AsSurface`/`AsLandscape`,
   `AsHandle`, `AsStructured`, `TextOf`, `AsSession`, `AsElement`,
   `Messages`/`Vector` in protocol_lists): retype those callers first;
   `Lobby::CTimeStamp` (Now/Since/Set: a one-dword class, needs a
   `CTimeStamp` struct for `PlayerProtocol::sinceStamp`, which is also
   used as a number), `Lobby_CServerData_Equal` (its caller is a
   container callback with dword arguments), `TypeInfo_Equals` (two
   different local `TypeInfo` structs), `StringDictIter_Value` (the
   caller's iterator is a `words[5]`; same layout as
   `lobby_protocol::BlockIterator`, a shared Watcom dictionary-iterator
   struct would serve both), `AiPairVector_Destroy`/`Exception_Destroy`
   (local structs, declared in generated callee headers).
3. **Pointer-to-number helpers**: 131 functions have nothing else. Most
   calls are arguments of typed calls whose parameter is `std::uint32_t`
   for a pointer: retype those parameters (`retype.py`), rerun
   `chains.py`, `unused_helpers.py`. About +1 %.
   First pass (2026-12-19): the 204 items are not one root but a long
   tail of small ones, file by file; fewer than half are "an integer
   parameter that is really a pointer". Done: `CMapFile_AddChunk`'s data
   -> `const ChunkHeader*` (callers pass `&chunk.header`;
   `ChunkHeader` added to `class_methods.py`'s TYPES),
   `Lobby_CLobbyProtocol_ReceiveData`'s data -> `const void*`,
   `Net_IsvListFirst20`'s self -> `SkipListIterBase*`,
   `LobbyImageDescription_Copy` self/result -> `ImageDescription*`,
   `Lobby_ScaleBy4_44c450` -> `RECT* (RECT* out, ...)` (its three callers
   lost their casts), results returning self as a number ->
   their pointer (`WCIntVector_Construct`, `WCIntVector_ConstructBare`,
   `UI_CopyWords_418fb0`), `DpName`'s names -> `char*`, and the local
   forwarders `CallThis` (console_patch_runner, game_settings_remote_setup)
   / two `CallOn`s (prepare_draw_data) -> typed `S3RE_CALL`s; helpers
   deleted by `unused_helpers.py` (5, 3 put under tests). Measure
   81.07 % -> 81.28 % (10142 -> 10133 functions, 8222 -> 8236 clean,
   casts 2490 -> 2460); this family 204 -> 185 items.
   Left, by kind (`cast_patterns.py --show pointer-to-number`):
   - **allocator / leftover-register bytes** (`static_cast<std::uint8_t>(Word(x))`,
     `(Word(x) & 0xffffff00) | al`: about 20 of the items, console_patch_keys,
     ftp_thread_construct, lobby_address_parse, lobby_client_records,
     menu_net_thread*, skiplist_nodes2, win32_structured_exception,
     lobby_manager_members, drawer_surface_setup, lobby_session,
     win32_registry): sweep 8, the documented-exception helper;
   - **folded functions** (`S3RE_CALL_AS`, `S3RE_CALL_FOLDED_RET`,
     `LobbyClient_CGroup_GetText` on a `DirkPlayer`,
     `CMessageQueue_vf02` in ui_image_draws, `GetDword84`, which
     `class_methods.py` gives `GameConfig` as `CMapFile*` because the
     folded getter 0x412340 was typed for another class: config +0x84 is
     the sound format number 1/2/4): sweep 4;
   - **duplicate structs for one class**: `DrawMessageLine` (draw data)
     = `MessageLine` (logic thread), `DrawExtraSprite` = `LogicRecord24`
     (twice) = draw_data.cpp's byte rows; unify them, then the last two
     `CallOn`s of prepare_draw_data (`MessageLine_Assign`,
     `MapEffects_CollectVisible`) become typed calls and `U` goes;
   - **Watcom skip-list nodes as numbers** (skiplist_ops, `Node` =
     `std::uint32_t*`, `NewNode`/`DeleteNode` taking numbers): a typed
     node struct for the whole file;
   - `CSoundData_Open`'s window (HWND; the callers' `CDrawer::window` is a
     `void*`): retype together with `SetCooperativeLevel`/
     `TryPriorityLevel`/`OpenDirectSound` and the field;
   - the map file's chunk dictionaries store buffer pointers as dword
     values (`BufferValue`/`BufferOf` in map_file.cpp): a typed value
     slot;
   - views (vtable slot calls in game_player_setup_net_data,
     menu_thread_start), Win32 `PostMessage`/`SetWindowLong` arguments
     (API boundary), and the rest per file.
4. **Folded functions with several signatures** (`S3RE_CALL_AS` 71 +
   forwarders 19). Decided (user, 2026-12-19): a typed alias per
   signature. Mechanism (first pass, 2026-12-19): `S3RE_FOLDED(address,
   SharedFunction, Alias);` in `game/call.h` registers an alias (a function
   of its own with the trivial body) for the address, `call_lint.py` then
   accepts `S3RE_CALL(address, Alias)`; injected build: the address with
   the alias's type, direct build: the alias. A jump thunk's alias is its
   target (`tools/thunks.py gen` registers all 16). Documented in
   `docs/coding_style.md` ("Folded functions"). Done: `watcom::ErrorHook`
   is the typed alias `ContainerErrorHook` of NoOp (its result, the
   leftover EAX, was never used) and 12 NoOp calls on containers go
   through it; aliases `Credits_DescribeException`,
   `NetSession_EmptyHook` (NoOp), `EconomyAgent_EmptyBaseSlot`,
   `BlackBoard_EmptyBaseSlot`, `CGameData_EmptyJob` (NoOp_ret4),
   `NetThread_IgnoreMessage` (NoOp_ret8), `CDropdown_GetSelection`
   (adjustor thunk 0x422110, 5 calls); 8 jump-thunk calls now name their
   target (`Win32_CThread_OnStart` x3, `DirectX_CSurface_Destroy` x2,
   `DirectX_CConnectionShortcut_Destroy`, `DirectX_CPlayer_Destroy`,
   `Win32_CInternetHandle_Destroy`, `CScreenElement_Destroy`); the shared
   getter 0x412340: `GetMemberDword84` returns the plain dword, aliases
   `GameConfig_SoundFormat` (method `GameConfig::GetSoundFormat`, was
   `GetDword84` typed `CMapFile*`) and `GameSettings_MapFile`
   (`SHARED_GETTERS`). Measure 81.28 % -> 81.44 % (10134 -> 10144
   functions, 8237 -> 8261 clean; casts 2460 -> 2449, `S3RE_CALL_AS`
   192 -> 171). `typecall.py`'s argument-count failures 69 + 35 -> 49 +
   21. Left:
   - `JmpThunk_5befd0` (Win32::CObject::Destroy) x5: the callers pass the
     CObject part as a number (`AddressOf(self) + k`, `object + k`,
     `QueuePartAt` = a `CMessageQueue*`, not derived from `CObject`): type
     the parts first;
   - adjustor thunks with part types still to find: `AdjustorThunk_41b630`
     / `42a280` (CButton parts), `5b53c0`, `5dc1a0` / `5dc1b0` (lobby
     +0xf0 part), `425140` (the scrollbar of a list, +0x198),
     `ImportThunk_5b8fb0`, `Lobby_GetMemberOfPartAt4` x3,
     `Lobby_DestroyMessageBlockAt4` x2, `SoundEffectList_DestroyBufferAt4`;
   - not folded, but failing the same check: the variadic functions
     (`Hooked_DebugLog` 9, `HostCrt_Fprintf` 4, `HostCrt_Execl` 3,
     `HostCrt_Spawnl`; `typecall.py` compares the argument count and
     doesn't know `...`), the naked `HostCrt_Free` (8; declare it
     `void __cdecl HostCrt_Free(void*)`), `Dialog_Shutdown` /
     `Menus_StopBriefingAudio` (called with ECX set, a `__cdecl` without
     arguments: ECX is not an argument, but dropping it changes the
     injected code), `StaticInit_7a7a18_470e00` x2;
   - `class_methods.py`'s other `SHARED_GETTERS` (e.g. `DirkPlayer::IsLocal`
     = `CSoundData_IsEnabled`, `GetMemberDword2C`/`64`/`70`): the methods
     cast `this` to the shared function's class; an alias per class (as
     0x412340 now) removes those casts from the generated headers.

   Second pass (2026-12-20): `typecall.py` knows `...` (a call with at
   least the fixed arguments passes; the others must be one dword each:
   integers up to 32 bits, pointers, arrays). The variadic calls are
   ordinary typed calls now: `Hooked_DebugLog` (all `S3RE_CALL_AS` and
   `CallCdecl` uses; the helpers in directx_netsession_game /
   net_session_players return `void`, their callers never read EAX),
   `HostCrt_Fprintf` (sync_dump's and paintlib's files are
   `msvc6::Msvc6File*`; the FILE struct moved to `msvc6/crt_file.h` and
   `g_crtStderr`/`g_crtStdout` are that type, `CrtFile` is an alias),
   `HostCrt_Execl` x3, `HostCrt_Spawnl`; `HostCrt_Free` is declared
   `void __cdecl HostCrt_Free(void*)` (naked, so the parameter is only its
   type) and its 13 callers (`S3RE_CALL_AS`, `calls::At<FreeFn>`) are
   typed calls. DebugLog's folded `ret` as empty destructor / cleanup:
   aliases `EmptyDestructor` (`__fastcall`, the object in ECX) and
   `EmptyCleanup` (`__cdecl`, two arguments), `S3RE_CALL(0x00428720,
   EmptyDestructor)` in list_deleters, skiplist_nodes,
   win32_app_destructors, protocol_player_index_copy,
   lobby_connection_closed. In the direct build those two (list_deleters,
   SkipDestroyNode_472eb0) used to call our DebugLog itself with the
   object as the format; now the empty alias. `SHARED_GETTERS`: 11 typed
   aliases (`DirkPlayer_IsLocal`, `DirkPlayer_GetRequestStamp`,
   `CSiedlerMainWindow_IsRightButtonHeld`, `GameConfig_Byte60`,
   `GameSettings_AreSlotInfosRequested`, `CLobbyManager_GetState`, and
   the handle getters of 0x618250 `CWindowBase_GetHandle`,
   `CWin32Handle_GetHandle`, `CRegistryKey_GetHandle`,
   `CInternetHandle_GetHandle`, `CMemoryBlock_GetData`, which replace
   `TYPED_GETTERS`); no generated method casts `this` or its result any
   more. Measure 81.44 % -> 81.68 % (10144 -> 10155 functions, 8261 ->
   8295 clean; `S3RE_CALL_AS` 171 -> 143, casts 2449 -> 2446; generated
   files' casts 15686 -> 15675). Still left of this item:
   `JmpThunk_5befd0` and the adjustor thunks above (part types),
   `Dialog_Shutdown` / `Menus_StopBriefingAudio` (ECX),
   `StaticInit_7a7a18_470e00` x2, png_free's `HostCrt_Free` call (it
   returns free's EAX: needs a result-keeping alias),
   `S3RE_CALL_FOLDED_RET` in net_session_small / ui_control_members (the
   object is still a number there), the `const_cast` getters
   (`GetMemberDword2C`/`70`/`18`, `Folded_GetMember4` on `LobbyIdObject`:
   no cast counted, but an alias per class would read better).
5. **Argument of a typed call**: callee parameters with the wrong type,
   from `cast_patterns.py`'s list "casts that are a whole argument of a
   call" (GameOperatorDelete 18, MakeEffect 13, Lobby_EqualField4 7,
   HostCrt_Localtime 6, Win32_CObject_Construct 6, ...). About +1.5 %,
   spread over many small `retype.py` specs.
   First pass (2026-12-20): the 13 map effect builders
   `MapEffect_Make_5439xx..543f70` take the start tick in EDX; their
   EDX parameter is `std::uint32_t tick` now (retype.py, 30
   declarations), so `MakeEffect(self, tick, ...)` needs no cast and the
   callers' `Edx()` / `Tick()` helpers (map_effects, map_effect_spawns,
   spell_goods) and the casts in spell_units / spell_effects /
   spells_land are gone; the callers that passed `nullptr` pass 0. The
   time_t locals of console_on_start (BuildTestRunText) and lobby_chat_log
   (`now`, WriteLine's parameter) are `std::int32_t`, so `HostCrt_Time` /
   `HostCrt_Localtime` take them without a cast. Measure 81.68 % ->
   81.90 % (10155 -> 10152 functions, 8295 -> 8315 clean, casts 2446 ->
   2421). Left, by callee: `GameOperatorDelete` (callers that hold the
   block as a number: per file), `Lobby_EqualField4` (0x606ac0 is a
   folded id getter on several classes: typed aliases per class, as in
   sweep 4), `Win32_CObject_Construct` / `_Destroy` (the classes have no
   `CObject` base yet: sweep 7), the save header's `save_time` (a time_t
   kept as `std::uint32_t`; map_select_fill_list appends it to a
   `std::uint32_t` vector, so retyping it needs that vector too) and the
   `localtime` results kept as numbers, `Host_Ostream_Write` /
   `Host_Istream_Read`, `Crt_wcslen`, `__movsd`/`memcpy` (byte copies of
   typed records), and the long tail of one or two casts per callee.
   Second pass (2026-12-20): `Lobby_EqualField4` (0x606ac0) has typed
   aliases `LobbyClient_CGroup_IsSame` / `LobbyClient_CPlayer_IsSame`
   (S3RE_FOLDED, net/lobby_client_records.cpp), used by Group::IsSameEax,
   Player::IsSame, CPrivateChat::operator==, lobby_remove_player (its
   ChatAt gives a `lobby::PrivateChat*`), lobby_send_chat and
   lobby_session_chats; the struct tm is one type, `msvc6::Msvc6Tm`
   (msvc6/crt_tm.h; crt_time.cpp's own CrtTm is gone, so _Strftime is an
   S3RE_CALL), the save header's `save_time` is a `std::int32_t` time_t
   (its vector in map_select_fill_list is a WCValOrderedVector<long>:
   `IntVector::AppendFrom(const std::int32_t*)`) and the four localtime
   results are `const Msvc6Tm*`; CEventFile's fields are typed (`Istream
   istream` +4, `Ostream ostream` +0x10, `std::uint8_t* buffer` +0x74), so
   its `Host_Ostream_Write` / `Host_Istream_Read` / seek / tell calls take
   them without a cast; `Crt_wcslen` / `Crt_wcscpy` take MSVC 6's wchar_t
   (`std::uint16_t`, the game's wide strings); `GameOperatorDelete`
   callers that passed a `void*` field through `reinterpret_cast<void*>`
   (Watcom `data`, game_teams) or a pointer through the `std::uintptr_t`
   overload (draw_thread_game_ended, game_setup_choose_map) pass it
   directly. Measure 81.91 % -> 82.06 % (10152 -> 10154 functions, 8315
   -> 8332 clean, casts 2421 -> 2378, called 143 -> 142). Left:
   `GameOperatorDelete` callers that hold the block as a number (with the
   `std::uintptr_t` overload deleted, 28 calls in 23 files: AI vectors
   with `std::uint32_t begin` fields (ai_army_attack, ai_census_settlers,
   ai_request_agents), argument arrays (ai_expand_empire_agent,
   ai_map_worker_agent), deleting destructors by address, list parts and
   cells (ui_list_parts' ConstructFn), net thread / session nodes, the
   connection dialog's unwind slots; each needs its field or callback
   typed first: sweep 6 or per file), `Win32_CObject_Construct` /
   `_Destroy` (sweep 7), `CEventFile_Close`'s fstream close (ours is
   `void`, the original returns its EAX: still S3RE_CALL_AS), the long
   tail.
6. **Typed fields** (field read as another type, function address as
   data, vector elements): `infer2.py --fields` with hints, typed
   function-pointer fields (blitters, CRT handlers). About +1 %.
   First pass (2026-12-20): the AI's two vector globals are
   `ai::AiVector<Element>` (ai_layout.h; MSVC 6 std::vector with
   `Element*` begin / end / capacity_end): `AiHunterVector` (g_aiHunterVectors,
   `HunterEntry` moved there from three .cpp files) and `AiCatapultVector`
   (g_aiCatapultVectors, settler ids), so AppendHunter / AppendCatapult,
   PruneHunters, SendHunter, AttackEnemyCatapults, RebuildAssignedSettlers,
   ProcessWorldEvents and their tests walk them as pointers; the eh vector
   helper's `EmptyVector` (AiPairVector_Construct / _Destroy, the score
   vector) has `void*` begin / end / capacity. zlib's function-pointer
   fields are typed (`ZAllocFunc zalloc`, `ZFreeFunc zfree`, `ZCheckFunc
   checkfn`, png_struct.h): Allocate / Release / the check call need no
   cast, inflateInit2_ stores `S3RE_CALL(kZcalloc, zlib_zcalloc)`,
   png_zalloc / png_zfree take zlib's `void* opaque` (as libpng's do) so
   png_create_read_struct stores them directly, inflate_blocks_new takes a
   `ZCheckFunc`. `GameOperatorDelete` callers typed: ui_list_parts'
   `NewObject` is a template over the object type with a lambda
   constructor (no `ConstructFn` over numbers), the list cell's edit
   control block, the download dialog block (lobby_dialog_members), the
   team setup's local string vector (`msvc6::String* buffer`), the chat
   text's `WString::Block()` (logic_thread_dtor), the menu destructors'
   `GameDelete(void*)`, the net thread's execute types and tick message
   objects (`void*` elements of their pointer vectors). Measure 82.06 % ->
   82.27 % (10154 -> 10149 functions, 8332 -> 8350 clean, casts 2378 ->
   2316). Left: the `std::uintptr_t` overload of `GameOperatorDelete`
   still has 3 callers: net_session_small's SkipListUInt_DestroyNode (the
   node is a number into the middle of a Watcom skip-list node, and its
   folded `Member0` call takes it as a number) and connection_dialog's
   two unwind slots (`slot6c` / `slot78` hold either a block or a text
   pointer and their low byte is reused as the allocator byte: sweep 8);
   the other casts at delete calls: the list cell constructors called by
   address with a numeric argument list (`ConstructGuarded`), the map
   file's chunk cache walk (`header_ptr`, a Watcom node link), the
   deleting destructors by address (`DeletingDestructor(std::uintptr_t
   ...)`, 0x46db20's pointee type is unclear: CExecuteType has a vtable
   at +0 but Net_DeletePointee frees `*(this+0)`), the FTP thread's
   deleting destructor (`part` a number), WCIsvSListBase_ListDelete (the
   link a number), test stubs that record addresses (ai agents,
   drawer_lifetime, draw_thread_steps, net_player_setup). zlib's `state` /
   `blocks` / `codes` are still `void*` (only static_casts). Next picks of
   `infer2.py --fields`: CSoundData::primary (CDirectSoundBuffer*),
   DrawStateA::control, SurfaceDesc::surface, PngStruct::palette.
   Second pass (2026-12-20): `CSoundData::primary` is a
   `framework::CDirectSoundBuffer*` (the CPrimaryBuffer; CheckResult /
   DSGetVolume / the interface without casts; its virtual Release still
   goes through `SoundBufferVirtuals`, sweep 9). The UI image draws'
   `DrawState` lost its `void* control`: `ControlDrawState<Control>` (the
   control's class, a template over the five Draw members) with the body
   functions typed (`StaticImageBody(ControlDrawState<CStaticImage>&)`, ...),
   the static draws' hooks downcast their `CScreenElement* self` once, and
   EndStatic takes the element and `const RECT* b` (no round trip through a
   number). libpng's palettes are `PngColor*` (`PngStruct::palette`,
   `PngInfo::palette`, png.h's png_colorp), with png_get_PLTE (`PngColor**`),
   png_set_PLTE and png_do_expand_palette (`const PngColor*`) retyped;
   png_handle_PLTE fills `palette[i].red/green/blue`, bKGD reads the entry.
   zlib: `ZStream::state` is an `InflateState*`, `InflateState::blocks` an
   `InflateBlocks*`, `InflateBlocks::hufts` an `InflateHuft*`.
   `CLogicThread::timer` is a `framework::CTimer*`. PaintLib: the decoder's
   bitmap is a `CBmp*` (CPicDecoder, DecoderState, the MakeBmp /
   MakeBmpFromFile virtuals and CPicDecoder_MakeBmp); paintlib_decode's
   duplicate `Bitmap` struct is gone. Measure 82.27 % -> 82.35 % (10149
   functions, 8350 -> 8358 clean, casts 2316 -> 2308; most of the batch
   removes `static_cast`s from `void*`, which the measure doesn't count).
   Left, on purpose: `SurfaceDesc::surface` stays `void*` (DDSURFACEDESC's
   lpSurface: 8-bit users read bytes, 16-bit ones words; the casts infer2
   counts are the draws' pixel addresses kept as numbers, sweep 3/4);
   `InflateBlocks::codes` is a union (sub.left / trees.table / codes);
   `PngInfo::text` (png_set_text copies it as bytes with movsd, so typing it
   trades static_casts for reinterpret_casts); `GfxDword::image` (an image
   header or an image list); `CDrawer::primary_surface` and
   `CMouseSurface::target` (virtual-base surfaces, sweep 9); vtable words
   (`CWaitable::vtable`, `CBmp::vtable`, ..., sweep 9); HWND / HICON fields
   (no windows.h in the layout headers). 0x46db20 / Net_DeletePointee
   0x49d980 not settled: 0x49d980 is folded (the announce message, the tick
   message objects, the execute-to entries and the elements of
   `NetThread::execute_types` all reach it), and those elements free
   `*(this+0)`, so they are not the vtable'd `CExecuteType` of
   net_help_layout.h; what `execute_types` holds needs reading the inserts
   in the original first. Also left: paintlib_make_bmp's `DecoderState`
   duplicates `CPicDecoder` (merge it: the hook's self type changes).
   Third pass (2026-12-20): PaintLib's `DecoderState` merged into
   `CPicDecoder` (CPicDecoder_MakeBmp takes `CPicDecoder*` and a
   `CDataSource*`). What `execute_types` holds, read in build/s3.asm:
   its WCPtrSortedVector<CExecuteType> values hold the objects
   OnNetAnnounce 0x46cbd0 makes with 0x5dc820, a 12-byte {command block,
   sender, sequence} that is `CExecuteType` (its operator== / < compare
   +4 / +8) and has no vtable: 0x5dc820 is the CStatusMessage constructor,
   folded. 0x49d980 (nethelp.cpp, right before CExecuteType::operator==)
   is ~CExecuteType folded with ~CAcknowledgeType (both: operator delete
   of the block at +0), and 0x46db20 their folded scalar deleting
   destructor (CorrectExecuteTo's execute types, ~CNetThread's acknowledge
   vector +0x1b4). Typed: `net::OwnedBlock` (the block both own) is the
   base of `CExecuteType` {sender, sequence} and `CAcknowledgeType`
   {step} (net_help_layout.h); Net_DeletePointee_49d980 and
   ScalarDeletingDestructor_46db20 take it (no more `void*` /
   `std::uintptr_t`, no `CallAddress`); the step list of OnNetAnnounce is
   a `PointerVector<CExecuteType>` (was `lobby::StatusMessage`), the
   object made in the raw block by the folded constructor;
   OnLogicCurrentStep, ~CNetThread and CorrectExecuteTo read
   `CExecuteType*` elements, OnNetExecuteTo `CAcknowledgeType*` entries
   (its duplicate `ExecuteEntry` gone). Measure (with sweep 7's first
   pass): 82.35 % -> 82.41 % (10149 -> 10145 functions, 8358 -> 8361
   clean, casts 2308 -> 2303, untyped 272 -> 265). Left: the
   inventory name `Net::DeletePointee_49d980` (rename to
   `CExecuteType::~CExecuteType` with a note on the folding, also in
   tests and specs); `NetPendingPacket` is the `CAnnounceType` of the
   +0x198 vector (its ctor 0x49d820 and FreeData 0x49d870 sit with
   CAnnounceType's operators in nethelp.cpp: rename and merge with
   net_help_types.cpp's `AnnounceRecord`); OnNetExecuteTo's DropRequest
   still handles the request key and list as numbers; bundle_client's
   `RepeatRecord` duplicates CAcknowledgeType; paintlib_decode's
   `DataSource` duplicates `CDataSource` (the virtual MakeBmp still takes
   `void* source`). `tools/declare_callees.py` drops `NoOp_ret4` /
   `NoOp_ret8` (naked functions) from vtable_callees.h when regenerated:
   patch that file by hand until the tool knows them.
7. **Self cast to a class / container_of**: retype self, real bases with
   `inherit.py`. About +0.5 %.
   First pass (2026-12-20): win32_internet's `AsHandle` gone
   (CInternetHandle::Assign takes a `CInternetHandle* other`, the
   constructors of CInternetHandle / CFTPSession return their class, the
   test variants take `CInternetHandle*`); win32_structured_exception's
   `AsStructured` gone (DescribeStructured and the test variants take
   `CStructuredException*`, the test object is one). Left: the exception
   files' `AsException` / `AsFileNotFound` / `AsAssertment`
   (win32_describe's `CFileNotFound` is file-local and its constructor /
   Describe take `void*` in five files: move the struct to a header first;
   the virtual base `vbase` makes it sweep 9/10 work), directx_surface's
   `AsSurface` / `AsLandscape` (tests build objects in byte buffers),
   then `inherit.py` for real bases.
   Second pass (2026-12-20): `framework::CFileNotFound` (0x28 bytes, +0x18
   the name) moved to framework_layout.h; its constructor, Describe and
   destructor (and ScalarDeletingDestructor_612040) take and return
   `CFileNotFound*` in every declaration; the four throwers (win32_mapping,
   gfx_loader, sound_data, event_file_open) make it from operator new's
   block with `sizeof(CFileNotFound)`. The virtual base did not block it
   (`vbase` is the plain dword at +4). `AsException` / `AsFileNotFound` /
   `AsAssertment` gone from win32_describe / win32_errors / win32_exceptions
   (and the identity `AsException` of win32_exception_copies /
   event_queue_overflow): the tests keep the objects in a packed
   `GuardedObject {before[8]; object; after[8]}` instead of byte buffers,
   so the function tables need no `AnyFunction`; Win32_CException_Construct
   returns `CException*`, win32_exceptions' `GameCtor` (a reinterpret_cast
   of the constructor) gone, DirectX_CAppNotActiveException_GetDescription
   takes `CException*`. Pitfall seen by code_diff: in a `CFileNotFound*`,
   `self->Destroy()` is CException's generated method (~CException), not
   ~CObject: the destructor calls `self->CObject::Destroy()`.
   `NetPendingPacket` renamed to `CAnnounceType` (struct, functions,
   inventory rows with "Was", specs; announce_type_methods.h); its
   operator< / == and CAcknowledgeType's == take the class and read the
   packet (+0) fields by name (sender +4, sequence +5, ExecuteStep +6),
   net_help_types' `AnnounceRecord` / `Record()` gone.
   `Net_DeletePointee_49d980` renamed `CExecuteType_Destroy`
   (`CExecuteType::~CExecuteType`, folded with ~CAcknowledgeType).
   OnNetExecuteTo's DropRequest: the key is a `CRequestType*`, the list
   `requests_sorted` (PointerVector<CRequestType>), deletes through
   `DestructorOf` (no numbers, no Member1 cast). bundle_client's
   `RepeatRecord` / `OutgoingRecord` / `PacketAt` gone (the typed vectors'
   elements). paintlib_decode's `DataSource` gone: `CFileSource*`
   (CFileSource_Construct returns it), PicDecoderVirtuals::MakeBmp takes
   `CDataSource*`. tools/declare_callees.py now prefers a function's own
   registration over S3RE_FOLDED aliases (it had dropped NoOp_ret4 /
   NoOp_ret8 from vtable_callees.h). Measure 82.41 % -> 82.57 % (10145 ->
   10133 functions, 8361 -> 8367 clean, casts 2303 -> 2296, untyped 265 ->
   251). Left: `inherit.py` for real bases (not started); the
   `Virtuals` view casts of paintlib (FileSourceVirtuals, PicDecoderVirtuals:
   sweep 9); directx_surface's `AsSurface` / `AsLandscape`; inventory name
   `Net_ScalarDeletingDestructor_46db20` (CExecuteType's scalar deleting
   destructor, folded); CExecuteType_Destroy still lives in
   framework_helpers.cpp.
   Third pass (2026-12-21): `inherit.py`'s list was already applied (all
   its pairs are bases); new real bases found by hand: the computer
   player agents (ExpandEmpire, ComputerPlayer, MapWorker, Economy,
   Safety, CentrumCheck and the new `ai::AttackAgent`) derive from
   `BlackBoardAgent` (all 11 callers of AI::SetWord4 0x55ca60 are agent
   constructors, so `AiTaggedRecord` was BlackBoardAgent: gone, AI_SetWord4
   and the agent constructors take their class, `SafetyAgentDwords` gone);
   ai_site_queries' `SiteNote` was RequestNote; `CLandscapeSurface :
   COffscreenSurface` (RTTI base list), `CDrawer::surface_5f6cc` is a
   `CLandscapeSurface*`, CLandscapeSurface_Construct takes and returns it;
   directx_surface's `AsSurface` / `AsLandscape` gone (DDBlt / DDBltFast
   take a `CSurface* src` and call `ddraw::Surface::Blt` / `BltFast`; the
   tests use a packed `SurfaceScene` and `GuardedLandscape`);
   exception_classes' `StdError : Exception`. Inventory row 0x46db20
   renamed `CExecuteType::scalar_deleting_destructor`. Measure 82.57 % ->
   82.72 % (10133 -> 10131 functions, 8367 -> 8380 clean, casts 2296 ->
   2283, untyped 251 -> 243). Left: SurfaceCopy_* take `void* src, dst`
   (the copy functions' table; now a `static_cast<CSurface*>(src)` in
   SurfaceCopy_Blt / BltFast next to the one for dst); the msvc6 exception
   classes (`Exception` / `StdError` are file-local in exception_classes.cpp,
   exceptions.cpp reads the message by offset: move them to an msvc6 header
   and retype the ~15 functions' self); CExecuteType_Destroy still in
   framework_helpers.cpp (its test shares a table there); CDirectDraw's
   slot-3 call in CSurface::CheckResult (sweep 9).
   Fourth pass (2026-12-21): new `msvc6/exception.h` with the MSVC 6
   exception classes as their RTTI says (`Exception`; `BadCast`,
   `BadTypeid`, `NonRttiObject : BadTypeid`; `LogicError` with the
   message at +0xc; `LengthError`, `OutOfRange : LogicError`): the self
   and results of the 18 functions of exception_classes.cpp,
   exceptions.cpp, crt_rtti.cpp (BadTypeid_Construct) are those classes;
   exceptions.cpp's `Message` / `SetVtable` offset helpers gone, the
   throwers (std_xthrow, crt_rtti, _Xran / _Doraise) build typed locals
   instead of byte arrays; the tests keep the objects in typed structs
   (GuardedError, a union for the three classes of one case).
   `CExecuteType_Destroy` moved to net_help_types.cpp (its case left the
   framework helpers' table; the new "~CExecuteType" case there, its
   emulator spec moved to specs/net.py). Further self casts:
   Win32_CCDAudio_Init takes a `CCDAudio*` (its file-local copy
   `CCDAudioInit` gone, 5 casts); `CEventFile : CObject` and
   `CDirectDraw : CObject` (RTTI bases; CDirectDraw's empty
   CDirectDrawErrorHandler base left out), their constructors / destructors
   call `self->CObject::Construct()` / `Destroy()`. Measure 82.72 % ->
   83.02 % (10131 -> 10128 functions, 8380 -> 8408 clean, casts 2283 ->
   2271, untyped 243 -> 217). Not done: SurfaceCopy_* with `CSurface*`:
   in flip mode CDrawer's `draw_surface` is the back buffer of
   CFlipSurface::GetBackBuffer 0x5bf670, a 0x14-byte CSimpleSurface, and
   SelectFastest's landscape call passes it as dst, so `CSurface*` is not
   proven; first decide whether Lock / DDBlt / DDBltFast / CheckResult
   (which touch only +4..+0x10) are CSimpleSurface's, and type CDrawer's
   `void*` surfaces (back_surface goes through a vbtable: sweep 10).
   CTextSurface : CObject waits for its `void* const* vtable` field.
   Fifth pass (2026-12-21): the surface classes decided (re/structs.md
   "DirectX surfaces"): DDLock / Lock / DDBlt / DDBltFast / CheckResult
   are CSimpleSurface's (they read only +4..+0x10; the game calls them on
   GetBackBuffer's bare 0x14-byte CSimpleSurface; InitSurfaces
   dynamic_casts `draw_surface` from the CSimpleSurface type descriptor;
   the "CSurface::DDxxx" error texts are no class evidence: DDFlip of
   CFlipSurface says "CSurface::DDFlip"). Renamed DirectX_CSurface_* ->
   DirectX_CSimpleSurface_* (inventory rows with "Was", specs, hooks);
   `CSimpleSurface : CObject` with its own generated methods
   (simple_surface_methods.h); DDGetBltStatus / GetInterface /
   SetDirectDraw take `CSimpleSurface*`; ddraw::UnlockChecked /
   CheckedTwice take `CSimpleSurface*`. CDrawer: `draw_surface` is
   `CSimpleSurface*`, `primary_surface` `CPrimaryFlipSurfaceObject*`
   (DoFlip / InitSurfaces use `&primary_surface->flip`, no +4 casts);
   CFlipSurface::backBuffer and GetBackBuffer's result `CSimpleSurface*`;
   frame_drawer's UnlockDrawSurface is ddraw::UnlockChecked (no slot
   0x80 casts). SurfaceCopy_* (LockedCopy, Movs, Fpu, Mmx, Blt, BltFast,
   MeasureTime, SelectFastest) take `CSimpleSurface* src, dst`; their
   tests keep typed fake surfaces. drawer_surface_setup's VirtualBase
   returns `CSurface*` (the vbtable read keeps its one cast there).
   More CObject bases (RTTI): CWin32Handle, CWindowBase, CMessageQueue,
   CSimpleSurface (win32_classes' five casts gone), LobbyClient (its
   destructor uses the struct's fields; file-local `LobbyClientParts`
   gone), CGraphicsData (gfx_loader), CTextSurface (its `void* const*
   vtable` field was never read as a pointer: CObject's `uint32_t` word
   now, the two vtable stores and Construct / Destroy casts gone).
   Measure 83.02 % -> 83.14 % (10128 functions, 8408 -> 8420 clean,
   casts 2271 -> 2244, untyped 217). Left: `back_surface` (vbtable,
   sweep 10); FlipCallbackFn / flip_callback (a function number);
   CDirectDraw's slot-3 call in CheckResult (sweep 9); the other
   reinterpret_casts to CObject (ai_computer_player_init,
   game_data_ctor, world_object, protocol_lifetime: check RTTI first).
   Sixth pass (2026-12-21): the last "self cast to CObject" casts gone,
   each base from the RTTI list in re/classes.json and the constructor's
   first call to CObject's 0x610320 in build/s3.asm: `CGameData`
   (CGameDataFields : CObject; 0x4fc990 / 0x4fce80), `ai::ComputerPlayer`
   (0x550900), `lobby_protocol::LobbyProtocol` (Lobby::CLobbyProtocol,
   0x606e00). CObject moved to its own header `game/framework/object.h`
   (thread_layout.h includes it; class_methods.py's CObject entry points
   there) so that game/layout.h can derive CGameData from it without the
   thread classes. Pitfall seen again: CGameData, ComputerPlayer and
   LobbyProtocol have their own generated Construct / Destroy, so the
   base's call is `self->CObject::Construct()` / `CObject::Destroy()`
   (a plain `self->Construct()` in CGameData_Construct recursed; only the
   direct-release build's C4717 showed it). 4 sites, 6 casts. Machine
   code unchanged. Left in this family: none of the CObject ones.
8. **Documented exceptions** for what the original's memory forces
   (allocator byte 54 functions, return address 7, API boundaries ~25):
   needs the user's decision on how `idiomatic.py` counts a named,
   documented idiom (not hiding a cast: one function per idiom, listed
   in the reimplementation notes). About +0.8 %.
   First pass (2026-12-21): decided by the user 2026-12-19, now counted.
   `tools/idiomatic.py` has `EXCEPTION_HELPERS` (helper -> home file; a
   definition anywhere else fails the tool): a call of one is metric
   "exception", a function whose only findings are such calls is a
   "documented exception" (column `doc.exc`; row and history entries got
   it as their last element), not clean, so the ordinary C++ share keeps
   its meaning; `docs/progress.html` shows it next to the headline, as a
   column and as a yellow part of each area's bar; `cast_patterns.py`
   skips the exception items. First idiom: `msvc6::AllocatorByteFrom(
   leftover, LeftoverByte::Low|High)` (`msvc6/allocator_byte.h`, notes in
   `docs/reimplementation_notes.md` "Documented exceptions"): every
   `static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(p) [>> 24])`
   and `static_cast<std::uint8_t>(Word|Address|U(p) [>> 24])` that sets an
   allocator byte, plus the three return-address ones
   (`static_cast<const char*>(_AddressOfReturnAddress()) - k`, no cast
   left) and AI_AreaList_Construct_List's list allocator byte; the file
   helpers `Word`/`Address` that were left only for tests went under
   `S3RE_WITH_TESTS` (`unused_helpers.py`). Left in the allocator family
   (`cast_patterns.py --show allocator`, 11): the Watcom allocator
   *function* fields (waitable_bag, list_deleters, ui_dialog_setters,
   win32_app_destructors: a typed function-pointer field, not this
   idiom), the allocator *pointers* made from numbers (ftp_thread_construct,
   game_launch_team_cell, menu_dialog_destructors_large: type the
   parameter as `const std::uint8_t*`), lobby_message_readers' element
   address. Next idioms: the return-address / stack slot numbers
   (`reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress())`: 
   directx_devices, game_config_cd, win32_registry,
   lobby_client_construct, lobby_message_fields x3, lobby_message_readers
   x2, lobby_player_records, msvc6/thunks: an intrinsic, so the helper
   must be a macro or the sites keep a `const char*`), "AL over a leftover
   pointer in EAX" results (`(Word(p) & 0xffffff00) | al`:
   main_menu_campaign_buttons, main_menu_network_buttons, ui_gdi_members,
   lobby_session, lobby_session_logout, draw_thread_steps, msvc6/string,
   ai_state, win32_registry, console_thread_small, drawer_surface_setup,
   lobby_memory_block), then the API boundaries.
   Measure 83.60 % -> 83.67 % ordinary C++ (10125 -> 10117 functions:
   8 file helpers went under tests; clean 8465 unchanged), documented
   exceptions 0 -> 58 (0.57 %, 78 exception items: 77 calls and the
   helper's own cast), casts 2172 -> 2086. Machine code: 2 functions
   changed, CStaticText_Draw (its `allocator` dword now holds only the
   byte; ThrowVerify uses only the low byte) and CTextSurface_DrawText
   (instruction order only).
   Second pass (2026-12-21): the allocator pointers made from numbers
   are real types (ftp_thread_construct: AssignPiece/SetStatusText/
   SplitUrl take the allocator byte by value, the callers give the low
   byte of the argument they named; game_launch_team_cell: ShowText takes
   the row's low byte; menu_dialog_destructors_large: the `self()` number
   round trips are gone). The Watcom allocator function fields are typed
   function pointers (`PtrSList::deallocator`, list_deleters'
   `ValListObject::deallocate`, ui_dialog_setters' `BoolList::allocate`;
   waitable_bag calls `IsvSList::allocator` and casts its `void*`). The
   return-address numbers that give an allocator byte use
   `AllocatorByteFrom(static_cast<const char*>(_AddressOfReturnAddress())
   - k)` (directx_devices, game_config_cd, win32_registry,
   lobby_client_construct, lobby_message_fields, lobby_message_readers:
   the slot is passed as `const char*`), no new helper. New idioms:
   `msvc6::ByteOverLeftover(leftover, low)` (`msvc6/leftover_register.h`,
   13 uses in 12 files) and the Win32 API helpers of
   `game/framework/win32_api_idioms.h` (`ProcedureAs<Fn>` 5 uses,
   `AllocatedBufferArgument` 1, `WindowLongOf`/`WindowLongObject<T>` 1
   each); idiomatic.py's call pattern now accepts template arguments and
   any namespace prefix. Left: lobby_player_records' by-value argument
   slot (`reinterpret_cast<SocketAddress*>(returnSlot + k)`: would be a
   third idiom, "a by-value argument used in its caller's slot"),
   msvc6/thunks' stack-pointer difference (test harness),
   lobby_message_readers' element address (pointer arithmetic in a vector
   of mixed records), the other API boundaries (COM `void**` out
   parameters, message `LPARAM`s, `HANDLE`s as numbers).
   Measure 83.67 % -> 83.71 % ordinary C++ (10117 -> 10122 functions:
   the 5 helpers; clean 8465 -> 8473), documented exceptions 58 -> 84
   (0.83 %, 111 helper calls), casts 2086 -> 2040. Machine code: 9
   functions really changed (the FTP constructors and their helpers
   SetStatusText/SplitUrl, CGameLaunchDialog_OnTeamCell/ShowText: the
   allocator bytes now by value; CConsoleThread_EnterGame, BuildSurfaces,
   Lobby_MemoryBlock_Equal: the same word built in other registers),
   2 only renamed table symbols.
   Third pass (2026-12-21): the API boundaries. Real types where they
   remove the cast: `CDirectDraw::DDCreateSurface(desc, ddraw::Surface**)`,
   `ddraw::Surface::GetDC(ddraw::DeviceContext*)` and the hooked
   `CSurface::DDGetDC(ddraw::DeviceContext*)` (DeviceContext = the SDK's
   `HDC__*`, forward-declared in class_types.h and direct_draw.h; the
   DC locals of credits_view, drawer_init_surfaces, ui_gdi_members are
   typed), the security argument of CEvent/CSemaphore/CMutex/CTimer::Create
   and CTimer's CreateWaitableTimer field is `_SECURITY_ATTRIBUTES*`
   (class_methods.py TYPES got DeviceContext and _SECURITY_ATTRIBUTES),
   resource ids through the SDK's `MAKEINTRESOURCEA` (main_window_display,
   win32_windows). New idioms in win32_api_idioms.h:
   `UntypedOutArgument(&typed)` (CoCreateInstance, CreateDIBSection's
   bits) and `MessagePointer<T>(lParam)` (main_window's 0x803,
   win32_cdaudio_proc's WM_CREATE). Left: GDI handles kept as numbers in
   fields and tables (Dialog_Font and its callers' SelectObject, pens,
   bitmaps, the cursor field and cache; ordinary typing, not an idiom),
   win32_cdaudio_proc's number-typed window procedure, msvc6/host_crt_*'s
   CRT handles, the tooling's COM calls (not counted), lobby_player_records'
   by-value argument slot (unchanged).
   Measure 83.71 % -> 83.76 % ordinary C++ (10122 -> 10124 functions: the
   2 helpers; clean 8473 -> 8480), documented exceptions 84 -> 88 (0.87 %), casts
   2040 -> 2024; "Win32 / COM / CRT API argument" items 40 -> 32. Machine
   code: 0 functions changed (code_diff), select_checks: none.
9. **View casts and vtable words -> real virtual classes**: 57
   functions, structural, class by class with the class tables
   (`classes.json`), the actual end goal of stage 4.
   First pass (2026-12-21), the pattern for now: **every virtual call
   goes through the class's own interface**: the `...Virtuals` struct
   (game/framework/virtuals.h, watcom/isv_slist.h, ...) lists every slot
   in order (check the slots in re/classes.json / msvc6/vtable_tables.cpp),
   the class's struct has the one `Virtual()` view, and the object at the
   call site is typed as its class (field, parameter, local), so the call
   is `obj->Virtual().Method()`: no per-site cast to a `...Virtuals`, no
   slot number, no hand-written member function type. Done:
   CSimpleSurface::CheckResult calls `owner->Virtual().
   RestoreLostSurfaces()` (CDirectDraw slot 3; `kOwnerRestoreSurfaces`
   gone); CDirectSound and CDirectSoundBuffer got their `Virtual()` view
   (DirectSoundVirtuals / SoundBufferVirtuals) and the 7 per-site casts
   in directx_sound.cpp, directx_sound_effect.cpp, sound_data.cpp are
   gone; WCIsvSListBase::ClearAndDestroy and DestroyWaitableBag call
   `Virtual().DestroyLink(link)` (ListVirtuals slot 1) instead of a
   slot-1 read of the vtable word; DirkPlayer's ReadInto calls
   `net_player->Virtual().GetPlayerData(...)` (CPlayer slot 2, the
   field was already `CPlayer*`). Measure (with sweep 7's sixth pass)
   83.14 % -> 83.27 % (10128 functions, 8420 -> 8434 clean, casts 2244
   -> 2224, untyped 217). **Why not yet real virtual classes** (methods
   declared `virtual` in the class itself, no view): our constructors
   store the original's vtable (`self->vtable = vtables::kX`), and a
   polymorphic C++ class has no nameable vptr; a polymorphic class
   derived from a non-polymorphic CObject would also put its vptr at +0
   and move CObject to +4 (MSVC), so CObject and all its derived classes
   would have to change at once. That needs a decision first: either
   our constructors become real C++ constructors (the compiler's vtables
   with the same slot order; in the injected build the original code
   would then call through our vtables, whose RTTI locator at [-1] must
   satisfy the original's dynamic_cast), or one documented "store the
   vtable" idiom (sweep 8 style). Left for the view pattern: the per-site
   casts listed by `cast_patterns.py --show "view cast"` whose object is
   still a number or `void*` (g_directSound is `void*`: typing the global
   touches the host's game_variables and the tests' fakes; the menu net
   thread's player vectors hold numbers; paintlib's decoders; UdpSession
   on lobby clients; the screen element helpers), and the slot calls of
   `--show "vtable word"` (menu_net_thread_*, lobby_message_handler's
   handler table, win32_app_destructors' DestroyLink with its EDI value).
   Second pass (2026-12-21), same pattern, slots checked in
   re/classes.json: PaintLib's CBmp / CPicDecoder / CFileSource got their
   `Virtual()` (BmpVirtuals slot 2 is GetMemUsed, was Unknown2; the
   decoder's vtable word is a number like the others), so VirtualOf, the
   kSlot* constants and the 6 per-site casts in paintlib*.cpp are gone;
   Lobby::CUDPSession has `Virtual()` (UdpSessionVirtuals: Wait, deleting
   destructor; CLobbySession's UDP part 0x65d0c4 has the same two), the 3
   session casts and NewSession's `void*` are gone; `g_directSound` is a
   `framework::CDirectSound*` (globals.h, globals.csv, game_variables),
   the test fake FakeGameObject is a CDirectSound; CGraphicsData and
   CSoundData `mappings[]` are `CFileMapping*` (Close / DeletingDestructor
   through CWin32Handle's view; the gfx constructor calls
   CFileMapping::Construct instead of a CallAt); the menu net thread's
   three player-vector clears use `ValueVector<CPlayer*>` and
   `Virtual().DeletingDestructor(1)`; CScreenGroup's FindChild takes the
   element pointer (PushModal / RemoveChild without their number
   copies), CStaticText's Invalidate, CDrawThread's OnStart and
   StopThreads' dangling-thread loop (a CGameThread*) call through the
   class views. Measure 83.27 % -> 83.53 % (10127 functions, 8434 -> 8459
   clean, casts 2224 -> 2184). Left: CMapSelectDialog::map2654 (a
   CMapFile*, but GetSelectedMap's out parameter, its caller and tests
   change with it), the `DeleteOwned` template's cast (dialog_destruction.h,
   typed per owned class), the vbtable ones (ftp_thread_layout Stop/Delete,
   lobby_session_lifetime: sweep 10), lobby_message_handler's handler
   table, menu_shared's SetVtable helpers, credits_layout's `const void*`
   vtables.
   Third pass (2026-12-21): `CMapSelectDialog::map2654` is a `CMapFile*`
   (SetCurrentMap stores it, Cancel hands it back), GetSelectedMap's out
   parameter is `CMapFile**` (game_setup_choose_map passes
   `&self->map_file`, the tests' function type is the hook's decltype);
   `DeleteOwned` calls `object->Virtual().DeletingDestructor(1)` (no
   OwnedVirtuals: CStaticText's ElementVirtuals, and Dirk::CMapFile got a
   `Virtual()` on DestructorVirtuals, its vtable 0x658770 has the one
   slot 0x4a5b20); MessageHandlerVirtuals lists slots 7..40 (OnMessageNN
   by message id, checked against classes.json vtable 0x65d108) and
   CLMMessageHandler::Dispatch is a switch over the ids calling
   `self->OnMessageNN(key, message)` like the original's jump table
   0x5eeed4 (kHandlerSlots and the slot-number call gone; its machine
   code changed: a jump table of 35 virtual calls); menu_shared's
   SetVtable helper is gone (`v->vtable = ...`, the step vector's length
   and grow through VectorBase's fields); credits' Scroller::vtable is a
   `std::uint32_t` like CObject's; the `VectorAt(std::uintptr_t)` overload
   is gone (its two users call through the typed vector; the template
   asserts that it gets a Watcom vector struct). Measure 83.53 % ->
   83.60 % (10127 -> 10125 functions, 8459 -> 8465 clean, casts 2184 ->
   2172, table 8 -> 7, untyped 217 -> 216). Left: the vbtable ones (sweep
   10), the `--show "view cast"` sites whose object is still a number.
   Design and pilot (2026-12-21, batch vc1): `docs/history/virtual_classes_plan.md`
   (real classes with `S3RE_ORIGINAL_VTABLE` in the injected build;
   PaintLib's CDataSource / CFileSource converted). Next per its
   "Migration order".
10. **vbtable reads -> real virtual bases**: 22 functions; after 9.

## Ceiling

- Sweeps 1-7 (mechanical, low risk): about +6 %, to ~87 %.
- With 8 (exceptions): ~88 %.
- With 9-10 and the file-by-file long tail ("pointer kept in a number",
  "parameter/local as another type", "pointer arithmetic", ~400
  functions): 96-98 %. What stays is what the original's memory
  dictates (leftover register bytes, stack slots, MSVC 6 object layout
  that game data depends on), unless those become exceptions.
