# Computer players (re/computer_players.md)

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

## Computer players (re/computer_players.md)
- **AiPlayerData offsets are list-node offsets** (value from +8):
  documented in ai_helpers.cpp (session 51), the fields of `AiPlayerData`
  are not re-based onto the node's value yet. Who creates the nodes (one
  per economy area; list +0x200 is the deletion queue, session 48): the
  constructor part 0x550a30 (calls AddAgent) next to 0x550f80 is the place
  to start.
- **Check in a game** (all AI functions are replaced and verified; these
  are questions about behaviour, answered by watching a game with computer
  players, e.g. `tools/play_game.py` and the logs): whether the Asians'
  large-temple gate on the Pyramid's countdown is visible; what message
  byte 6 of the computer players' PrioritizeSite commands holds (the
  sender's stack leftovers, ai_prioritize_site.cpp; the handler ignores
  the command unless it is the site's owner); whether RefillAreaSiteList's
  workshop quirk (the workshops rated into tree 34, the large temples')
  changes what gets built; whether computer players ever build castles
  through the map worker (its castle order needs another own castle
  within 60: HasBuildingNear's result tested the other way round than
  everywhere else; they also get castles from the safety agent).
- **Intent or quirk:** the woodcutter / stonecutter finders pick the cell
  with the FEWEST trees / stones when the area stocks more than 10 (an
  ascending SiteTree). Reproduced as is; looks like deliberate thinning,
  but nothing in the code says so. Leave open unless a game shows
  woodcutters starving.
- **A world-field list of the AI range** with `tools/world_fields.py`
  (needs build/s3.asm; the tool groups by region, so filter its
  `--funcs` output to 0x54cbd0..0x59fcd0) would show which world fields
  the computer players read, as a check of ai_layout.h's world views.
