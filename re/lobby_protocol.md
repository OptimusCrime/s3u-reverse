# The Blue Byte lobby protocol (as the S3.EXE client speaks it)

What a replacement lobby server has to implement so that the original
`S3.EXE` (and our hooked build) can log on, chat, and create and join
games. Everything here comes from the client side: our reimplemented and
verified functions (`src/s3re/game/net/`, `src/s3re/game/ui/lobby_*.cpp`,
`re/functions.csv`, original sources `Dirk\protocol.cpp`, `Dirk\Lobby.cpp`,
`Dirk\lobbyclient.cpp`, `Dirk\LobbyManager.cpp`, `Dirk\LobbyDialogs.cpp`,
`Dirk\MenuShared.cpp`, `Dirk\MenuNetThread.cpp`). No server code and no
traffic captures exist, so the server's side is inferred from what the
client accepts.

Confidence marks used below:

- **[V]** read from code we reimplemented and verified (the client does
  exactly this);
- **[I]** inferred from the client code (what a server must do for the
  client to accept it), not tested against a server;
- **[G]** a guess (naming, meaning of a field).

This is the original's protocol, which our test server (`tools/lobby_server/server`) speaks. Between our
program and `s3lobby` the same datagrams go through TLS over TCP since 2027-01-02, and the logon differs:
`docs/network_layer.md`, "Encryption".

All integers are little-endian. "abs N" means byte offset N from the start
of a message, the 4-byte header included.

---

## 1. Finding and connecting to the lobby

### 1.1 Transport

| Fact | Where | Conf. |
|---|---|---|
| Everything lobby-related is **UDP** (`socket(AF_INET, SOCK_DGRAM, 0)`), no TCP. | `Lobby::CUDPSession::Open` 0x5ee280 | V |
| WinSock 1.1 through `wsock32.dll` loaded at run time (`LoadLibraryA`, 17 entry points: socket, bind, getsockname, htonl, htons, inet_addr, ntohs, inet_ntoa, WSAGetLastError, gethostbyname, WSAStartup, WSACleanup, closesocket, shutdown, sendto, recvfrom, select). | `CWinsockLoader` 0x5ec550, globals 0x7e8c28..0x7e8c6c | V |
| One socket per lobby session, bound to `INADDR_ANY` on **local port 3343**, or the next free port upward (on `WSAEADDRINUSE` it tries port+1). Another bind error: the session is marked "connection lost" (`LOB: Fehler beim SocketInit %i`). | `CLobbySession::CLobbySession` 0x5c4930 | V |
| The same socket talks to the index server, the lobby server and directly to **other players** (chat, private chats). | 0x5c4930, `SendChatMessage` 0x5c62b0 | V |
| Datagrams are sent with `sendto` to the peer's address; replies are matched by source address (`recvfrom`; the peer key is a `CSocketAddress*` from the session's sorted sender list, compared by family, port and IPv4). A server must answer from the address/port the client sent to. | `CUDPSession::SendTo` 0x5ee580, `Receive` 0x5ee5d0, `AddSender` 0x5ee8a0 | V / I |
| Receive buffer 64 KB; a block (datagram) is at most 0xffff bytes (`data.Length () <= USHRT_MAX`). | `CHelperThread::OnIdle` 0x5c4520, `CLMMessageBlock::GetSize` 0x601550 | V |
| A worker thread (`LobbyClient::priv::CHelperThread`, priority 2) waits up to 500 ms for data (`select`), then, under the session lock, receives and handles all pending datagrams (`CLobbyProtocol::ReceiveData` 0x6075b0) and runs the protocol timers (`CLobbyProtocol::UpdatePlayers` 0x607390). A socket error ends the thread and reports "connection lost". | 0x5c4520, 0x5c44f0/0x5c4510 | V |
| A packet-loss simulation exists but never triggers (`rand() < 40000`); its log is "Dropped %u bytes to %s". | `CLobbySession::vf00_sub48` 0x5cbad0 | V |

### 1.2 Where the server address comes from

The client knows only **index servers**; the index server tells it the
lobby servers.

| Step | Detail | Where | Conf. |
|---|---|---|---|
| Index server list | At startup `GameConfig::ReadSettings` reads the **value names** (not the data) of `HKLM\Software\BlueByte\Siedler3\1.0\Index Server` (static string 0x7a7fa8 = base key 0x7a7fc8 + `\Index Server`); each name is one `host:port` text. On 64-bit Windows the 32-bit game sees `HKLM\SOFTWARE\WOW6432Node\BlueByte\Siedler3\1.0\Index Server`. | 0x40d700 step 4 | V |
| Default | With no values (or no key), the one entry `siedler3svr.bluebyte.de:3344` (static string 0x7a7c98). | 0x40d700 step 5 | V |
| Parsing | `CSocketAddress(const string&)` splits at `:`; port = `atoi`; address = `inet_addr(host)`; if that is `INADDR_NONE` the host name is kept and resolved later with `gethostbyname` (`CSocketAddress::Resolve` 0x5ed710) when the address is first used. | 0x5eca70, 0x5ed710 | V |
| Into the client | `CLobbyClient::CLobbyClient` 0x5dc870 parses every text into its address vector (+8); `NewSession` 0x5dcbd0 hands it to the session (`SetVector60` 0x5c5040, session +0x60). | | V |
| Lobby servers | Come from the index server's answer to `CLMGetLobbyServerList` (id 5): message id 6, a list of (address text `host:port`, display name). `GetLobbyServerNames` 0x5dccb0 gives the sorted names; the logon dialog takes the **first** name and logs on to every listed address with that name. | 0x5c5730, 0x5e1710, 0x5dd090, `CLogonStatusDialog::OnPoll` 0x43adb0 | V |

**Redirecting the client to localhost** (no patching needed) [I]:

1. *hosts file*: `127.0.0.1 siedler3svr.bluebyte.de` (resolved with
   `gethostbyname`, which reads the hosts file). The server then listens
   on UDP 3344.
2. *registry*: create the key above and add a value whose **name** is
   e.g. `127.0.0.1:3344` (any type, data ignored). This replaces the
   default entry; read once at game start. Needs admin rights (HKLM).
3. The lobby server addresses are whatever our index server returns in
   message 6, so they can be `127.0.0.1:<port>`.

