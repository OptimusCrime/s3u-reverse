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
   **Casts** (the user, 2027-01-02) go with it: 5,145 `static_cast`, 3,949 of them in `s3re/game` (to `std::uint32_t` 1,704, `int` 1,288, `std::uint8_t` 664, `std::uint16_t` 547).
   Most of the first two only undo each other (`static_cast<int>(static_cast<std::uint32_t>(rect.top) + 4 * Cell())`) and go when both sides are `int`. After the
   integers, a round for what is left: a cast to the type a value has already, or that the assignment does anyway without a loss, goes; arguments of
   `DebugLog` and the like need none if they have 32 bits or fewer (a 64-bit one does: the function is variadic). **Stays:** a cut to 8 or 16 bits that the original makes (`static_cast<std::uint8_t>(value)` into a record), a sign changed on purpose
   (`static_cast<int>(now - then)`), a number that becomes a kind. What stays in many places gets a name (`Truncated`, `wrapping.h`).
2. **Functions with a `self` pointer** (some 380 parameters; most in `game/ui`, `game/logic`, `game/graphics`) are methods of their class; free helpers take a reference.
3. **Kinds:** plain `enum` and groups of constants that are a category are `enum class`; 0/1 in a number is `bool`.
4. **Memory:** `memset`/`memcpy` of objects (71, 201) are initializers, assignments, `std::ranges::copy`; a pointer and a count are `std::span`. Network
   packets and files keep `memcpy` where bytes are really meant.
5. **Texts:** `char*` parameters (860) are `std::string_view` or `std::string`, where the callee does not need the closing 0.
6. **Handles:** `void*` (1,232) in `s3re/system`, `portable/system` and `framework`: types of our own per kind of handle; `std::uintptr_t` with a message's
   parameters likewise. `new` in 1998's pattern (make, start, forget): owners.
7. **clang-tidy:** more of `modernize-*` and `readability-*` switched on, each with its findings worked off.

8. **Variables, tables and texts as ordinary C++** (found 2027-01-02; the largest leftover of the time inside S3.EXE). 176 variables are `GameVariable<T>` with an address, storage as bytes, a
   guard zone and operators of their own (599 times `.get()`); 134 tables are `GameConstant`; 1,289 texts carry an address. Aim:
   - variables are plain globals (`inline int g_screenWidth`), with their start value in our source where it is a program's constant; later members of the class they belong to;
   - texts are plain constants, without an address; `host/game_texts.cpp` (1,300 lines, generated) goes, but for the texts that tables of the game point to;
   - tables stay filled from the player's own S3.EXE (**the game's numbers don't go into our source**), by one loader that says "this table, from there" instead of
     four generated files and `host/data_pointers.cpp` (2,570 lines: every pointer in S3.EXE's data, most of it its compiler's own and of no use to us).
   Watch: reads past a table's end that the original makes (the margins of `GameConstant`), the order of start-up, the trace's hashes, `tools/typed_access_lint.py`. `re/globals.csv` keeps the addresses.
9. **Long functions:** 9 of more than 150 lines, 60 of more than 80 (`CLobbyDialog`'s constructor 261, `CaptureTower` 203, `FollowRightWall` 172, `CheckBuildingSite` 161).
10. **Small things:** 67 `.cpp` files of the game under 40 lines (most of `game/net`, 78 files `lobby_*`) joined by subject; `__forceinline`, `S3RE_NOINLINE`, `S3RE_ASSUME` (39) where nothing needs them;
    `strtoul`, `strcmp`, `strlen` (79) and `printf` formats (101) by `std::from_chars`, `==`, `std::format`, but for texts whose look is the original's; 54 `#pragma pack` only on records.
11. **Names of 1998's interfaces** for what is now ours (`CDirectDraw`, `CDirectSoundBuffer`, `Win32_ThrowWin32Error`, `DDBlt`): names that say what they do. Last, as it touches everything and gains only
    readability; the original's class names stay in the comments and `re/functions.csv`.

What stays: fixed widths in records (world, files, savegames, network messages), bits, colours, hashes and sums that wrap; the unions of `layout.h` (the original's
memory); the macros of `registration.h`; `volatile` only until somebody shows that `std::atomic` leaves the simulation alone.
