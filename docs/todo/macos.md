# macOS

Part of the backlog (index: `TODO.md`). The plan is in
`docs/portable_plan.md`.

The game builds and runs on the user's Mac (2026-12-28; how, and the results: `docs/portable_plan.md`, "macOS"). Left:

- **To try by hand:** the application (`tools/mac_app.py`) in a longer game: keys of a Swedish keyboard, the sound, and scrolling with
  the right button on a real mouse and trackpad (tried only with sent events). `platform_check`'s input part is for X11 only.
- **Played by the user for 20 minutes (2026-12-28):** an old savegame, saving: well. The view jumped sometimes when dragged (corrected since,
  to be tried again). Sounds "maybe a bit weird sometimes": the mix of 42 s of each of three savegames has no clipping and no clicks; pauses in the
  sound over 100 ms are now in `s3re.log` ("sound: nothing asked for"), and the application keeps the log before as `s3re-previous.log`.
- **Scrolling at the screen's edges** is `ScrollMode` 1, which only the original's `SETUPS3.EXE` sets: on the Mac nothing but editing
  `s3re_settings.txt` does. With a second screen the pointer can leave the window before it was seen at the edge. The user decides.
- **From the PC (made 2026-12-28):** the original's saved games are in the PC's `build/mac-saves.tar.gz` (14 MB, not committed): unpack
  it in the Mac's checkout (`tar xzf mac-saves.tar.gz`), then `check_portable_saves.py`. The films are compared: 22 of 22 the same.
- LAN games between the Mac and another system (`check_multiplayer.py` plays two programs on the Mac).
- **The application:** Cmd+Q ends the game without asking. To pass it on: a signature, an icon of our own and an older lowest macOS version.
- `tools/portable_names.py --all` asks for Visual Studio's compiler, and leaves a file `nul` here.