Port notes [I]: the client takes 3343 (then 3344, 3345, ... if taken). A
server on the same machine should bind 3344 before the clients start; a
second client then gets 3345 (3343 is the first one's). Use a different
port (or address) for the lobby role than for the index role, so the
client's per-address protocol state does not collide when it closes the
index connection and opens the lobby connection (see 2.6).

Resolve failures: `GetPatchInfos` resolves every index server first;
`WSAHOST_NOT_FOUND`/`WSATRY_AGAIN` give lobby client error 6 (text
0x90066), other socket errors error 7 (text 0x900b2) [V, 0x5c50a0,
0x43adb0].

### 1.3 Patches over FTP (only if the index server asks for it)

| Fact | Where | Conf. |
|---|---|---|
| The index server's answer to `CLMCheckFileVersion` either is a result (id 9, code 9 = up to date; code 8 = refused) or message 18 with three lists: FTP server URLs, then (file name, dword) pairs, and a dword that, when non-zero, makes the logon dialog offer a download (text 0x90064, yes/no). | `CLobbySession::vf29_sub48` 0x5ccc50, `OnResult` 0x5cd820, readers 0x5e8640/0x5e8a40/0x5e9220, 0x43adb0 | V |
| Download: `CDownloadDialog` 0x43cad0 starts `Menus::priv::CFTPThread` 0x464a10 with the **first** URL; host = `url.substr(6, ...)` after `ftp://`, path = the rest. | 0x464a10 | V |
| FTP via **WinINet** loaded at run time (`CWininetLoader`; `InternetOpen("Siedler3")`, `FTPConnect` port 21, `FtpGetFileA`). Anonymous, except for one hard-coded patch server (IP text 0x69c128, user 0x69c0e0, password right after it), which gets a login. | `CFTPThread::Main` 0x465520, `framework/win32_internet.cpp` | V |
| Files go to `<game>\Patches\<file>`; each is registered under `HKLM\...\Patches\<n>` (`FileName`, `Installed`=0, `Version`=the dword of its entry; `PatchId` counter). The game runs registered patches at the next start (`PATCH: Starte Patch`, switch `-nopatch` skips them). | 0x465520 | V |
| Lobby banners also come over FTP (`CFTPThread` 0x464df0, file `Banner\Banner.png`), from the image list of a group (message 28). | `CLobbyDialog::ShowServerInfo` 0x448d20 | V |
| Failure: a WinINet error (`CHResult`) is caught, stored as the thread's error/status text, and the download ends; `RunDownloadDialog` 0x43bed0 closes the logon dialog (Close(11) after success, else Close(1)). No retry. | | V |

**A replacement server must never announce patches** (it would make
clients download and later execute files): answer `CLMCheckFileVersion`
with result code 9, or with message 18 whose dword at abs 4 is 0. [I]
(Our server's `-patch` does announce them, for the FTP check only, which
runs the game with `--ftp-dir`: the download is redirected and its
registration refused; docs/history/runtime_checks_until_2026-12.md "FTP runs".)

Seen in the FTP runs (2026-12-11, `tools/check_lobby.py --patch` /
`--banner`, our server's FTP role; the original and ours identical) [V]:

- WinINet's FTP client (`InternetOpenA("Siedler3", PRECONFIG)`,
  `InternetConnectA(host, 21, null user)`) logs on as `anonymous` and per
  file sends `TYPE I`, `PORT` (active mode: the game's flags have no
  INTERNET_FLAG_PASSIVE), `SIZE <path>`, `RETR <path>`; the session ends
  when the thread closes the handles. Remote path = the URL's path +
  the file name (`/patches/s3re-test-patch.txt`).
- Patch download: the logon status dialog asks (two-button box), yes
  starts the CDownloadDialog; CFTPThread::Main checks the folder with
  SetCurrentDirectoryA (fails: CreateDirectoryA), downloads the first
  file, then opens `Software\BlueByte\Siedler3\1.0\Patches` under
  HKLM for the registration. Refused there (the check's tooling), the
  CHResult ends the loop (the second file is never fetched), the dialog
  shows its error box and the logon status dialog closes with Close(1):
  the logon dialog again.
- Banner: the server page group (1) with flag 0x4000000 makes the client
  send `GetImageList(1)` at the join; the last image of the answer is the
  banner. The lobby dialog downloads it (FtpGetFileA to
  `<game>\Banner\Banner.png`, flags 0x4000002) and loads it once the
  thread has ended without error (CloseDownloadDialog 0x448960). Each
  later visit of the server page with a new image id downloads and loads
  again, into the same file (PaintLib's CFileSource::Close 0x5a9de0
  passes the read cursor, not the view's base, to UnmapViewOfFile, which
  still unmaps the view that contains it, so the file is free again). A
  download that fails (e.g. FTP 550 for a missing file) leaves the
  dialog's thread (+0x5e6c) in place with its error (seen: done 1, error
  0x80072ee3 = ERROR_INTERNET_EXTENDED_ERROR, status the server's "550"
  lines), so no later banner is downloaded in that run; FtpGetFileA then
  also deletes the local file it had created, so the old Banner.png is
  gone (the decoded surface stays).

---

## 2. Framing: `Lobby::CLobbyProtocol`

### 2.1 Message

A message (`Lobby::CLMGeneric`, a `CMemoryBlock` of bytes) [V,
`lobby_memory_block.cpp`, `protocol_messages.cpp`]:

| abs | size | field |
|---|---|---|
| 0 | 1 | message id |
| 1 | 1 | 0 |
| 2 | 2 | total size of the message **including** this header (>= 4) |
| 4 | n | payload |

Payload primitives: `dword` (4 bytes LE); `string` = bytes + terminating
zero (`WriteString` 0x602830, `ReadString` 0x602af0); a "text list" = dword
count + that many strings (`ReadTextList` 0x602e40); a "dword list" = the
rest of the payload as dwords (`ReadDwordList` 0x603580; length must be a
multiple of 4); a "sized block" = dword n + n bytes (0x5e3c90). Reads are
bounds-checked; a violation throws `CDataError` (see 2.7).

Sizes are checked on many server messages (`GetSize () == ...` /
`> ...`, texts at 0x7a23b8..0x7a2750; table in `lobby_message_fields.cpp`).

### 2.2 Block = datagram

One UDP datagram is one `CLMMessageBlock`: messages concatenated, nothing
else (no magic, no length prefix, **no checksum, no encryption or
obfuscation** anywhere in this path). [V, `GetMessages` 0x601810,
`CLMMessageBlock` 0x601370/0x601400]

- **Guaranteed block:** the first message is `CLMMessageId` (id 2,
  payload one dword = the block's sequence number, starting at 1 per
  connection). Id-2 messages are dropped from the delivered list.
- **Unguaranteed block:** no id-2 message first (`FirstMessageId` 0x601d70
  returns 0). Used for chat between players (`SendMessage(..., direct=1)`)
  and for acknowledgement blocks' contents.

Example, the client's first datagram to an index server (block 1):

```
02 00 08 00  01 00 00 00                 CLMMessageId(1)
FF 00 08 00  nn 00 00 00                 CLMOpenConnection(nonce 1..255)
11 00 10 00  vv vv vv vv gg gg gg gg ll ll ll ll   CLMCheckFileVersion
```

### 2.3 Protocol messages (ids 0, 1, 2, 3, 254, 255)

Handled by `CLobbyProtocol::HandleBlockMessages` 0x6079d0 before any lobby
dispatch [V]:

| id | class | payload | meaning |
|---|---|---|---|
| 0 | `CLMAcknowledgeMessages` | dword list: block ids received | each id -> `CPlayerProtocol::ReceivedAcknowledge` 0x6051d0 (drops it from the resend set). Refused from an unknown peer. |
| 1 | `CLMMinMissingAcknowledge` | dword v (absent when 0 on send; the receiver requires exactly one dword) | "you may forget acks below v": after the block, `AcknowledgeUpTo(v)` 0x605d90 removes ids < v from the ids still to be acknowledged. |
| 2 | `CLMMessageId` | dword block id | sequence number (see 2.2). |
| 3 | `CLMCloseConnection` | none | `ReceivedCloseConnection` 0x606050 (state open -> closing). Refused from an unknown peer. |
| 254 | `CLMAdjustConnectionTimeout` | dword ms | the receiver's handler slot 6 (a no-op on the client, `NoOp_ret8` 0x45c380); the sender sets its own timeout (`AdjustConnectionTimeout` 0x606580). |
| 255 | `CLMOpenConnection` | dword nonce | must be in a block with id 1 (`iMsgId == 1`, else data error). From an unknown peer: the peer is created and answered (`OnOpenConnection` 0x609600 -> `CPlayerProtocol::Answer` 0x6045c0). |

### 2.4 Connection states (`Lobby::priv::CPlayerProtocol`, 0x2ac bytes, state at +0x278)

[V, `protocol_player_state.cpp`, `protocol_players.cpp`]

| state | meaning |
|---|---|
| 0 | new / reset (closed-or-idle) |
| 1 | we opened: `Open` 0x604420 queued `CLMOpenConnection(nonce)`; waiting for the peer's |
| 2 | we answered an incoming open (queued our own `CLMOpenConnection`) |
| 3 | open |
| 4 | peer asked to close |
| 5 | we asked to close (`Close` 0x604790 queued `CLMCloseConnection`) |
| 6 | close handshake done |
| 7 | timed out |
| 8 | closed after a data error (`SetClosed` 0x604780) |

- Nonce: `rand() % 255 + 1` at each reset (+0x2a0). A peer's
  `CLMOpenConnection` with a *different* nonce while open means "peer
  restarted": the connection is reset and re-answered
  (`ReceivedOpenConnection` 0x605e90 throws `CReparseError` so the block
  is parsed again).
- Client opening (state 1): the first block it accepts from the peer must
  have id 1 (`ReceiveBlock` 0x605970); the peer's `CLMOpenConnection` in it
  moves it to state 3.
- Answering side (state 2) moves to 3 when its block 1 is acknowledged
  (`ReceivedAcknowledge`).
- States 0, 7, 8 count as closed-or-idle: `UpdatePlayers` removes the peer
  and calls the handler's `OnConnectionClosed(peer, 1, kind)` (kind 1 =
  timeout, 2 = error, 0 = clean close).

