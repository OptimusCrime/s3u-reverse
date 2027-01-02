# Running s3lobby, the server for real players

`s3lobby` is one program with three roles: the **index** (the address the game asks first), the
**lobby** (accounts, channels, chat, the games list) and the **relay** (games of our own network
layer between players who can't reach each other; `docs/network_layer.md`). It needs no other
file; it writes two, the accounts and its key. The test equipment for our checks is another program
(`README.md`).

**It has not been hosted anywhere yet.** The systemd unit and the Dockerfile in `deploy/` are
examples nobody has run.

## Build

`python tools/lobby_server/build.py` makes the programs for Windows, Linux and macOS in
`bin/release/`.

## Start

```sh
s3lobby example-config > s3lobby.json   # every setting with its default
s3lobby -config s3lobby.json check
s3lobby -config s3lobby.json fingerprint   # what the players need, makes the key the first time
s3lobby -config s3lobby.json            # Ctrl+C or SIGTERM ends it
```

Without a configuration it serves this computer only. For others:

```json
{
  "index": "0.0.0.0:3344",
  "lobby": "0.0.0.0:3345",
  "relay": "0.0.0.0:3346",
  "public_address": "lobby.example.org",
  "name": "Our lobby",
  "admins": ["YourName"]
}
```

What the file leaves out has its default; a setting it doesn't know is an error. An empty
address (`"relay": ""`) turns a role off.

| Port | | For |
|---|---|---|
| 3344 | TCP | index; the game's default for a lobby server |
| 3345 | TCP | lobby |
| 3346 | TCP | relay |
| 3350 | TCP, this computer only | status |

`public_address` must be how the players reach the server (an IPv4 address or a name with
one). The server gives it to the game twice: as the lobby's address and as the address of
every player in a channel (there as a number, looked up at the
start: restart after the address changed).

## The key

Everything except the status page is encrypted (TLS 1.3). At the first start the server makes a key and keeps it in
`server_key.pem` next to the configuration (`key_file`), readable for its own user only; the log and `fingerprint` show the key's
**fingerprint**, 52 letters and digits. The players enter it behind the address: that is how their program knows that it talks to your server and not
to somebody in between. Give it to them on another way than the one it protects (not in the lobby).

- **Keep a copy of the key and keep it secret.** Without it the server has a new fingerprint, and every player's program refuses it
  until the new one is entered. Who has it can pretend to be your server.
- To change it: stop the server, delete the file, start it again, tell the players the new fingerprint.
- There is no certificate to renew and no domain name needed.

**What the players do:** only our program can use this server; the original game talks unencrypted UDP, which `s3lobby`
doesn't answer. Every player runs once, in the game's folder,

```sh
s3re --settings LobbyServer=HOST#FINGERPRINT    # HOST:PORT#FINGERPRINT when it isn't 3344
s3re --settings NetworkRelay=HOST#FINGERPRINT   # HOST:PORT#FINGERPRINT when it isn't 3346; none: without a relay again
s3re --settings NetworkRelayKey=TEXT       # only when the configuration has a relay_key
```

or starts the game with `--lobby-server` and `--network-relay` and the same addresses for one time (quotes around the address: `#` begins a
comment in some shells). Without `#FINGERPRINT` the connection is encrypted, but nobody has checked whose it is; `s3re.log` says so, and
which fingerprint the server had (`docs/network_layer.md`, "Encryption").

## Accounts

- `registration`: `game` (default: the game's "create player" dialog), `first-logon` (an unknown
  name makes an account with the first logon; easy, but a misspelt name is a new account) or
  `closed` (only you: `s3lobby -config FILE account add NAME`).
- `account list`, `account password NAME`, `account remove NAME`: while the server is stopped.
  Passwords are read from the input, never from the command line.
- Players change their password with `/password OLD NEW` in a channel.
- Names are 2 to 20 characters; two names that differ only in upper and lower case are the same.
- A second logon with the right password ends the first one.
- **There is no way back to a forgotten password** except `account password`: the game sends no
  e-mail address.

`bans.txt` (next to the configuration; read again within 10 seconds after a change, players
online are removed):

```
name Somebody
ip 192.0.2.7            # or a network: 192.0.2.0/24
name Other until 2027-01-31
```

## In the channels

`/help`, `/who`, `/tell NAME: text`, `/password OLD NEW`; for `admins` also `/kick NAME` and
`/announce TEXT`. `/ignore` and `/unignore` are the game's own.

The lines go through the server: it works behind home routers and nobody learns another player's address. But the game's own whisper (`/w`) works only
with two people in the channel (nothing in it says for whom it is; `/tell` always works).

**A game without the relay** is direct: who joins it connects to the host's IP address, and the host's ports must be open. Only the relay avoids both.

## Privacy

- Passwords, chat and games through the relay are encrypted on their way. You could read them on the server: tell the
  players to use a password they use nowhere else.
- The file holds, for each account: number, name, salted PBKDF2-SHA256 hash of the password (600,000
  rounds), the day it was made and the day it was last used.
- **The game's serial number is not sent.** If a program sends one all the same, the server drops it while reading the message;
  `TestLogonAndAccounts` looks for it in every file and in the log.
- The log holds player numbers and events; no names, chat, passwords or IP addresses.
- The relay's operator could read the games' messages: they are encrypted only on their way to it and from it.

## Watching it

`http://127.0.0.1:3350/health` answers `ok`, or 503 when a role hangs; `/stats` shows players,
games, connections and what was turned away as JSON. The log goes to the standard output
(`log_level`: `error`, `warn`, `info`, `debug`).

**Stopping and updating:** at SIGTERM or Ctrl+C the players in channels read an announcement, `stop_seconds`
later the connections are closed and the accounts saved. A running game between players goes on
without the lobby; **a game through the relay ends with it.** The accounts are also saved
two seconds after a change, to a new file that then replaces the old one. A backup is a copy of that file and of the key.

## Limits

`limits` in the configuration; defaults for a few hundred players. Those per IP address count everybody behind
one home router together: 16 lobby connections, 200 messages a second, 20 failed logons and 5
new accounts an hour, 64 relay connections (8 players of one game in one house need 64). The
relay needs two connections for each pair of players, so allow enough open files
(`LimitNOFILE`).

## Load test

`go run ./cmd/loadtest -index 127.0.0.1:3344 -key FINGERPRINT -players 300` against a server on the same computer
whose limits allow it (`connections_per_ip`, `new_accounts_per_ip_and_hour`,
`players_per_channel`, `packets_per_second_per_ip`). It makes accounts: use a configuration of its
own. `-loss 0.1` loses a tenth of the datagrams. On a computer busy with something else the numbers mean little.
