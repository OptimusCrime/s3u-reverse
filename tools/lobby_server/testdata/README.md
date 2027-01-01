# Lobby test fixtures

Captured traffic of the real client, for the lobby server's tests
(`tools/lobby_server/`, docs/history/lobby_server_plan.md). No fixture may contain
a serial number: the logon message (id 14) is the only one that carries
it, and `tools/udp_log.py` masks its payload.

Format (written by `tools/udp_log.py --out`): one datagram per line,
`<seconds since the logger started> <sender host:port> <datagram as hex>`.

## index_first_contact_original.txt, index_first_contact_ours.txt

2026-12-09, branch wip/l2. What the client sends to an index server that
never answers. Run with the logger on 127.0.0.1:3344 and

    s3re_launcher [--original] --lobby-server 127.0.0.1:3344 --lobby-logon test --exit-after-seconds 45

(the tooling skips the intro, clicks Internet, answers the "first logon?"
question with its second button, types the name `test`, empty password,
and clicks log on; s3re.log has the steps). `_original` is the original
code (`--original`), `_ours` our build (Debug, all verified hooks). The
client socket is 127.0.0.1:3343 (re/lobby_protocol.md 1.1).

The two captures are identical except for the open nonce (byte 12:
0xac original, 0x88 ours; `rand()` in `CLMOpenConnection`, not seeded by
`--seed`) and the times.

Datagram 1 (40 bytes), the guaranteed block 1 (re/lobby_protocol.md 2.2,
3.4 step 1):

    02 00 08 00  01 00 00 00                    MessageId(1)
    ff 00 08 00  ac 00 00 00                    OpenConnection(nonce 0xac)
    11 00 10 00  a0 00 00 00 04 00 00 00 01 00 00 00
                                                CheckFileVersion(version 160, edition 4, language 1)
    01 00 08 00  01 00 00 00                    MinMissingAcknowledge(1)

- version 160 = `g_versionNumber` (version x 100); edition 4 =
  `g_gfxGroupSet` (4 = Mission CD and Plus add-on found, ReadSettings
  0x40d700); third dword 1 = GameConfig +0x28 (named "language" in
  re/lobby_protocol.md, meaning inferred).
- A `MinMissingAcknowledge(1)` is appended even to the first block (the
  "fresh acks" of 2.5; with nothing received the ack list itself is
  empty and left out).

Timing seen (both builds the same):

- block 1 sent 10 times, about every 515 ms (t = 19.5 .. 24.1 s);
- then, about every 5.1 s, a 16-byte block `MessageId(1)` +
  `MinMissingAcknowledge(1)`: the ack/keepalive block of 2.5 (last sent
  id 1, no ids to acknowledge); block 1 itself is not resent any more.

This does not match the resend delays 750/1500/3000/5000/5000 ms read
from the table at 0x65d498 (re/lobby_protocol.md 2.5): open question for
step 2 (the delays may count protocol updates, or the connection may give
up the open after 10 tries).

## check_lobby_chat.difflog (2026-12-09)

The server's `-diff` log of `tools/check_lobby.py` with the original
client (`--lobby-logon s3retest --lobby-chat "Hello from s3re"`, server
on free ports 60322/60323, `-seed 1`): index role (version check, server
list, close) and lobby role (logon, zones page, zone 100, channel 1000,
the leaves the client sends on the way, the chat line). Our build's log
of the same run was byte-identical, block numbers included. No secrets
(passwords and serials are masked by the server).
