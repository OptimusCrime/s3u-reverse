# To-do: clean-up

What is left of steps 6 to 8 of `docs/cleanup_plan.md`, by place (2026-12-29).

- **Protocol functions without unit tests** (`net/protocol_*.cpp`): acknowledgements, taking messages in sequence.
- **Comments that name Watcom's containers:** `git grep "WC\(Val\|Ptr\|Isv\|Skip\|Queue\|Stack\)" src`.
- **Start-up objects** (`framework/global_objects.cpp`): `g_config` and `g_gameSettings` (their constructors read texts of the game's data and
  seed `Rand`, hundreds of uses), `g_gameFolder`, and the seven texts that `net/ftp_thread_main.cpp` and `net/menu_net_thread_create.cpp` use.
- **Freed by hand** (`python tools/cleanup.py --list ownership`), besides the network code:
  - what the lists hold: surfaces and palettes of the drawer, the application's threads, the bags of waited-for objects;
  - what the dictionaries hold: a map file's chunks, the sound effects, a list view's cells;
  - `CMemoryBlock` (used by `net/lobby_memory_block.cpp`) and the connection of `CConnectionShortcut`;
  - exceptions are thrown by pointer and owned where they are caught: throwing them by value is one change over all areas;
  - `delete this` in `host/display.cpp`, `sound_mixer.cpp`, `direct_play.cpp`: counted references behind DirectX' interfaces, meant so.
- **Stubs:** one-line helpers; `tools/build_clang.py --check unused` on the newest state.
- **Comments:** heads of files that tell of allocator bytes, EH states, `__finally`, traps and stack slots.
- **Documents:** what still describes the deleted builds and tests in `docs/tools/` (step 13).
- **clang-tidy:** the full run of 2027-01-01 had 696 findings; fixed but for about 40 places that are meant so and what the Watcom containers hold.
