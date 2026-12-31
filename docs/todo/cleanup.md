# To-do: clean-up

What is left of steps 6 to 8 of `docs/cleanup_plan.md`, by place (2026-12-29).

- **Raw storage** (`git grep "ObjectBytes<"`): lobby messages (`net/protocol_player_state.cpp`, `net/protocol_layout.h`), sound effect buffers
  (`framework/directx_sound_effect.cpp`), `g_cdAudioWindows`, the skip lists' nodes.
- **Vector elements** (`watcom/vector_elements.cpp`, `vector_callbacks.cpp`): plain copy, destructor and comparison of each class, as done for
  `DirectDrawDevice`.
- **Copies of vector functions per type:** `watcom/lobby_record_vectors.cpp`, `lobby_pair_vectors.cpp`, `lobby_vector_members.cpp`,
  `running_session_vector.cpp`, `vectors_sessions.cpp`, `vector_copies.cpp`, `protocol_vectors.cpp`. `watcom/value_vector.h` does it all.
- **Strings by hand:** `git grep "Tidy(\|EraseAndFree\|MakeEmpty\|FromSubstr("`; functions that return a text through a parameter.
- **Credits** (`ui/credits_*.cpp`): text pieces and styles as classes.
- **Start-up objects** (`framework/global_objects.cpp`): real global objects.
- **Comments:** heads of files that tell of allocator bytes, EH states, `__finally`, traps and stack slots.
- **Documents:** what still describes the deleted builds and tests in `docs/tools/` (step 13).
- **What the 32-bit build left:** `static_assert(sizeof(void*) != 4 || ...)` (1,795 of them, always true) and a few choices by pointer size.
- **clang-tidy:** the full run of 2026-12-31 has 1,004 findings, none alarming (`use-nullptr`, repeated declarations, unused usings, `= default`, `override`).
- **Structured exceptions** (`framework/win32_structured_exception.cpp`): nothing throws them any more.
