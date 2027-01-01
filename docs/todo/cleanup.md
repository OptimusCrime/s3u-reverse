# To-do: clean-up

What is left of steps 6 to 8 of `docs/cleanup_plan.md`, by place (2026-12-29).

- **Raw storage** (`git grep "ObjectBytes<"`): the skip lists' nodes.
- **New objects over old ones:** `SocketAddress::Copy` and the constructors of `GroupRecord` build one over an existing one, whose long text would leak: assignments instead.
- **Lists** (`watcom/value_slist.h`, `isv_slist.*`, `list_iterators.cpp`, `lobby_containers.cpp`; about 25 files use them): `WCPtrSList`
  (surfaces, palettes, threads, waits), `WCStack` (`saved_captured`, `saved_focus`, `saved_added` of `CScreenGroup`), `WCQueue` (console
  messages, the lobby's status messages). To `std::deque`, `std::vector` or `std::list`; first a test of the visible behaviour with the old
  ones, as for the vectors (`src/s3re/containers/vector.h`, `src/tests/container_tests.cpp`).
- **Dictionaries** (`WCValSkipListDict`, about 14 kinds): a small class over `std::map`. They are in the order of their keys; inserting a key
  that is there fails; looking up a missing one through `ValueOf` inserts it. Every successful insertion and every node of a copied dictionary
  draws a level from `msvc6::Rand` (`g_skipListRandomBits`), a failed insertion draws nothing: keep these draws. A copied
  `PlayerIndex` clones its protocol with its dictionaries, so the number of copies matters too.
- **Protocol functions without unit tests** (`net/protocol_*.cpp`): acknowledgements, taking messages in sequence.
- **Comments that name Watcom's vectors:** `git grep "WCVal\(Ordered\|Sorted\)Vector\|WCPtr"`.
- **Start-up objects** (`framework/global_objects.cpp`): `g_config` and `g_gameSettings` (their constructors read texts of the game's data and
  seed `Rand`, hundreds of uses), `g_gameFolder`, and the seven texts that `net/ftp_thread_main.cpp` and `net/menu_net_thread_create.cpp` use.
- **Freed by hand** (`python tools/cleanup.py --list ownership`), besides the network code:
  - what the Watcom lists hold: surfaces and palettes of the drawer, the application's threads, the bags of waited-for objects;
  - what the dictionaries hold: a map file's chunks, the sound effects, a list view's cells;
  - `CMemoryBlock` (used by `net/lobby_memory_block.cpp`) and the connection of `CConnectionShortcut`;
  - exceptions are thrown by pointer and owned where they are caught: throwing them by value is one change over all areas;
  - `delete this` in `host/display.cpp`, `sound_mixer.cpp`, `direct_play.cpp`: counted references behind DirectX' interfaces, meant so.
- **Stubs:** `NoOp` (`ai/ai_constant_slots.cpp`, `watcom/error_hook.h`), one-line helpers, `isv_slist_methods.h`; `tools/build_clang.py --check unused` on the newest state.
- **Comments:** heads of files that tell of allocator bytes, EH states, `__finally`, traps and stack slots.
- **Documents:** what still describes the deleted builds and tests in `docs/tools/` (step 13).
- **clang-tidy:** the full run of 2027-01-01 had 696 findings; fixed but for about 40 places that are meant so and what the Watcom containers hold.
