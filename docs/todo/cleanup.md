# To-do: clean-up

What is left of steps 6 to 8 of `docs/cleanup_plan.md`, by place (2027-01-01).

- **Freed by hand** (`python tools/cleanup.py --list ownership`): 12 places are left, each for a reason (2027-01-01):
  - destructors that can throw (a thread that still runs after the wait): the lobby session and its helper thread, `CFTPThread::Delete`,
    the bags of waited-for objects; the application's threads, where one is left alive on purpose;
  - lists whose objects sometimes belong to somebody else: the net session's `playerIndex`, `MenuSharedData::players`;
  - `delete this` in `host/display.cpp`, `sound_mixer.cpp`: counted references behind DirectX' interfaces.
- **Functions nobody calls:** run on 2027-01-01, what was found is gone but for what only tests use: `LobbySession(Offline)`,
  `LastTextWasTooLong` and `CompareTexts` with its table of letters (`portable/system/languages.cpp`). The last can go with its lines in
  `platform/system_check_run.cpp`; the results kept in `evidence/system/portable-checks` then have to be made again.
- **Casts** (`python tools/cleanup.py --list casts`): 40 are left, where memory is read as something else on purpose. **Fields without a name:** 104, their
  meaning unknown.
- **clang-tidy:** 209 findings on 2027-01-01 after the readability pass, no fault among them; about 100 are left (checked accesses to `std::optional` mostly).
