# To-do: clean-up

What is left of steps 6 to 8 of `docs/cleanup_plan.md`, by place (2027-01-01).

- **Freed by hand** (`python tools/cleanup.py --list ownership`): 12 places are left, each for a reason (2027-01-01):
  - destructors that can throw (a thread that still runs after the wait): the lobby session and its helper thread, `CFTPThread::Delete`,
    the application's threads, where one is left alive on purpose;
  - lists whose objects sometimes belong to somebody else: the net session's `playerIndex`, `MenuSharedData::players`;
  - `delete this` in `host/display.cpp`, `sound_mixer.cpp`: counted references behind DirectX' interfaces.
- **Functions nobody calls:** run on 2027-01-01, what was found is gone but for what only tests use: `LobbySession(Offline)`
  and `LastTextWasTooLong`.
- **Casts** (`python tools/cleanup.py --list casts`): 40 are left, where memory is read as something else on purpose. **Fields without a
  name:** 52. Their meaning is unknown, and their place counts (the AI's settings, the files' and savegames' records, network messages), or
  they belong to `game/net/`; `CThread::unk1c` and `unk20` (always 0, nobody reads them) can go with the two arguments of the threads'
  constructors, which `game/net/` calls too.
- **clang-tidy:** seven findings are left on 2027-01-01, in `src/s3re/game/net/` and `directx_netsession_game.cpp`: four unused `using`; a text made only for the exception it may throw (`lobby_patch_infos.cpp`); `operator=` of `socket_address.h` and `protocol_player_index_copy.cpp`.

## Modern C++ (the user, 2027-01-02: "our goal is to have the code be modern C++", the game behaving identically)

Counted on `main` at 6434a3e04 (`src`, comments included). In this order, since the later steps touch the same lines; one kind of change per
commit, the checks after each (`docs/coding_style.md`):

1. **Numbers:** `std::uint32_t` (17,028) is `int` where it is only a number. Branches `cleanup/int-sim` (simulation) and `cleanup/int-ui` (menus, graphics,
   framework, sound, files, tooling); then `game/net`, `host` and `portable`, after `feature/tls` is merged. With it narrower types
   (`std::uint16_t` 1,911, `std::uint8_t` 3,432) where they are locals or parameters and nothing wraps, `long` and `unsigned long` (tooling), `0xffffffff` as "none".
2. **Functions with a `self` pointer** (some 380 parameters; most in `game/ui`, `game/logic`, `game/graphics`) are methods of their class; free helpers take a reference.
3. **Kinds:** plain `enum` and groups of constants that are a category are `enum class`; 0/1 in a number is `bool`.
4. **Memory:** `memset`/`memcpy` of objects (71, 201) are initializers, assignments, `std::ranges::copy`; a pointer and a count are `std::span`. Network
   packets and files keep `memcpy` where bytes are really meant.
5. **Texts:** `char*` parameters (860) are `std::string_view` or `std::string`, where the callee does not need the closing 0.
6. **Handles:** `void*` (1,232) in `s3re/system`, `portable/system` and `framework`: types of our own per kind of handle; `std::uintptr_t` with a message's
   parameters likewise. `new` in 1998's pattern (make, start, forget): owners.
7. **clang-tidy:** more of `modernize-*` and `readability-*` switched on, each with its findings worked off.

What stays: fixed widths in records (world, files, savegames, network messages), bits, colours, hashes and sums that wrap; the unions of `layout.h` (the original's
memory); the macros of `global_access.h` and `registration.h`; `volatile` only until somebody shows that `std::atomic` leaves the simulation alone.
