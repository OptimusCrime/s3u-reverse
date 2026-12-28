# Enhancements after the exact port

The user's wishes (2026-12-28): widescreen, better zoom, the good parts of the History Edition (HE) and of Settlers United (SU).
**Nothing here is built.** It comes after macOS, network games with the original and the clean-up. Web pages were read on
2026-12-28, code on the same day (read only, nothing run). Code paths are under `src/s3re/game/` unless said otherwise.

**In short:** the original has no zoom and three fixed sizes. Its drawing code computes from the view's size, but its buffers
end just above 1024x768. Recommended: draw the map and the side panel as two pictures. That gives widescreen, a
readable panel and zoom with one change, and leaves the simulation alone. A first wide mode of 960x540 fits into today's buffers.

## Principles

1. **The original behaviour stays**, is what every check runs, and can always be chosen. An enhancement is an option of its own.
2. With all options off, traces and pictures are identical to the original's. With a picture option on, traces still are.
3. Every idea belongs to one kind:
   - **a: picture and controls.** The simulation is untouched; only the original's own commands are sent. Safe with anybody.
   - **b: rules.** Changes the simulation: any fix of a game bug, balance, limits, path finding, AI. Breaks lockstep with S3.EXE,
     HE, SU and our own older versions, and changes what recordings and savegames lead to.
   - **c: around the game.** Lobby, server, replays, statistics, tools. New network messages need all players to have ours.
4. **Kind b only as a named, numbered rule set** ("original" = 0), not as loose switches. It is chosen by the host, checked at joining,
   and stored in savegames and recordings. S3.EXE can only join rule set 0. Not looked at: how S3.EXE takes a savegame with
   an unknown chunk; keep rule set 0's files unchanged.

**Does a wide view give an advantage in network games?** Some: more is seen at once and less scrolling is needed. It shows no hidden
enemies as long as the cells pass through the same fog. The original already allows it: the view is 504x480 at 640x480 and
808x768 at 1024x768, 2.6 times the area. So allow it, limit zooming out (below), and let a host of our own lobby set
a largest view later. That would be a courtesy between honest players, not protection against cheating.

## What may be taken from HE and SU

