# To-do: clean-up

What is left of steps 6 to 8 of `docs/cleanup_plan.md`, by place (2026-12-29).

- **Raw storage** (`git grep "ObjectBytes<"`): lobby messages (`net/protocol_player_state.cpp`, `net/protocol_layout.h`), sound effect buffers
  (`framework/directx_sound_effect.cpp`), `g_cdAudioWindows`, the skip lists' nodes.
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
- **Strings by hand:** `git grep "Tidy(\|EraseAndFree\|MakeEmpty\|FromSubstr("`; functions that return a text through a parameter.
- **Credits** (`ui/credits_*.cpp`): text pieces and styles as classes.
- **Start-up objects** (`framework/global_objects.cpp`): real global objects.
- **Comments:** heads of files that tell of allocator bytes, EH states, `__finally`, traps and stack slots.
- **Documents:** what still describes the deleted builds and tests in `docs/tools/` (step 13).
- **What the 32-bit build left:** `static_assert(sizeof(void*) != 4 || ...)` (1,795 of them, always true) and a few choices by pointer size.
- **clang-tidy:** the full run of 2026-12-31 has 1,004 findings, none alarming (`use-nullptr`, repeated declarations, unused usings, `= default`, `override`).
- **Structured exceptions** (`framework/win32_structured_exception.cpp`): nothing throws them any more.
