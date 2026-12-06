# File formats, graphics, and function-start fixes

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

## File formats (re/file_formats.md)
- **Test isolation (session 55):** MapFileStream_MatchOriginal failed once
  while two worktrees ran it at the same time (shared %TEMP% file names);
  give temp files per-process names.
- **Missing function starts (not in re/ghidra_functions.tsv /
  re/extra_functions.tsv, so not in the inventory either).** Each is a
  clean start (after `ret`/`nop` padding, checked with capstone
  2026-12-06) and runs as original code today, inside the extent of the
  row before it:
  - 0x5a42c0 CTextException copy constructor, 0x5a4610 PaintLib's PNG
    read callback, 0x5a4970 its error callback (re/picture_code.md);
  - 0x618a30 the WinINet status callback thunk (re/win32_framework.md);
  - 0x596540 the destructor of the AI's 16-byte vector objects, passed
    to the CRT's array destructor 0x61f18a by the atexit stubs 0x58f8f0 /
    0x58f970 (re/computer_players_naming.md);
  - the dialog functors stored by constructors (re/ui_classes.md,
    "Function starts Ghidra missed"): 0x47df70, 0x47efd0
    (CConnectionDialog), 0x482c10, 0x482c30, 0x482fb0, 0x4833a0
    (CMapSelectDialog), 0x487030, 0x4871f0, 0x487d50, 0x4882e0
    (CGameSetupDialog), 0x48c530, 0x48c540 (one-byte setters), 0x48d930,
    0x48d9e0, 0x48ddf0 (CGameLaunchDialog); the rows 0x47ecc0, 0x482d00,
    0x486ea0, 0x48d620 span more than one function until then.
  Next step: add them as `manual` rows to re/extra_functions.tsv (evidence:
  who stores the address) and as `identified` rows to re/functions.csv,
  then `source_files.py apply`. This changes the emulator's harness
  fingerprint (every recorded pass reruns), so do it in a round that ends
  with a full emulator run anyway; the 20 functions then need
  reimplementing (mostly UI functors, two one-byte setters).