A practical rule, not legal advice:
- **Yes:** ideas, and behaviour described in public or seen while playing, built by us from our own code.
- **No:** their code, art, sounds, texts, maps, file contents, network protocol or servers; no unpacking or disassembling of their programs.
- SU's public pages state no licence that we found, so assume none is given. Don't use its name for ours.
- **The user decides or asks:** contact with the SU team (joint play, exact balancing numbers, their map database); use of any HE file.
- JSettlers, a Java remake, is under the MIT licence according to [its archived fork](https://github.com/paulwedeck/settlers-remake). It may
  be read, and used with its notice. It is no evidence for the original's behaviour.

## What the History Edition changed

Released November 2018 (Ubisoft's page says 20 November). How sure: **[U]** Ubisoft, **[T]** press, **[P]** single players.

| Point | Who says it |
|---|---|
| Windows 10, autosave, 4K, two monitors, multiplayer over Uplay | [U] store text, quoted by players and [Wikipedia][wp] |
| Adjustable resolution, sound, cursor, scrolling and notifications | Wikipedia, citing Ubisoft's archived pages |
| Content unchanged, no remake; the view grows up to 4K, so there is less scrolling | [T] GameStar 1/2019 (search extract) |
| Mouse wheel zoom; zooming in looks coarse; at 4K the panel gets small and the view large; sharper letters | [P] [forum][he3], Nov/Dec 2018 |
| Full screen and window up to 3840x2160, not stretched | [P] same |
| Autosave 0 to 60 minutes; F9 instead of F12 for fast forward; F1 to F3 leave full screen | [P] same |
| **Complaints:** main menu not made for full screen; scroll direction inverted and slow; letting go of the right button also clicks | [P] same |
| **Still there:** desync or freeze after 1.5 to 2 hours with 8 computer players; Egyptian level 3 bowmen bug; jams at tower doors | [P] same |
| No LAN or IP play, no list of games (at release) | [P] same, and [2020 thread][he20] |
| Rules or balance changed | no source says so |

- **No official patch notes for Settlers III could be read.** Ubisoft's old forum is gone. A search extract of its "Changelog 28/11" (2018)
  names fixes for a crash, desyncs, connections and a pause when the host switches away; for which of the games is unknown.
- GameStar's "hung in long multiplayer games, fixed" is about Settlers **IV**. MobyGames lists "a zooming function"; its page refused us.
- **To backport, in effect:** resolutions, wheel zoom, autosave, settings. We found no list of rule fixes worth a hunt.
- Our GOG copy is already the newest build known (`goggame-*.info`: build 59173261131354660, "1.60 v3 win11 fix", 2025-11-19, [GOG DB][gog]).

[wp]: https://en.wikipedia.org/wiki/The_Settlers_III
[he3]: https://siedler3.net/neu-die-siedler-iii-history-edition-mit-autosave-und-multiplayer-ueber-uplay-t7469-3.html
[he20]: https://siedler3.net/history-edition-besser-als-alobby-t9005.html
[gog]: https://www.gogdb.org/product/1207659185/build/59173261131354660

## What Settlers United offers for Settlers 3

From its [home page](https://settlers-united.com/en/), [FAQ](https://settlers-united.com/en/faq), [S3 changelog](https://www.settlers-united.com/en/changelog?tab=s3),
[balancing](https://settlers-united.com/en/features_s3_nb) and [modernization](https://settlers-united.com/en/features_s3_modernization) pages. These are the project's own
claims, read through a summarizing tool; versions in brackets. Check the page again before building one of them.

- **Works with** Gold Edition, GOG's Ultimate Collection and HE; the game itself must be owned. Made by modders since 2021.
- **Open source:** none of its program found. [github.com/SettlerWiki](https://github.com/SettlerWiki) holds documentation, no licence shown there.
- **Picture:** window, higher resolutions, zoom (0.9.27). "New Engine" (0.9.250, Feb 2026): drawn by the GPU (Shader Model 6), larger
  view "enough even for 4K", better scaling when zooming in, **the panel scales independently of the map**.
- **Controls:** more hotkeys (Tab next building of a type, N zoom 100 %, Del demolish, Shift+S stop, Shift+W work area), speed on F1 to F3,
  scroll modes (Gold or HE style, edge, both), S4-style unit control, beacons, scrolling chat, remaining settlers in a house.
- **Network:** a lag only hits the lagging player, reconnecting, pausing, autosave, maps sent by themselves, no open ports needed.
- **Replays and spectators:** replays with fast forward, jump to a time, any player's view; a spectator team; statistics, ranking (Elo).
- **Game options:** Transport+ (higher transport limit), peace time, higher speed, team positions, random races equal per team, starting goods.
- **Modernization:** work areas closest first, diggers and builders per site, food per mine, storage building, pioneer paths, barracks'
  gathering point, new path finding, 500 units selected instead of 100, 64,000 settlers, 32 players, larger maps.
- **Revised balancing:** cheaper small towers (Asians, Amazons), Asian mines, Roman charcoal 5 to 4 wood, Egyptian brewery, shield spell.
- **Other:** computer players improved and scripted, Lua map scripts, a new map editor.
- **Settlers 4 only, not for us:** HD graphics patch, "Ultimate Balancing", Settlers+, the "Pflöcke" and "Planier" fixes, WarriorsLib.

An older [GOG forum patch](https://gog.com/forum/the_settlers_series/settlers_3_widescreen_patch/page1) (2019) made 1024x768 into 1360x768. Players report crashes when jumping by minimap, and
that it can't be mixed with unpatched games. Our table below shows a likely reason for such crashes; that is our guess.

## Our code: what fixes the size

| What | Where | For other sizes |
|---|---|---|
| Three layouts, twice | `graphics/screen_layout.cpp:80`, `graphics/drawer_display_mode.cpp:78` | one function: size in, layout out |
| Mode number from the width | `drawer_display_mode.cpp:84` | send size, not number |
| **`g_displayMode` means two things:** size, and which of 3 sets of panel art | `graphics/panel_drawer.cpp:99`, `frame_drawer.cpp:603` | split: panel size 1 to 3, picture size free |
| Panel: 136, 176, 216 wide in cells of 3, 4, 5 pixels | same tables; `logic/events/events_panel.cpp:184` | keep, scale as a whole |
| **Cell grid 130x130** (`DrawCell`, 48 bytes) | `graphics/draw_data_layout.h:89`, `:212` | size from the view; no bounds check today |
| Rows (height+255)/9+11, columns (width+23)/16+10 | `logic/prepare_draw_data.cpp:355`, again in `ui_state.cpp:96`, `events_settler_menus.cpp:214` | one shared function |
| The grid is slanted: last column = columns + rows/2 | `prepare_draw_data.cpp:1575`, `frame_drawer.cpp:483` | so width *and* height use up columns |
| 250 draw rows, two per cell row; more are dropped | `graphics/drawer_layout.h:58`, `drawer_settlers.cpp:789` | 2 x rows + 2 |
| 4,000 shadows, 8,000 sprites, 4,000 colour layers | `drawer_layout.h:100` | grow; when full, objects vanish silently |
| 10,000 hit areas (what a click hits) | `globals.h:451`, `graphics/drawer_queues.cpp:62` | grow, else things can't be clicked |
| 100 flying effects | `draw_data_layout.h`, `kDrawExtraSprites` | grow |
| **Lowest camera position uses the width instead of the height** | `logic/ui_state.cpp:172` | see below |
| Mouse to tile: a shift per mode (32, 64, 96) | `ui_state.cpp:957` | belongs to the panel's size, not the picture's: stays |
| Landscape: view + 32 x + 102 pixels, wraps; one triangle fewer at 800x600 | `drawer_surface_setup.cpp:518`, `landscape_render.cpp:561` | sizes itself; test the edges |
| Ambient sounds counted only in the first 640 pixels | `frame_drawer.cpp:171` | small; keep or widen |
| Minimap at most 208x208, the size at 1024x768 | `layout.h:779` | keep, scale with the panel |
| Edge scrolling at the picture's last pixel | `logic/events/events_mouse.cpp:115` | fine; think of windows and two monitors |
| Menus: every dialog in 800x600 coordinates | `ui/screen.cpp:48`, the `*_construct.cpp` files | leave them, show scaled with black sides |
| Presenting: one 16-bit picture, scaled, nearest pixel, black borders | `Present` in `src/platform/platform_sdl.cpp`, `Show` in `platform.h` | any size works; needs a second picture |

**What fits into the 130x130 grid** (computed from the formulas; both numbers must be at most 130):

| Picture (panel) | Columns x rows needed | Fits |
|---|---|---|
| 640x480 / 800x600 / 1024x768 | 89x93 / 104x107 / 124x125 | yes, the last one barely |
| 960x540 (136) | 112x100 | **yes**; exactly half of 1920x1080, a quarter of 4K |
| 1067x600 (176) | 121x107 | yes |
| 1280x720 (176) / 1366x768 (216) | 140x120 / 146x125 | no |
| 1920x1080 / 2560x1440 / 3840x2160 (216) | 197x160 / 257x200 / 377x280 | no |

**The camera quirk:** in the original, width and height differ by 24 or 40 pixels, so nobody notices. At 1920x1080 the camera would stop
about 580 pixels (65 map rows) short of where it does today: the map's south could not be reached. Even 960x540 loses 260. Wide modes
need the height there; the three original modes keep the quirk.

**Zoom today: none.** No code for it, and the mouse wheel is ignored (`framework/main_window.cpp:432`). F1 to F3 change the
resolution, which has a similar effect. Sprites exist in one size, drawn by our own 16-bit code.

**The simulation:** it runs alone without drawing (`docs/portable_plan.md`), and the traces leave out the camera (`tooling/trace/determinism.cpp:302`).
But camera and menu state live in the world and `PrepareDrawData` runs on the logic thread, writing marks into it. So check the traces with
a wide view. A larger view also costs the logic thread time.

## Approaches: widescreen

| | How | Looks like | Size, risk |
|---|---|---|---|
| W1 | One more fixed mode: 960x540 with the small panel, scaled up 2 or 4 times | fills 16:9 screens, coarse, view about 1.6 times as wide as at 640x480 | small, low |
| **W2** | View size free, grid and queues sized from it, panel art of the nearest size, **panel and map as two pictures**, the panel scaled by itself | as SU describes its own: sharp map, readable panel | medium to large, medium: buffers, clicks, clipping |
| W3 | A new renderer on the GPU, sprites as textures | smoothest | large, high: every picture check starts anew |

**Recommended: W2, with W1 as its first step.** W1 proves the size-free layout, the camera and the clicks without touching a buffer.

## Approaches: zoom

| | How | Looks like | Size, risk |
|---|---|---|---|
| Z1 | Enlarge a part of the finished picture | in only, coarse; the panel must be left out | small once the map is its own picture |
| **Z2** | Zoom = the view's size: draw more or fewer tiles at sprite size 1:1, scale the finished map picture to the window | out: more map, small but smooth; in: fewer tiles, enlarged | medium after W2; cost grows with the area |
| Z3 | Scale each sprite while drawing (GPU) | best when zoomed in | large, needs W3 |

**Recommended: Z2, on top of W2.** Steps such as 50, 67, 100, 150, 200 %, by wheel and keys, towards the mouse pointer. Limit zooming out to
a view of about 3840x2160 (a 377x280 grid, over 8 times the cells drawn at 1024x768). Whole steps with nearest pixel, others with a soft filter. Texts, messages
and marks belong on a layer that isn't scaled. The mouse is converted to map picture coordinates in one place, at the window. Measure
first: drawing is done in software, four times the area at 50 %.

## Candidates

Size: S one batch of work, M a few, L many. Value is our guess.

| Feature | From | The player gets | Kind | Size | Needs | Value | Have it? |
|---|---|---|---|---|---|---|---|
| Free resolution, wide | HE, SU | a filled screen, more map | a | M-L | W1, W2 | high | window and scaling, yes |
| Panel scaled by itself | SU | readable at 4K | a | in W2 | W2 | high | no |
| Zoom | HE, SU | overview and detail | a | M | W2 | high | no |
| Settings window | HE | what only `SETUPS3.EXE` could change | a | M | - | high | values read, no window |
| Scroll modes, wheel, trackpad | HE, SU | comfort, esp. on a Mac | a | S | settings | high | right button or edge |
| Autosave | HE, SU | no lost games | a | S-M | a slot of its own; net games later | high | no; tooling can save at a tick |
| More hotkeys, own key table | SU | speed of play | a | S-M | only existing commands | medium | original's keys |
| Speed steps in single player | SU | slower, faster | a | S | - | medium | F12 jumps ahead; `--fast` |
| Scrolling chat, remaining settlers in a house | SU | information | a | S each | - | medium | no |
| Sharper letters | HE | readable texts | a | S | W2's text layer | medium | FreeType is there |
| Replays for players | SU | watch own games | c | M | version and rules in the file | high | recorder and replay as tools |
| Jump in time, view as any player | SU | analysis | c | M | replays | medium | reveal map exists |
| Play without open ports, lobby | SU | easy network games | c | - | - | high | **yes**: `s3lobby` with relay |
| Statistics kept, ranking | SU | history | c | M | lobby | medium | accounts only |
| Automatic map transfer | SU | easy joining | c | M | map owners' rights | medium | no |
| Beacons | SU | show allies a place | c | S-M | new message, ours only | medium | no |
| Spectators | SU | watch live | c | L | lockstep, joining | low | no |
| Reconnect, lag only for one | SU | stable games | c | L | network core | high | no |
| Fixes of game bugs | SU, wishes | e.g. Egyptian bowmen | b | S each | rule sets, proof | medium | copied faithfully |
| Transport limit, peace time | SU | other game types | b | S-M | rule sets | medium | no |
| 500 units selected | SU | large armies | b? | M | the command's format | low | 100, says SU |
| Work areas, site workers, mine food | SU | less fiddling | b | M-L | rule sets | medium | no |
| Balancing | SU | fairer nations | b | M | rule sets, testing players | low | no |
| New path finding, better AI, larger limits | SU | large games | b | L | world layout free | low | no |

## Prepare now, cheaply

Only when a file is being worked on anyway, with the checks unchanged:
1. **One layout table and one function** for the view's rows, columns and centre tile, instead of the copies above.
2. Use of `g_displayMode` as "panel size" gets a name of its own, apart from the picture's size.
3. Named constants for grid, draw rows, queues and hit areas; no new code with 130, 250, 640, 800 or 1024 in it.
4. In `src/platform`, keep picture size, window size and mouse conversion in one place each. Pass wheel events on (the game ignores them).
5. In the clean-up (step 11): let the draw data be a type of our own, free of the original's size, before the world is.
6. Keep simulation, picture and controls apart; no game rule may read the camera or the screen's size.
7. Freeze the original's pictures of all three resolutions (step 4 of `docs/cleanup_plan.md`): they prove "all options off".
8. Leave room for a rule set number in our own recording format and lobby messages. Never in packets to the original.

**Not yet:** no enlarged buffers, no new modes, no fixes of game bugs, no balance, no GPU renderer, no changed savegames. As long as functions
are compared with S3.EXE, sizes and quirks must be the original's.

## Order

1. After the clean-up's evidence is frozen: layout by size, W1 (960x540), camera limit. Settings window, scroll modes, autosave.
2. W2: two pictures, buffers by size. Check: old modes identical to the pixel; traces identical at any size; clicks at every edge.
3. Z2: zoom. Then hotkeys, chat, speed.
4. Replays for players, statistics in our lobby.
5. Rule sets, then single fixes, each with a savegame or map that shows it. Other rules only if people to play with want them.

## Questions for the user

1. Wide view in network games: allowed for everybody (our proposal), or a limit set by the host?
2. Zoom: is an enlarged, slightly coarse picture when zooming in good enough, or is out what matters?
3. Menus: scaled 800x600 with black sides, or should they fill a wide screen one day (much more work)?
4. Kind b at all? If so: only fixes, or also comfort and balance? With whom would you play?
5. Do you own the History Edition? Seeing its zoom and settings while playing would settle most open points above.
6. Which SU features did you mean by "very cool"? May the SU team be asked about playing together?
