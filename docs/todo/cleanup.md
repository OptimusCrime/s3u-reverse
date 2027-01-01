# To-do: clean-up

What is left of steps 6 to 8 of `docs/cleanup_plan.md`, by place (2026-12-29).

- **Raw storage** (`git grep "ObjectBytes<"`): the skip lists' nodes.
- **New objects over old ones:** `SocketAddress::Copy` and the constructors of `GroupRecord` build one over an existing one, whose long text would leak: assignments instead.
- **Protocol functions without unit tests** (`net/protocol_*.cpp`): acknowledgements, taking messages in sequence.
- **Comments that name Watcom's containers:** `git grep "WC\(Val\|Ptr\|Isv\|Skip\|Queue\|Stack\)" src`.
- **Start-up objects** (`framework/global_objects.cpp`): `g_config` and `g_gameSettings` are left, whose constructors read the game's data.
- **Freed by hand** (`python tools/cleanup.py --list ownership`): `object60` and the threads of `CConsoleThread`, `GameSettings::map_file`, the dictionary of the sound effects,
  exceptions thrown by pointer, `net_thread_destroy`, `directx_netsession_game`, `game_config_*`, `directx_surface`, `map_file_io`.
- **Stubs:** one-line helpers; `tools/build_clang.py --check unused` on the newest state.
- **Comments:** heads of files that tell of allocator bytes, EH states, `__finally`, traps and stack slots.
- **Documents:** what still describes the deleted builds and tests in `docs/tools/` (step 13).
- **clang-tidy:** the full run of 2026-12-31 has 1,004 findings, none alarming (`use-nullptr`, repeated declarations, unused usings, `= default`, `override`).
- **Structured exceptions** (`framework/win32_structured_exception.cpp`): nothing throws them any more.
