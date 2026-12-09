# Naming

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

## Naming
- **Audit provisional names.** Many names were given early from partial
  evidence (e.g. `CGameData::UpdateSettlers`). The survey names
  (`Logic_sub_*`, `AI_sub_*`, ...) are gone from the game functions except
  trivial ones (b2-part5; `UI_sub_418800`, `UI_sub_4289d0` and
  `Menu_sub_466200` renamed in the final round s3: `AI_sub_55bfe0`,
  `AI_sub_57cdd0` (agent vtable slot
  7 of seven agent classes), `Lobby_sub_601500`, `Lobby_sub_60b2d0`,
  `Lobby_sub_5e04c0` (a scalar deleting destructor of a class whose
  destructor is `DestroyStringMember14_411980`); the CRT keeps 230
  `CRT_sub_*` / 60 `IOS_sub_*` (status platform). Notes still mention old
  survey names (`Net_sub_4700e0`, `Lobby_sub_45ae60`, ...): a pass that
  replaces names in notes by the current ones (functions.csv) would help.
  Review the rest when the functions are worked on; see the naming rule in
  `CLAUDE.md`.
- **WalkSettler whole-game evidence for shooting and boarding:** no check
  so far calls SpawnProjectile (soldiers shooting from a post) or, probably,
  boards a ship; a recorded late game with fighting and ships would cover
  them (settler_walk.cpp; LOGBOOK session 45).
- **Remaining `unk` fields of the world records** (layout.h, session 45
  struct pass): Settler +0x1b/+0x2f, Building +0x01/+0x36/+0x37 and the
  site byte +0x1e (Player +0x8 / +0x18 are `flags` / `town_placed` since b2-part5),
  the MapEffect graphics fields (+0x6, +0x18..+0x24, +0x2c..+0x39; their
  reader is the draw code), world +0x2d2ec/+0x2d304..+0x2d310. Name them
  when their readers (UpdateSettlers, ExecuteCommands, PrepareDrawData)
  are reimplemented.
- **GameConfig +0x120..+0x130 `cd_found` (wip/b1-part3, was dwords120):**
  PromptForCD 0x497040 stores the CD found in all five, the menu thread
  sets them to -1 (0x493ae6..0x494e1b through 0x7a7c10..0x7a7c20) and
  combines them for IsCDPresent 0x497020; the constructor's values 0, 5,
  -2, 0x1c, 16 don't fit "a CD index" well. Check what each of the five
  slots means when the menu thread code is reimplemented. b2-part5: the
  readers always combine them before IsCDPresent (FindCD 0x4131d0 knows
  the groups -1, -2, -3 and single CDs): 0x4940e5 `+0x12c | +0x120`,
  0x494dda `+0x128 & +0x130`, 0x494e03 `(+0x124 & +0x12c) | +0x130`, and
  CLogicThread code at 0x53d84b polls `+0x120` (10 x Sleep(500)), then
  `+0x128`, `+0x130 & +0x128`, `+0x12c | +0x120`; the constructor's values
  look like an obfuscation of the copy protection (with all five -1 every
  combination is -1, "any CD"). Name them after those uses, not as five
  equal "cd_found" slots.

