# macOS

Part of the backlog (index: `TODO.md`). The plan is in
`docs/portable_plan.md`.

The game builds and runs on the user's Mac (2026-12-28; how, and the results: `docs/portable_plan.md`, "macOS"). Left:

- **To try by hand:** full screen, the pointer (held at the edge, on a Retina screen), keys of a Swedish keyboard, the sound over
  a longer game. `platform_check`'s input part is for X11 only.
- **From the PC:** the original's saved games (`check_save_during_run.py`) for `check_portable_saves.py`, and the output of
  `check_films.py --hashes` there, to compare with the Mac's.
- LAN games between the Mac and another system (`check_multiplayer.py` plays two programs on the Mac).
- **Menu pictures:** all differ for want of Windows' `sserife.fon` and `smalle.fon`; with the user's copies in `~/Library/Fonts`
  `check_menus.py` can show whether anything else does.
- **An application to double-click** (`.app`): the game's folder chosen by the user, settings and log in `~/Library`, and the language: a
  program started from Finder has no `LANG`, so dates would be written the C way.
- `tools/portable_names.py --all` asks for Visual Studio's compiler, and leaves a file `nul` here.
