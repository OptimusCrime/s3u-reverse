# To-do: clean-up

What is left of steps 6 to 8 of `docs/cleanup_plan.md`, by place (2026-12-29).

- **Raw storage** (`git grep "ObjectBytes<"`): lobby messages (`net/protocol_player_state.cpp`, `net/protocol_layout.h`), sound effect buffers
  (`framework/directx_sound_effect.cpp`), `g_cdAudioWindows`, the skip lists' nodes.
- **Vector elements** (`watcom/vector_elements.cpp`, `vector_callbacks.cpp`): plain copy, destructor and comparison of each class, as done for
  `DirectDrawDevice`; then `msvc6/deleting_destructors.cpp` and `deleting_destructor_callees.h` go.
- **Copies of vector functions per type:** `watcom/lobby_record_vectors.cpp`, `lobby_pair_vectors.cpp`, `lobby_vector_members.cpp`,
  `running_session_vector.cpp`, `vectors_sessions.cpp`, `vector_copies.cpp`, `protocol_vectors.cpp`. `watcom/value_vector.h` does it all.
- **Strings by hand:** `git grep "Tidy(\|EraseAndFree\|MakeEmpty\|FromSubstr("`; functions that return a text through a parameter.
- **Credits** (`ui/credits_*.cpp`): text pieces and styles as classes.
- **Start-up objects** (`framework/global_objects.cpp`): real global objects.
- **The C runtime** (`msvc6/host_crt_*`, `crt_*`): the standard library where nothing depends on 1998's behaviour.
- **Comments:** heads of files that tell of allocator bytes, EH states, `__finally`, traps and stack slots; "Our replacements called here." over nothing.
- **Documents:** `docs/reimplementation_notes.md` (casts, exception records, the test rules), `docs/history/virtual_classes_plan.md`,
  `docs/history/standalone_plan.md` and most of `docs/tools/` describe the 32-bit build: into the archive (step 13).
