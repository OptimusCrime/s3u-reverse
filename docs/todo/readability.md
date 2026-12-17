# Readability and code style

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

## Readability pass (docs/coding_style.md)
- **Readability leftovers (session 51):** the large test sections of the
  AI/UI/framework files got no deeper pass (implementation code is done);
  `Menus::CDrawThread::OnMessage10` 0x4941c0 keeps its name (it serves
  vtable slots 12 and 20; find a name that fits both).
- **Unnamed objects and terrain (session 51):** the map generator's
  decoration objects 0x01..0x43 (world_create.cpp's tables stay data until
  then) and terrain class 0x90 (`kTerrainClass90`) have no names yet, nor
  the terrain values of the land spells' chains (0x14, 0x17, 0x23, 0x41,
  0x51, 0x81, 0x91; spells_land.cpp). Job 369 `BeekeeperEndRound` has no
  setter in S3.EXE (medium confidence).
- **Typed fields:** `Settler::job` is a `SettlerJob` since session 51.
  Left: `Settler::art`, `Building::art`, `Pile::good` and the race fields:
  once every user is converted, give the field its enum type in
  `layout.h` and drop its accessor from `game/typed_fields.h`.
- **Map effect record fields** (layout.h `MapEffect`): +0x34 (`unk34`,
  -1 by default) and +0x38 (`unk38`, 0xff by default) are still unnamed;
  MakeDrawRecord 0x544100 passes them as the 9th and 7th values of the
  draw record (LogicRecord24 0x5437e0, a plain `values[9]` in
  map_effect_queries.cpp). Name them from the draw thread's reader of that
  record.
## Typed access leftovers
- **Class layouts left after struct pass S2 (session 45).** The object
  `RawAt`s are gone (two test-only ones in string_members.cpp are marked
  `raw-ok`). Left, by value:
  - `DrawTarget` (graphics_helpers.cpp; Render_PutPixel16 / Entry204:
    pitch +0x90, pixel buffer +0xa4, table +0x204; Volker\DrawBuilding.cpp):
    class not identified (not CLandscapeSurface, which is 0xa8 bytes).
  - `CLogicThread` (logic_thread_layout.h): mirror its RTTI bases
    (DirectX::CGameThread -> Win32::CThread) once their sizes are known;
    tooling/fast.cpp still uses raw offsets +0x3bc (timer) and +0x3dc
    (wait set) - original-mode tooling, so bump
    `S3RE_ORIGINAL_TOOLING_VERSION` if it changes.
  - Per-file partial structs of not yet identified classes:
    framework_helpers.cpp (OwningPointer, DwordPair, CreditsTextStyle,
    LobbyRecord5ebfb0, NetHelpRecord), framework_small.cpp (IsvList,
    IntVector: move to watcom/ headers as WCIsvSList / WCValVector
    layouts), id_allocators.cpp (IdTable), folded_getters.cpp, and the
    single-string classes of string_members.cpp (named after their
    functions; identify the classes, mostly lobby code).
  - Constructors of CScreenGroup (~0x416ca0) and CControl (~0x418000) are
    known now; their remaining unk fields can be named from them.
- `MessageQueue` (logic_thread_layout.h) is opaque; map its ring-buffer
  fields when the net/bounce thread code is reimplemented.

- **Leftover results of virtual functions** (2026-12-16; the AI agents' Run
  slot is done): about 330 virtual functions still return a value that possibly nobody reads. A whole slot
  must change at once (every class's version, the interface struct and all
  callers through the table), so check the slot's callers first.
- Four in-process tests fail in the Release build only (Debug passes; seen
  2026-12-17, not caused by stage 4): `HostEh_MatchOriginal` (29 event
  comparisons of `__CxxFrameHandler`, same number of events) and
  `LobbyPlayerRecords_MatchOriginal` (EAX of one function) and
  `LobbyGroup_MatchOriginal` (case 29: the EAX that Clear 0x5dadf0 passes on
  from operator delete, 0 in the original, 0x1ef in ours) and
  `LobbyRecordVectors_MatchOriginal` (Record12InsertAt case 106, byte 272
  of the buffer). Find out
  whether the tests or our functions depend on the optimizer; the
  direct build is a Release build.
