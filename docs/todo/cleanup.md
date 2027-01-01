# To-do: clean-up

What is left of steps 6 to 8 of `docs/cleanup_plan.md`, by place (2026-12-29).

- **Protocol functions without unit tests** (`net/protocol_*.cpp`): acknowledgements, taking messages in sequence.
- **Comments that name Watcom's containers:** `git grep "WC\(Val\|Ptr\|Isv\|Skip\|Queue\|Stack\)" src`.
- **Start-up objects** (`framework/global_objects.cpp`): `g_config` and `g_gameSettings` (their constructors read texts of the game's data and
  seed `Rand`, hundreds of uses), `g_gameFolder`, and the seven texts that `net/ftp_thread_main.cpp` and `net/menu_net_thread_create.cpp` use.
- **Freed by hand** (`python tools/cleanup.py --list ownership`): 12 places are left, each for a reason (2027-01-01):
  - destructors that can throw (a thread that still runs after the wait): the lobby session and its helper thread, `CFTPThread::Delete`,
    the bags of waited-for objects; the application's threads, where one is left alive on purpose;
  - lists whose objects sometimes belong to somebody else: the net session's `playerIndex`, `MenuSharedData::players`;
  - `delete this` in `host/display.cpp`, `sound_mixer.cpp`: counted references behind DirectX' interfaces.
- **Functions nobody calls:** run on 2027-01-01, what was found is gone. `tools/unused_functions.py` skips every function whose result or
  parameter is a `std::` type (it takes them for the standard library's).
- **Comments:** heads of files that tell of allocator bytes, EH states, `__finally`, traps and stack slots.
- **Documents:** what still describes the deleted builds and tests in `docs/tools/` (step 13).
- **clang-tidy:** the full run of 2027-01-01 had 696 findings; fixed but for about 40 places that are meant so and what the Watcom containers hold.
