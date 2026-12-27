# Network

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

- **Playing against people who run the original game** (user, 2026-12-25: "yes, eventually"; 2026-12-27: **after macOS, before the clean-up**). Our network
  layer (`docs/network_layer.md`) only talks to itself; the original uses Windows' DirectPlay, whose protocol
  (session search on UDP/TCP 47624, connections on 2300 to 2400) would have to be reproduced. Start: Microsoft
  published the protocol as an open specification ([MC-DPL4CS] and its companions; check the names and that they
  cover version 4, the one the game uses); capture two originals on 127.0.0.1 (`check_multiplayer.py --against-original`)
  and compare with it; then a second transport behind `host/direct_play.cpp`. The in-process test
  `OwnDirectPlay_MatchesWindows` already compares the calls' behaviour. The game's own
  messages above it are the same in both (lockstep checks of ours against the original pass).
