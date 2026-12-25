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
  `Lobby_sub_601500`, `Lobby_sub_60b2d0`,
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