### 2.5 Sending, acks, resends, keepalive

[V, `CPlayerProtocol::Update` 0x6049c0, `SendQueuedMessages` 0x604ff0,
`SendAcknowledgements` 0x604e70, tables 0x65d47c / 0x65d498]

- Guaranteed messages are **queued** (`CPlayerProtocol::Send` 0x6051a0,
  states 1..4 only) and packed into one block per update: `[MsgId(n)]`
  + all queued messages, n = previous + 1. So the client's open, its first
  request and anything else queued in the same 250 ms go out together.
- The block is kept until acknowledged; resend delays by resend count:
  **750, 1500, 3000, 5000, 5000 ms** (0x65d498). Resent blocks carry fresh
  acks appended (`CLMAcknowledgeMessages` + `CLMMinMissingAcknowledge`).
- The update runs every **250 ms** per peer (the 250 passed to
  `CLobbyProtocol` by 0x5c4930 -> +0x250), driven by the helper thread
  (so at worst every ~500 ms).
- Acknowledgements: a separate block `[MsgId(last sent id, not
  incremented)][CLMAcknowledgeMessages(ids received)][CLMMinMissingAcknowledge(acked+1)]`,
  sent when there is something to acknowledge or, when idle, every 5000 ms
  at the latest. A block of only ids 0 and 1 is not sequenced on receipt.
  This ack block is the **keepalive**.
- Receive side: blocks are taken in sequence (`TakeInSequence` 0x605a40);
  out-of-order blocks are held (+0x1a4 dictionary) and delivered when the
  gap closes; duplicates (id <= last taken) are acknowledged again but not
  delivered.
- Timeout: idle steps by time since the last block received from the
  peer: 750, 2000, 5000, 15000, 30000, 60000 ms (0x65d47c); after the
  last, at **60000 ms** (+0x2a8, default) the peer goes to state 7.
  `AdjustConnectionTimeout` (sent as id 254) changes it, e.g. to 600000 ms
  while a game runs (`CLobbyManager::UnlinkGameGroups` 0x454c20 ->
  `CLobbyClient::AdjustConnectionTimeout`).

**What a server needs** [I]: per client address a mirror of this state
machine: answer block 1 with its own `CLMOpenConnection`, number its own
guaranteed blocks from 1, acknowledge every guaranteed block it receives
(ids in `CLMAcknowledgeMessages`), resend its own unacknowledged blocks,
and send something (an ack block is enough) to each client at least every
few seconds so the client's 60 s timeout never fires.

### 2.6 Statistics and closing

`CLobbyProtocol` counts bytes and messages per message id (+0x4c / +0x450
arrays) [V, 0x606ff0]; nothing is sent from them. Closing is a
`CLMCloseConnection` in a guaranteed block, answered by the other side's
`CLMCloseConnection` (states 3 -> 5 -> 6 / 3 -> 4 -> 6) [V]. A peer that
never answers just times out on the client.

### 2.7 Errors

[V, `ReceiveData` 0x6075b0]

