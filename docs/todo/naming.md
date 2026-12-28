# Names and readability

Part of the backlog (index: `TODO.md`). Gone through on 2026-12-28. What only concerns the 32-bit build, its tests or the original's calling
conventions was struck: the clean-up removes it (`docs/cleanup_plan.md`, steps 5 to 12).

- **Fields without a name:** about 190 lines with `unk...` in the headers (`grep -rn "unk[0-9a-f]\{3,\}" src/s3re/game --include=*.h`), most of them
  never read. The clean-up's step 12 names or removes them.
- **Classes not identified:** `DrawTarget` (`graphics_helpers.cpp`), some small ones in `framework_helpers.cpp`, `framework_small.cpp`,
  `id_allocators.cpp` and `string_members.cpp`, named after their functions.
- **Objects and terrain without a name:** objects 0x0d to 0x14 (the map generator puts them on grass), terrain 0x11, 0x21, 0x22, 0x70, 0x71 and the
  kinds of grass 0x12, 0x13, 0x18. The map editor may name some (`docs/game_folder.md`).
- **Notes in `re/functions.csv` still use old names** (`Net_sub_4700e0`, ...): a script could replace them by today's.
- `AiPlayerData`'s offsets are those of the list node (the value starts at +8), as `ai_helpers.cpp` explains.
