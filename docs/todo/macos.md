# macOS

Part of the backlog (index: `TODO.md`). The plan is in
`docs/portable_plan.md`.

The game builds and runs on the user's Mac (2026-12-28; how, and the results: `docs/portable_plan.md`, "macOS"). Left:

- **To try by hand:** the application (`tools/mac_app.py`) in a longer game: keys of a Swedish keyboard, the sound, and scrolling with
  the right button on a real mouse and trackpad (does the view jump when it starts? SDL moves the pointer to the middle then; tried only
  with sent events). `platform_check`'s input part is for X11 only.
- **Quitting in the first tenths of a second crashes** (`python3 tools/check_portable_use.py --start`; window there, menus not yet).
  The draw thread rightly ends with a `CTimeout`, which `CWindowedApp::OnException` (`win32_app_start.cpp`) throws again in the main
  thread, with a null record. Clang makes a file's own `const ThrowInfo* const kX = throw_info::kY` 0 when compiling, although `kY` gets its
  value only at the start. Such lines are in `win32_app_start.cpp:97..99` and `lobby_get_lobby_server.cpp:114` (and, for the tests
  only, `draw_thread_start.cpp:230`). `const ThrowInfo* const& kX` (as `directx_draw_thread.cpp:116` has it) helps: tried in the first
  file only, the program then ends in order with the game's -1. To be checked in the Linux and Windows builds too.
- **From the PC:** the original's saved games (`check_save_during_run.py`) for `check_portable_saves.py`, and the output of
  `check_films.py --hashes` there, to compare with the Mac's.
- LAN games between the Mac and another system (`check_multiplayer.py` plays two programs on the Mac).
- **The application:** cancelling the folder chooser and the language of dates when started from Finder are written but not checked.
  Cmd+Q ends the game without asking. To pass it on: a signature, an icon of our own and an older lowest macOS version.
- `tools/portable_names.py --all` asks for Visual Studio's compiler, and leaves a file `nul` here.