- `CDataError` (any failed ASSERT/size check, an unexpected message id,
  a handler's `ASSERT(lpFrom == lpServer)`): logged; a known peer is set to
  state 8 (closed). For the lobby server connection that means "connection
  lost" for the user. **A server that sends a message the client does not
  expect loses the client.**
- `CSyncError` (e.g. a group or private chat the message refers to is not
  known yet, `ASSERT(index != -1)` through `ThrowSyncError` 0x600170): the
  rest of the block is **held back** and re-delivered later
  (`HoldBackMessagesFrom` 0x605600). Order matters but is forgiving.
- Other exceptions pass up and end the helper thread.

---

## 3. The message catalogue

Lobby messages are dispatched by `Lobby::CLMMessageHandler::Dispatch`
0x5eec50: ids 4..38 (except 19) go to the handler slot in the table at
0x5eeed4 (`kHandlerSlots` in `lobby_message_handler.cpp`); every other id
is `OnInvalidMessage` 0x603c20 (data error). The client's handler
(`LobbyClient::priv::CLobbySession`, base at +0x48, vtable 0x65d01c)
overrides 22 slots; a message whose slot is not overridden hits the base
class's `ASSERT(false)` (data error). Checked against the vtables at
0x65d01c / 0x65d108. [V]

Most server messages require `sender == lpServer` (session +0x58, the
connection that answered the logon); exceptions noted.

### 3.1 Messages the client sends

| id | class (ctor) | payload, in order | sent by | to | Conf. |
|---|---|---|---|---|---|
| 5 | `CLMGetLobbyServerList` (0x5e16f0) | none | `CLobbySession::GetLobbyServer` 0x5c5730 | index server | V |
| 7 | `CLMLogon` (0x5e1d50) | dword **14**; string name; string password; dword flags; string serial | `CLobbySession::Logon` 0x5c5c10 | every address of the chosen lobby server | V |
| 9 | `CLMResult` (0x5e1dd0) | dword code (100 accept / 101 refuse); dword partner's player id | `AnswerPrivateChat` 0x5ca210 | the peer asking for a private chat | V |
| 10 | `CLMLogout` (0x5e22d0) | none | `CLobbySession::Logout` 0x5c5e80 | lobby server | V |
| 12 | `CLMAddPlayerToGroup` (0x5e4e10) | dword group id; dword own player id; sockaddr_in (16); string name; string password | `JoinGroup` 0x5ca430 (seen 2026-12-09: address `0.0.0.0:3343`, the name **empty** in every join of the lobby dialog's zone and channel steps) | lobby server | V |
| 13 | `CLMRemovePlayerFromGroup` (0x5e7af0) | dword group id; dword player id | `LeaveGroup` 0x5ca5e0 | lobby server | V |
| 15 | `CLMAddGroupToGroup` (0x5e2d60) | dword a; dword b; dword flags; dword d; string t3; string t2; string t1; [if flags & 0x400: group record, 0x2c bytes] | `CreateGroup` 0x5cab50 (a = its "group" argument, b = its "parent", flags 0; `StartGame` 0x455340 passes the option group 30+k as a and the game as b); `CreateGameGroup` uses id 32 with a = the zone, b = -1; `OpenPrivateChat` 0x5cb0b0 (to a peer, a = group, b = 0). Read together with the server's 15/16 (abs 4 = parent): dword a is the container, dword b the group put into it | server / peer | V (semantics G) |
| 16 | `CLMRemoveGroupFromGroup` (0x5e4900) | dword group id; dword parent id | `RemoveGroup` 0x5caf60 | lobby server | V |
| 17 | `CLMCheckFileVersion` (0x5e8380) | dword version (`g_versionNumber` 0x6970f0, version x100); dword edition (`g_gfxGroupSet` 0x7a7ff8); dword language (`GameConfig` +0x28) | `GetPatchInfos` 0x5c50a0 | every index server | V (meaning of 2nd/3rd: I) |
| 22 | `CLMGetTextMessage` (0x5ea2c0) | dword text id | `GetTextMessage` 0x5cb4d0 | lobby server | V |
| 25 | `CLMUpdateGroup` (0x5ea320) | dword group id; dword b; dword c; dword d; string t1; string t2; string t3; group record (0x2c, always); dword n; n bytes | `UpdateGroup` 0x5caa90 (e.g. b = 0x50 / 12 from the lobby manager) | lobby server | V |
| 29 | `CLMGetImageList` (0x5ebf50) | dword group id | `OnAddGroupToGroup` when flags & 0x4000000 | lobby server | V |
| 30 | `CLMChatMessage2` (0x5e2ad0) | dword group id (0 private); dword own player id; dword flags (0, 1 whisper); string text | `SendChatMessage` 0x5c62b0, `SendPrivateChatMessage` 0x5c9f60, `/WHISPER` | **each other player directly** (unguaranteed) | V |
| 31 | `CLMGameStatus` (0x5ec280) | dword group id; dword flags; dword winner; dword tick; string map name; dword n; n x 6 dwords (see 4.3) | `SendGameStatus` 0x5cb000 | lobby server | V |
| 32 | `CLMAddGroupToGroup2` (0x5e3b40) | as 15, with a 0x34-byte group entry; [if flags & 0x40000: dword n + n bytes] | `CreateGameGroup` 0x5ca7d0 | lobby server | V |
| 34 | `CLMChatCommand` (0x5e2c80) | dword group id; dword c; string text | `RunChatCommand` 0x5c67a0 (any `/command` that is not IGNORE, UNIGNORE, CHATLOG, WHISPER, W, MSG) | lobby server | V |
| 254 | `CLMAdjustConnectionTimeout` | dword ms | `AdjustPlayerTimeout` 0x6091c0 | lobby server | V |

The client also sends protocol messages 0, 1, 2, 3, 255 (section 2).

**Group record** (`Lobby::CGroupInfo` 0x2c bytes on the wire, `CGroupEntry`
0x34) [V, `lobby_socket_address.cpp`, `lobby_message_fields.cpp`]:

| off | size | field |
|---|---|---|
| 0 | 16 | sockaddr_in (family 2, port BE, IPv4, 8 bytes zero padding) |
| 16 | 16 | GUID (for a game: the DirectPlay session instance GUID) |
| 32 | 4 | dword (+0x34): game version `g_versionNumber` for a game group |
| 36 | 4 | dword (+0x38): build info dword 0x7a8000 |
| 40 | 4 | dword (+0x3c): build info dword 0x7a8004 |
| 44 | 4 | (entry only, +0x40) |
| 48 | 4 | (entry only, +0x44) |

`CreateGameGroup` (via `CLobbyManager::HostGame` 0x454780) sends: a =
parent zone/channel id, b = -1 (new group), flags 0x840401, texts (game
name, "", ""), d, the entry (own player's address, session GUID, version,
build, ...) and the game description (`CLMGameDescription` 0x4504e0) as the
sized block. `CLobbyManager::CreateChatGroup` 0x4542c0 uses flags 0x300073 /
0x301073 (password) instead. [V]

Note on addresses [I]: the own player's address the client puts into
records is its **own socket's address from `getsockname`**, i.e.
`0.0.0.0:3343` (bound to `INADDR_ANY`; `OnMessage14` 0x5d7300 copies the
session's address). A server must replace it with the address it sees the
client's datagrams come from before passing it on, or other clients will
chat to, and DirectPlay-connect to, 0.0.0.0.

### 3.2 Messages the client handles

| id | slot | class (server's) | handler | payload (abs offsets) | effect | Conf. |
|---|---|---|---|---|---|---|
| 6 | 22 | `CLMLobbyServerList` | `vf22_sub48` 0x5cd310 | from abs 4 to the end: pairs (string address `host:port`, string name) | the lobby server list; requires a pending `GetLobbyServer` and an idle connection (`CheckIdle`); then the client closes **all** its connections (index servers) | V |
| 9 | 30 | `CLMResult` | `OnResult` 0x5cd820 | abs 4 dword code; abs 8 dword value (size == 12) | see 3.3 | V |
| 11 | 15 | `CLMMessage11` | `OnChatMessage` 0x5d0800 | abs 4 group id (0 = private); abs 8 player id; abs 12 string text | chat line (from any sender; the group must be joined and contain the player, else sync error) | V |
| 12 | 9 | `CLMAddPlayerToGroup` | `vf09_sub48` 0x5d5990 | abs 4 group id; abs 8 player id; abs 12 sockaddr (16); abs 0x1c string name | player joins a joined group (its list +0x9c) | V |
| 13 | 28 | `CLMRemovePlayerFromGroup` | `OnRemovePlayerFromGroup` 0x5d6af0 | abs 4 group id; abs 8 player id (size == 12) | player leaves; private chats with them in that group close; if it is the own player: the group is dropped | V |
| 14 | 32 | `CLMMessage14` | `OnMessage14` 0x5d7300 | abs 4 own player id (size == 8) | creates the session's **own player** (must happen once per logon: `ASSERT(lpPlayer == NULL)`) | V |
| 15 | 7 | `CLMAddGroupToGroup` | `OnAddGroupToGroup` 0x5d2790 | abs 4 parent id; abs 8 group id; abs 12 flags; abs 16 dword; abs 0x14 strings t1?, t2?, t3 (three); [flags & 0x400: group record 0x2c]; [flags & 0x40000: dword n, n bytes] | parent 0: a newly **joined** top-level group (must not be joined already); flags & 0x4000000: the client asks for its image list (29); status (2, 0, id). Parent != 0: a visible subgroup of a joined group. From a peer (not the server): a private chat request (group id must be 0) | V (field names G) |
| 16 | 27 | `CLMRemoveGroupFromGroup` | `vf27_sub48` 0x5d5360 | abs 4 parent id; abs 8 group id (size == 12) | subgroup removed from a joined group | V |
| 18 | 29 | `CLMMessage18` | `vf29_sub48` 0x5ccc50 | abs 4 dword (non-zero: patches offered); abs 8 n; n strings (FTP URLs); dword m; m x (string file, dword version) | patch info (index server only; sets result 102) | V |
| 20 | 35 | `CLMIdList` | `vf35_sub48` 0x5d7d60 | abs 4 group id; abs 8 n; n dwords (size == 12 + 4n) | the group's text ids (message board / server page entries), +0xd4 | V |
| 21 | 34 | `CLMMessage21` | `OnTextMessage` 0x5d8270 | abs 4 text id; abs 8 string text; dword n; n strings (arguments) | answer to `CLMGetTextMessage` (ignored unless the id is the one asked for) | V |
| 25 | 36 | `CLMUpdateGroup` | `vf36_sub48` 0x5d8a50 | as the client's id 25 | updates a visible subgroup wherever it is shown | V |
| 26 | 21 | (settings) | `vf21_sub48` 0x5d8580 | abs 4 group id (G); abs 8, 12, 16 three dwords | a visible group's +0x78 settings (bit 0 of the third: `GetFlag80`, e.g. game closed/full, text 0x900a6) | V (meaning G) |
| 27 | 31 | (server numbers) | `vf31_sub48` 0x5d96b0 | abs 4: six dwords | stored (+0x84) in every joined group with flag bit 0x80: the six numbers on the server page | V (meaning G) |
| 28 | 39 | `CLMImageList` | `vf39_sub48` 0x5d4e50 | abs 4 group id; abs 8 n; n x (dword id, dword, string name/URL) | the group's images; the last one is the banner (FTP URL) | V |
| 30 | 16 | `CLMChatMessage2` | `OnChatMessage2` 0x5d1610 | abs 4 group id; abs 8 player id; abs 12 flags; abs 16 string text | chat line from a player (normally peer-to-peer, any sender; private: the sender must be the chat partner) | V |
| 32 | 8 | `CLMAddGroupToGroup2` | `OnAddGroupToGroup2` 0x5d3b50 | as 15 with a 0x34-byte entry | as 15 (games) | V |
| 33 | 37 | `CLMMessage33` | `vf37_sub48` 0x5d9090 | as 25 with a 0x34-byte entry | another group update | V (meaning G) |
| 35 | 18 | `CLMMessage35` | `vf18_sub48` 0x5d2420 | abs 4, abs 8 two dwords; abs 12 n; n strings (the text-list reader starts at cursor 8 = abs 12) | chat command response: each text shown as a chat line from `[Server]` | V |
| 36 | 33 | `CLMMessage36` | `OnClanLogon` 0x5d7830 | abs 4 player id; abs 8 dword; abs 12 string | own player for a clan logon (`CLAN-logon: %i %s`); alternative to 14 | V |
| 37 | 10 | `CLMMessage37` | `vf10_sub48` 0x5d5f60 | as 12, then string t2, dword count, string t3 | player joins a group (richer record) | V (meaning G) |
| 38 | 11 | `CLMMessage38` | `vf11_sub48` 0x5d6520 | as 37, then dword count2 | the same with one more value | V (meaning G) |

Ids the client never accepts (base `ASSERT(false)` -> data error): 4, 5,
7, 8, 10, 17, 22, 23, 24, 29, 31, 34 (slots 26, 19, 23, 24, 25, 14, 20,
12, 13, 38, 40, 17); id 19 and ids 39..253 go to `OnInvalidMessage`. Ids
4, 8, 23, 24 are never sent by the client either (server-to-server or
unused) [G].

Text offsets of the three-text messages: the texts follow each other
directly (a getter's cursor is the previous texts' lengths + a constant);
the record, value and data fields follow the last text
(`lobby_message_fields.cpp`, "Fields after the texts") [V].

### 3.3 Result codes (`CLMResult`, id 9) [V, `OnResult` 0x5cd820, `CLogonStatusDialog::OnPoll` 0x43adb0]

| code | context | client effect |
|---|---|---|
| 9 | index server, answer to 17 | ok, no patch (`GetPatchInfos` succeeds with patch dword 0) |
| 8 | index server, answer to 17 | `GetPatchInfos` throws lobby client error 10 -> text 0x90065, logon aborted |
| 102 | lobby server, answer to 7 | **logon ok** (LogonRetval 0) |
| 1 | logon | LogonRetval 1 -> "LogonResult" fallback text 0x9006a |
| 2, 3 | logon | LogonRetval 4, 5 -> text 0x9009f (new-player logon) or 0x90069 |
| 5, 6 | logon | LogonRetval 6, 7 -> 0x9006a / 0x9009d |
| 7 | logon | LogonRetval 8 -> text 0x90017 (**invalid serial**); the stored serial is cleared |
| 103, 104, 105, 109 | logon | LogonRetval 9..12 -> 0x9009e, 0x900ee, 0x900f3, 0x90139 |
| 100 / 101 | from a peer: private chat accepted / refused (value: the chat's id) | status (4, 0 or 3, partner) |
| 10, 12 | group request (value: group id) | status (1, 4, id) / (1, 0, id): 12 = joined/created (the lobby manager adopts the id as its game/chat group), 10 = failed [G] |
| 98, 11 | (value: group id) | status (2, 6, id) / (2, 5, id): left a chat group (lobby manager goes back to the zone list) [G] |
| 106, 108 | answer to 31 | status (7, 3) / (7, 0): in game "Game status inconsistencies. Game not valid for ladder." 0x90149 / "Game status stored at the Lobby server." 0x90148 |
| other | | logged "Unknown result %i" |

After a logon or index result the client makes the sender its server
(+0x58) and closes its connections to the other servers it opened. Results
8/9 need a pending `GetPatchInfos`; logon results need a pending logon
(`ASSERT(LogonRetval == LogonPending)`), else data error.

### 3.4 Minimal logon sequence

What gets the original client from "Internet" to the lobby screen [I,
built from the [V] facts above]. `C` = client, `I` = index server, `L` =
lobby server (may be the same program on another port).

1. **C -> I**, block 1: `MsgId(1)`, `OpenConnection(nc)`,
   `CheckFileVersion(version, edition, language)`.
2. **I -> C**, block 1: `MsgId(1)`, `OpenConnection(ni)`, `Result(9, 0)`;
   plus acks for C's block 1 (`Ack([1])`, `MinMissingAck`), in this or a
   separate block.
3. **C -> I**, block 2: `GetLobbyServerList` (id 5).
4. **I -> C**, block 2: `LobbyServerList` (id 6): `"127.0.0.1:3345\0"`,
   `"Local\0"`. The client then sends `CloseConnection` (block 3); I
   answers with its own `CloseConnection` and acks.
5. **C -> L**, block 1: `MsgId(1)`, `OpenConnection(nc)`,
   `Logon(14, name, password, flags, serial)`.
6. **L -> C**, block 1: `MsgId(1)`, `OpenConnection(nl)`,
   `Result(102, 0)`, **then** `Message14(ownPlayerId)` (14 must come after
   the result: it requires the sender to be the server already, which the
   result sets). Plus acks.
7. The logon dialog closes (PostCommand 2); the lobby dialog opens. From
   now on L must keep acknowledging and keepalive-acking.

Then, when the user opens a zone page (buttons call
`CLobbyManager::ChangeState`; `EnterState` 0x451160 builds groups with
fixed ids and `SetGroup` 0x451120 sends `JoinGroup` = id 12): state 1
(server page) joins group 1, state 2 (zones) group 2 and the chosen zone,
state 3 a chat channel, state 4 (games) group 3 and the option groups
30..38 (`SetOptionMask` 0x457030), state 6 (message board) group 4 and the
theme group `MessageThemes<language>` (fallback `MessageThemesEnglish`),
state 5 the own game [V for the ids sent; the server's answer is I]:

- answer a join of group G with `AddGroupToGroup(parent 0, G, flags, ...)`
  (the client's list of joined groups), then `AddGroupToGroup(parent G,
  child, ...)` for each visible subgroup (zones, channels, games),
  `AddPlayerToGroup(G, id, address, name)` for each member including the
  client, and per group as needed: `IdList` (20), `ImageList` (28, after
  a 29 request), settings (26), server numbers (27, for groups with flag
  0x80). Messages for a group not joined yet are held back (sync error),
  not fatal.
- `GetTextMessage(id)` (22) -> `Message21(id, text, args)`.
- Chat (30) goes peer-to-peer; the server sees it only if it is itself
  listed as a group member. Server text to a channel: `Message35` (as an
  answer) or `Message11` from a player id that is in the group.
- `/command` text -> `ChatCommand` (34) -> answer `Message35`.

**Confirmed against our server (2026-12-09, `tools/check_lobby.py`, the
original and our build identical; server log in
`tools/lobby_server/README.md` terms)** [V for what the client sent and
accepted; the server's side is our choice where the client leaves room]:

- After the logon the client sends nothing but keepalives: the lobby
  manager starts "offline" in state 1 (`CLobbyManager::Start` with
  offline = 1 from `ConnectToLobby`), so **no group is joined until the
  user clicks a zone button**; the server page stays empty.
- Zones button (state 2): one block `RemovePlayerFromGroup(1, own)` (the
  state-1 group, never joined) + `JoinGroup(2)`. Our answer
  `AddGroupToGroup(0, 2, flags 0, d 0, "Zones", "", "")` +
  `AddGroupToGroup(2, 100, 0, 0, "s3re", "Test zone", "")` is accepted:
  the zone list shows the zone (first text = the name).
- A zone chosen (`OnRoomListCell`): `JoinGroup(100)`; answer
  `AddGroupToGroup(0, 100)` + `AddGroupToGroup(100, channel)` per channel:
  the channel list shows them.
- A channel joined (`JoinGroupAt`, state 3): one block
  `RemovePlayerFromGroup(100)`, `RemovePlayerFromGroup(2)`,
  `JoinGroup(1000)`. Answer: the two removals echoed (the client drops a
  group only on the server's 13 for its own player), then
  `AddGroupToGroup(0, 1000)` and `AddPlayerToGroup(1000, member)` for each
  member (the server's own member at its lobby address, the client itself
  at its observed address): the member list shows both, the chat page
  works. No `Result` was needed for any join (Result 12 would even make
  the manager leave the group again outside states 3/5,
  `TakeStatusMessage` 0x452510).
- Chat (`OnSendChat`): `ChatMessage2(1000, own id, 0, text)` in an
  **unguaranteed** block sent to each other member's address; with the
  server listed as a member it reaches the server on the lobby connection
  (no new connection is opened for that address).
- Not seen yet: `GetTextMessage`, `GetImageList` (no group of ours has
  the flags that ask for them), anything for groups 1, 3, 4, 30..38.

### 3.5 Creating and joining a game

[V for the client side, `lobby_manager_create_game.cpp`,
`lobby_dialog_join_game.cpp`, `menu_shared_requests.cpp`,
`net_session_open.cpp`, `menu_net_thread_open.cpp`]

- Host: creates a DirectPlay session (TCP/IP, see section 4), then
  `HostGame` -> `CreateGameGroup` (id 32, b = -1). The server creates the
  group, assigns an id, puts the **observed host address** into the
  record, adds the host as member, and answers so the client learns the id
  (probably `Result(12, newId)` -> status (1, 0, id) -> lobby state 5 adopts
  the group) [I/G]. Other clients see it as a subgroup (32) of the zone.
- Updates while waiting: `UpdateGroup` (25) with the game description;
  `CLobbyManager::StartGame` 0x455340 adds the game to option group
  30 + k (`CreateGroup`, id 15) and updates it.
- **Confirmed (2026-12-10, our server, `check_multiplayer.py --lobby`):**
  the host, in channel 1000, sends `AddGroupToGroup2(1000, -1, 0x840401,
  d 2, "<name>'s game", "", "", record, block)` with the record (its
  lobby socket's 0.0.0.0:port, the session GUID, version 160, the build
  info, +0x40 = 1, +0x44 = 1) and a 24-byte game description (the map
  name `\Random` at its end), then leaves the channel
  (`RemovePlayerFromGroup(1000)`). The host goes on to its waiting room
  **without any answer**; our server answers `Result(12, id)` (the
  manager's game state adopts the id) and sends the game as
  `AddGroupToGroup2(1000, id, ...)` (record with the observed IP) to the
  channel's members and to everyone who joins the channel later. That is
  enough: the guest's game list (+0x5dc4) shows it; `OnJoinGame` sends
  `AddPlayerToGroup(id)` (join; answered like a channel join:
  `AddGroupToGroup2(0, id, ...)`), leaves the channel and connects
  DirectPlay to the record's IP. At the start both send
  `AdjustConnectionTimeout(600000)`, the host `RemoveGroupFromGroup(1000,
  id)` (unlink), and both a `GameStatus` (31: group id, flags 3, winner
  -1, tick 0, "\Random", per player flags 4, lobby id 0, race, 0,
  index, team); our server answers `Result(108)`. Whether the original
  servers sent the creator anything else is still unknown. At the end
  (2026-12-10, `check_multiplayer.py --give-up`: the guest demolishes its
  castle at tick 600) both clients send a second `GameStatus` with the
  same group, flags 3 and players, winner = the winning team (0) and the
  game tick of the end (653..656, timing-dependent without
  `--fixed-delay`); answered with `Result(108)` again.
- Join: `CLobbyDialog::OnJoinGame` 0x4435f0 checks the record's build info
  (+0x68/+0x6c vs 0x7a8000/0x7a8004, else text 0x9001a "wrong version"),
  the Amazons flag, `GetFlag80` (0x900a6), then
  `CMenuSharedData::RequestJoinLobbyGame` 0x467e00 takes the **host address
  without port** (`CGroup::GetAddressText` 0x5db390, entry +0x30) and the
  **GUID** (+0x54) and asks the menu net thread to join that DirectPlay
  session.

---

### 3.6 Chat, chat commands and private chats as observed (2026-12-11)

Seen with the original client against our server (`check_lobby.py
--script tools/lobby_scripts/features.txt`, the server logs and the
client's state dumps) [V]:

- A chat line goes peer to peer to every member of the channel as an
  unguaranteed `ChatMessage2` (30, flags 0; `blk=0` in our log), the text
  as typed (runs of spaces kept).
- The client handles some commands itself (`RunChatCommand` 0x5c67a0,
  case-insensitive, extra spaces allowed): `/chatlog` toggles the chat log
  (the backlog of up to 100 lines is written to `Chatlog.txt` in the
  game folder, later lines are appended while it is on); `/ignore NAME` /
  `/unignore NAME` change the ignore list (player ids; a second ignore or
  an unknown name changes nothing); `/whisper NAME: text`, `/w`, `/msg`
  (with or without the colon) send `ChatMessage2` flags 1 to that member
  only, the text after the name as it stands (after a colon the leading
  space stays: " text"); without a known name or without text nothing is
  sent. Every other line starting with `/` (also `/help`, the help
  button's) goes to the server as `ChatCommand` (34: group, 0, text); the
  ignore button with no name sends "/ignore".
- The server's `ChatCommandResponse` (35) lines appear as chat lines of
  "[Server]".
- The private chat button (`OnPrivateChatButton` 0x444f50) never opens
  a chat in S3.EXE: the selected player (+0x5e48) is only ever set to -1,
  and the open path also needs the third chat slot to be in use.
  The chat itself (seen with tooling that does what the button would,
  and with our bot member): the client opens a connection to the
  partner's address and sends `AddGroupToGroup` (15: the channel as
  parent, group 0, flags 0, d = -1, empty texts, no record) in its block
  1; the partner answers `Result(100, its id)` (accepted). Lines are
  guaranteed `ChatMessage2` with group 0 both ways; closing the chat
  closes that connection (`CloseConnection`). Because the connection is
  per address, a private chat with a member at the lobby server's own
  address reopens the lobby connection (the server then has lost the
  logon).
- Incoming requests (the same `AddGroupToGroup` from another member's
  address, in the block with its open) are queued (+0x5e80); the dialog
  answers them by itself (its poll clicks the invite button: a yes/no box
  "NAME will mit Dir reden. Ok?"); `AnswerPrivateChat` sends `Result`
  100 (and the chat opens in the first slot) or 101 (value: the own
  player id).
- The room page's create button (+0x1e34, `CLobbyDialog_CreateGroup`
  0x442fb0) opens `CCreateGroupDialog`; its OK sends
  `AddGroupToGroup2` (32) with parent 0, group -1, flags 0x300073, d = -1
  and the name as the first text (a new top-level group). Our server
  refuses it with `Result(10)`.
- A message id the client never accepts (10, 17, 22, 23, 24, 29, 31, 34)
  from a peer is a data error ("Got an data error from ADDR. Message
  parsed to N" in the debug log): the connection to that peer is closed,
  the lobby connection stays.
- The message board (answered 2026-12-11, check_lobby.py
  `--script tools/lobby_scripts/coverage.txt`): after the join of group 4,
  `CLobbyManager::Update` 0x4532f0 looks among group 4's subgroups for
  the one named `MessageThemes<language>` (German, English, Italian,
  French, Polish, Spanish, Korean; fallback `MessageThemesEnglish`) and
  joins it (`SwitchGroup`, +0x940). The dialog's group page (+0x5de0)
  lists that theme group's subgroups, the topics; the earlier theme
  "Theme" matched no name, so the page stayed empty. A click on a topic
  (`OnGroupListCell` 0x445d30 -> `JoinStateGroup`) joins it; its `IdList`
  (20) sets the selection to the last id, which asks for that text
  (`GetTextMessage` 22); the move buttons (move1 +0x5c20, move2 +0x5b8c,
  move4 +0x5cb4; `OnMoveSelectionButton` 0x445f90 -> `MoveSelection`
  0x457330) step through the ids, each asking for its text.
- Message ids the client's session leaves to its base class
  (`Lobby::CLMMessageHandler`, vtable 0x65d108; its only derived class is
  `LobbyClient::priv::CLobbySession`, vtables 0x65d01c / 0x65d0c4):
  `Dispatch` 0x5eec50 maps ids 4..38 to handler slots (id 19: none);
  CLobbySession overrides every slot but 5, 6, 12, 13, 14, 17, 19, 20,
  23, 24, 25, 26, 38 and 40. Of the base handlers only those of ids 4, 5,
  7, 8 (slots 26, 19, 23, 24: `OnMessage04/05/07/08`, each an ASSERT: a
  data error) and ids 10, 17, 22, 23, 24, 29, 31, 34 can run (from a
  peer: the bot's `/s3re bad N`); ids outside 4..38 and 19 go to
  `OnInvalidMessage` 0x603c20 ("Invalid message %u", a data error). The
  other 22 base handlers (`OnMessage06, 09, 11, 12, 13, 14, 15, 16, 18,
  20, 21, 25, 26, 27, 28, 30, 32, 33, 35, 36, 37, 38`) and `vf05`
  0x5eef60 cannot run: their slots are overridden in 0x65d01c, nothing
  in S3.EXE refers to their addresses except vtable 0x65d108, and that
  vtable is stored only by the CLobbySession constructor (0x5c4962),
  which overwrites it (0x5c4b4b) before anything can call through it.
- `CLobbyDialog_OnLeaveButton` 0x4427e0 (one manager state back) is
  stored as the functor +0x5ef0 by the dialog's constructor
  (0x44019e / 0x4401a8) but attached to no button: no `SetAction` and no
  other reference uses +0x5ef0, so no S3.EXE path calls it (the lobby
  script's `leave` calls it directly).
- Logon failures (server `-logon-plan`, launcher `--lobby-logon-plan`,
  2026-12-11): an unanswered `CheckFileVersion` leaves the logon status
  dialog waiting (Cancel +0x158: `OnCancel` 0x43ada0 -> `Close(1)`);
  `Result(8)` to it is the client's `CLobbyClientError` 10 (text
  0x90065); an empty lobby server list error 30 (0x90062); `Result(2/3)`
  to the logon 0x9009f / 0x90069, 5 / 6 0x9006a / 0x9009d. `Result(7)`
  (0x90017) also clears the stored serial (`Lobby_ClearSerial` 0x43abc0 ->
  `GameConfig::SetSerial` -> `WriteSettings`: a registry write), so no
  check uses it.
- A visible subgroup of the chat channel must be a game (a record and the
  game data, as a host's client describes it): a plain `AddGroupToGroup`
  subgroup without them ends the menu thread with an exception (the
  dialog's game list).

## 4. The game itself, and the server's role after the start

| Fact | Where | Conf. |
|---|---|---|
| Games started from the lobby run over **DirectPlay** with the TCP/IP service provider (DPSPGUID_TCPIP, compared at 0x65b4f8); the lobby server carries no game traffic. | `CMenuSharedData` notes in re/ui_classes.md, `CNetSession::OpenGame` 0x46ff80 | V |
| The host creates the session (DPSESSION_MIGRATEHOST \| KEEPALIVE, application GUID 0x6970f8, max players = human players, user data = build info + version + Amazons flag); lobby games use the fixed session password `ein13password`. | 0x46ff80, `Menus::CNetThread::OpenSession` 0x4605f0 | V |
| The joiner connects to the host IP from the lobby record (`CTCPConnectionShortcut`) and opens the session by its instance GUID (`CRunningSession` 0x5bb060). DirectPlay's own ports apply (47624 and its dynamic range). | 0x467e00 | V / I |
| LAN games (main menu LAN button, no lobby) use the same DirectPlay TCP/IP path: CConnectionDialog's provider list (shared data +0x18) had exactly one entry, TCP/IP, filled ~8 s after the dialog opened; the host address comes from the dialog's own edit (+0x154), so DirectPlay's own address dialog does not appear. "New Game" in net state 1 opens the connection, then the game setup dialog (menu state 9); the net thread's DPClose without a session throws DPERR_NOSESSIONS, which the original catches ("NET: Close end exception"). | runs 2026-12-09 (`--lan-host`, `--original`), docs/history/lobby_server_plan.md step 5 | V (runtime) |
| Each DirectPlay player is created with its lobby player id (`CLAN-Create %i %s`, `CreateLocalPlayer` 0x470250); the ids end up in the world (+0x1195d7c[p]) and in the game status report. | 0x4605f0, `logic_lobby.cpp` | V |
| The lobby connection stays open during the game: before the start the host unlinks the game from the option groups (`RemoveGroup`, id 16) and raises its lobby timeout to 600000 ms (id 254) — "Entering lobby sleepmode" (`CDrawer::ShowPeerConnectionMessages` 0x42de80). | 0x454c20 | V |
| `CLogicThread::SendGameStatusToLobby` 0x540500 sends `CLMGameStatus` (31) at game start (forced) and at the end / on desync (commands 0xfc/0xfd); the server answers `Result(108)` (stored) or `Result(106)` (inconsistent). | 0x540500, `PollLobbyStatus` 0x540980 | V / I |
| Game status payload: group id, flags (1 ladder, 2 desync or invalid), winner team (-1 none), `g_gameTick`, map name, then per playing player six dwords in this wire order: flags (4 = setup +0x64 is 0xff; 1/2 = setup +0x5c is 2/3), lobby id, race, 0, player index, team (record fields +0x14, +4, +0xc, +0x10, +0, +8). | 0x5ec280, 0x540500 | V (meanings G) |
| Losing the lobby connection in a ladder game shows 0x90146 and pushes command 0xf2 (clear the player's lobby flag); when every player lost it, 0x90147 "not valid for ladder". In the game launch dialog it ends the session (`CheckLobbyConnection` 0x490f30). | 0x540980, 0x5411b0, 0x490f30 | V |

---

## 5. Serial number

| Fact | Where | Conf. |
|---|---|---|
| The logon sends the serial **in clear text** as the last string of `CLMLogon` (no hash, no encryption); name and password are clear text too. | `CLMLogon` 0x5e1d50, `CLobbyClient::SetTexts` 0x5dce50 (+0x6c serial, +0x80 name, +0x90 password) | V |
| The serial comes from the game configuration (`GameConfig::SerialNumber` 0x411a90). If empty, `Lobby_AskSerial` 0x439540 asks for it (text 0x90004) until `GameConfig::IsValidSerial` 0x411d10 accepts it (24 characters, dashes at 4/9/14/19, two check digits, not one of the blacklisted serials at 0x697108), then stores it. The check is local; the server gets only accepted serials. | 0x439540, 0x411d10 | V |
| In `S3.EXE` (the GOG single-player build) the registry serial is read from `SingleNumber`, which GOG's `regs.cmd` writes; where that was never run, the prompt appears; `S3_multi.EXE` reads the real value. | CLAUDE.md, 0x40fb40 | V |
| `CLMCheckFileVersion` sends no serial. | 0x5e8380 | V |
| The server can refuse with `Result(7)` (client shows 0x90017 and forgets the serial). | 0x5cd820, 0x43adb0 | V |

A replacement server should accept any serial (or at most check the
format) and **must not store or log serials**. Test clients use the
user's own serial; no tooling may generate or bypass it (CLAUDE.md).

---

## 6. Open questions and what to test first

### Unknown or uncertain

1. **Logon flags** (`CLMLogon` dword 4): bit 1 = the dialog's byte +0xf0
   (set when the user went through the "create player" dialog: probably
   "new account"), bit 4 = byte +0xf1, bit 2 = edition (`g_gfxGroupSet`)
   == 1. Meaning of +0xf1 and of the leading constant 14 (probably the
   protocol version) unknown.
2. *(Partly answered 2026-12-09: the zone/channel join sequence above
   works with ids of our choice; the original servers' ids and flags
   remain unknown.)* **Which group ids exist** and what the server sends on a join: the
   client hard-codes 1, 2, 3, 4 and 30..38 (and 5 in `CreateGame` with a
   password); the tree below them (zones, channels, themes, games) and the
   flags (0x80 server numbers, 0x4000000 image list, 0x400 has record,
   0x40000 has data) come from the server. The exact answer to a join
   (which result code, whether `AddGroupToGroup(0, G)` must come first)
   is inferred.
3. *(Partly answered 2026-12-10: `Result(12, id)` works and nothing
   else is needed, section 3.5.)* **How the client learns a new game
   group's id** and whether the original servers echoed `AddGroupToGroup2`
   to the creator. The "lobby id" the game gets (CLAN-Create %i,
   CreateLocalPlayer's clan argument, GameStatus) is the own CPlayer's
   +8, which `OnMessage14` 0x5d7300 sets to 0 (CPlayer_full(id, 0, ...)
   0x5d9f40: the player id goes to the first field): probably a clan id,
   0 = none, also with the original client; which message would set it
   is unknown.
4. Meanings of messages 26, 27, 33, 37, 38 and of the counts in 37/38;
   the texts t1..t3 of a group (name, description, password?); fields
   +0x40/+0x44 of a group entry; `CLMResult` value fields.
5. Text ids 0x90017..0x9015d: the strings are in the game's text files;
   only a few are known (re/functions.csv notes).
6. *(Answered 2026-12-09: nothing is joined until a zone button; see
   3.4 "Confirmed".)* **Initial lobby state**: `CMenuSharedData::ConnectToLobby` 0x4676e0
   starts the lobby manager "offline" (state 1 without a join); which
   group the dialog joins first, and when, is not traced.
7. **Reusing one address** for index and lobby roles: after `vf22`
   closes the index connection the per-address protocol object may stay
   in state 5/6 until it times out; a new `OpenPlayer` on the same key
   would reuse it. Use separate ports until tested.
8. *(Our server lists itself as a channel member, so it receives chat;
   it relays nothing.)* Whether the original servers relayed chat (the client sends it
   peer-to-peer; NAT would have broken that, so the server may also have
   relayed `Message11`).
9. Ids 4, 8, 23, 24: never sent nor accepted by the client.

### Capture / test first

1. A UDP listener on 3344 (hosts file entry) that only logs: confirms
   block 1 = `MsgId(1)` + `OpenConnection` + `CheckFileVersion` and the
   real values of version / edition / language, and the resend timing
   (750/1500/3000/5000 ms).
   **Done 2026-12-09** (`tools/udp_log.py`, `--lobby-server`, fixtures and
   analysis in `tools/lobby_server/testdata/README.md`): block 1 is
   `MsgId(1)` + `OpenConnection(rand nonce)` + `CheckFileVersion(160, 4,
   1)` + `MinMissingAcknowledge(1)`, identical in the original and ours
   (except the nonce). Seen timing does **not** match the table: block 1
   went out 10 times ~515 ms apart, then only ack/keepalive blocks
   (`MsgId(1)` + `MinMissingAck(1)`) every ~5.1 s. To explain in step 2.
2. Protocol layer only: answer the open handshake and acks; check that
   the client's connection reaches state 3 (no resends, ack blocks every
   5 s) and that it times out after 60 s when the server goes silent.
3. Index role: `Result(9)` then the server list (id 6): the client must
   send `CloseConnection` and then `Logon` to the listed address.
4. Lobby role: `Result(102)` + `Message14`: the lobby dialog must open.
   Try the refusal codes (2, 7) for the dialog texts.
5. Groups: answer the first joins with `AddGroupToGroup(0, G)` and one
   `AddPlayerToGroup`; watch for data errors (connection closed) versus
   held-back messages.
   **Done 2026-12-09** (3.4 "Confirmed"): zones page, zone, channel and
   one chat line, no data errors, original and ours identical.
6. Two clients on one machine (ports 3343/3345): peer-to-peer chat (id
   30), then hosting/joining a game through the record's address and GUID
   (DirectPlay over localhost).
7. Run each step with the original (`--original`) and with our hooked
   build and compare the datagrams byte for byte (the nonce comes from
   `rand()`, so seed or mask it).
