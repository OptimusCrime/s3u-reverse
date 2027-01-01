# To-do: clean-up

What is left of steps 6 to 8 of `docs/cleanup_plan.md`, by place (2027-01-01).

- **Freed by hand** (`python tools/cleanup.py --list ownership`): 12 places are left, each for a reason (2027-01-01):
  - destructors that can throw (a thread that still runs after the wait): the lobby session and its helper thread, `CFTPThread::Delete`,
    the bags of waited-for objects; the application's threads, where one is left alive on purpose;
  - lists whose objects sometimes belong to somebody else: the net session's `playerIndex`, `MenuSharedData::players`;
  - `delete this` in `host/display.cpp`, `sound_mixer.cpp`: counted references behind DirectX' interfaces.
- **Functions nobody calls:** run on 2027-01-01, what was found is gone but for what only tests use: `LobbySession(Offline)`
  and `LastTextWasTooLong`.
- **Casts** (`python tools/cleanup.py --list casts`): 40 are left, where memory is read as something else on purpose. **Fields without a
  name:** 52. Their meaning is unknown, and their place counts (the AI's settings, the files' and savegames' records, network messages), or
  they belong to `game/net/`; `CThread::unk1c` and `unk20` (always 0, nobody reads them) can go with the two arguments of the threads'
  constructors, which `game/net/` calls too.
- **clang-tidy:** seven findings are left on 2027-01-01, in `src/s3re/game/net/` and `directx_netsession_game.cpp`, where somebody else was at work: four unused
  `using`;
  a text made only for the exception it may throw (`lobby_patch_infos.cpp`); `operator=` of `socket_address.h` and `protocol_player_index_copy.cpp`.
