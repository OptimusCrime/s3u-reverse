# Readability and code style

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

## Readability pass (docs/coding_style.md)
- **Readability leftovers (session 51):** the large test sections of the
  AI/UI/framework files got no deeper pass (implementation code is done).
- **Unnamed objects and terrain:** objects 0x0d..0x14 (the map generator
  puts them on grass; the map editor has no tool for them), terrain 0x11,
  0x21, 0x22, 0x70, 0x71 and the grass variants 0x12, 0x13, 0x18. Job 369
  `BeekeeperEndRound` has no setter in S3.EXE (medium confidence).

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

- **Leftover results of virtual functions** (2026-12-16; done: the AI agents' Run
  slot, the game threads' Step and OnActivate; next: their Draw, slot 13): about 330 virtual functions still return a value that possibly nobody reads. A whole slot
  must change at once (every class's version, the interface struct and all
  callers through the table), so check the slot's callers first.
- **Zeroed stack in the other tests:** about 20 test files still call
  `test::ZeroStackBelow()` and work the arguments out afterwards
  (`ScenePtr`, `SceneAt`), which writes over part of the zeroed stack. They
  pass, but an allocator byte they compare can then be a leftover: use
  `test::CallOnZeroedStack` when a file is touched.
