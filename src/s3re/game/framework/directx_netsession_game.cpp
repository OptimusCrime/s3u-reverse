// The game's DirectPlay session and its players (DirectX\netsession.cpp,
// session-r15; RTTI names, member names ours, from the DebugLog texts):
// DirectX::CGameNetSession (a CDirectPlay with a sorted index of its
// players, the connections found and the connection in use),
// CGameNetSession::CPlayerIndex (id and player, 8 bytes, ordered by id),
// DirectX::CGameLocalPlayer (a CLocalPlayer, 0x48 bytes) and
// DirectX::CGameRemotePlayer (a CRemotePlayer): their members catch the
// CDirectPlayException of a failed DirectPlay call, log it, report its code
// to the session (its vtable slot 1, ReportError) and go on.
//
// CGameNetSession (vtable 0x65ccc0; layout in netsession_layout.h):
//   CGameNetSession(value) 0x5bb410 ret 4: CDirectPlay() (0x5c0700); the
//     player index (capacity 10, grow 5, vtables 0x65cd0c -> 0x65ccf4) and
//     the connection list (capacity 10, grow 5, vtables 0x657364 ->
//     0x6574d0), each with a block from operator new (capacity 0 when it
//     returns null); +0x48 = value; open = 0; CConnectionShortcut() at +0x50
//     (0x5ba300); +0x90 = 0; the vtable. EAX = this.
//   scalar deleting destructor 0x5bb500, ~CGameNetSession 0x5bb520: the
//     vtable; Close (0x5bb790); ~CConnectionShortcut (0x5ba7b0) of +0x50; the
//     connection list's elements destroyed through their slot 0 with 0 and
//     its block freed; the player index's block freed; ~CDirectPlay
//     (0x5c0740). A throw from Close unwinds +0x50, the two vectors
//     (0x4627b0, 0x5bdbd0) and the CDirectPlay. EAX: ~CDirectPlay's.
//   Close 0x5bb790: DPClose (0x5bb950) when open; the player index emptied
//     (block freed; filled kept only when negative, the library's quirk);
//     the connection list resized to 0 (0x463c10) and its length 0. EAX:
//     the resize's.
//   Connect 0x5bb810 (const CConnectionShortcut*) ret 4: 0x5c2030 (releases
//     the IDirectPlay4A), DPConnect (0x5c07f0), DPInitializeConnection(the
//     connection data, 0) (0x5c08d0), the connection copied to +0x50
//     (operator= 0x5ba9c0). EAX: operator='s.
//   Open 0x5bb840 (desc, flags) ret 8: IDirectPlay4::Open (slot 0x60),
//     checked "CDirectPlay::DPOpen"; open = 1; EnumPlayers(0, 0x5bc5f0, this,
//     0) (slot 0x30), checked "CDirectPlay::DPEnumPlayers". EAX: the check's.
//   OpenFromLobby 0x5bb910 (value) ret 4: DPLConnectApplication(value)
//     (0x5c0af0); open = 1; EnumPlayers as Open. EAX: the check's.
//   ReportError (slot 1) 0x5bd060 (code) ret 4: DebugLog("DPLAY: DPlay error
//     %x reportet", code). EAX: the code (DebugLog is a bare `ret`).
//   CreateRemotePlayer (slot 2) 0x5bc8e0 (id, name) ret 8: a new
//     CRemotePlayer(id, name) (0x2c bytes, 0x5c14d0; the block freed when
//     the constructor throws), or 0.
//   OnCreatePlayer (slot 3) 0x5bc950 (msg) ret 4: slot 2 with the message's
//     id (+8) and name (+0x18) (null: ThrowOutOfMemory("lpPlayer", line
//     644)); its session = this (0x5c0ee0); the index entry inserted
//     (InsertIndex). EAX: as InsertIndex.
//   OnSessionLost (slot 7) 0x5bcd80 and OnHost (slot 11) 0x5bcda0 (msg) ret 4:
//     ThrowAssertmentFailed("Not supported yet", netsession.cpp, 677 / 684).
//   DPClose 0x5bb950: DebugLog "NET: Close begin"; every index entry's
//     player deleted (DeletePlayer 0x5bd240, through the checked operator[];
//     the length re-read, a deleted player may leave the index); the index
//     emptied (as Close); IDirectPlay4::Close (slot 0x10), a failure thrown
//     as "CDirectPlay::DPClose", then Connect(+0x50) (0x5bb810) reconnects
//     with the same connection - any exception in these two: open = 0,
//     DebugLog "NET: Close end exception", rethrown; open = 0; DebugLog
//     "NET: Close end". EAX not read by callers.
//   Startup 0x5bb630: the vectors' exception flags (connection list 0x6e,
//     index 0x6f), both emptied (list elements destroyed through slot 0 with
//     0); DPLConnect (0x5c0830); DPLGetConnectionSettings(0, a 0x400-byte
//     buffer, &size) (0x5c0a90): lobbyConnected = 1; its
//     CDirectPlayException DPERR_NOTLOBBIED (0x8877042E) caught (deleted,
//     lobbyConnected = 0), others rethrown; without a lobby DPConnect
//     (0x5c07f0). AL = 1 (callers do not read it). The code after the catch
//     (0x5bb753) is the row Startup_tail.
//   GetSessionDesc 0x5bbd10 (SessionDesc* out) ret 4: DPGetSessionDesc(a
//     0x400-byte buffer, &size) (0x5c0900), then out constructed from the
//     buffer (0x5bb0b0). EAX = out.
//   CDirectPlay::EnumSessions 0x5bbd60 (hidden result, DPSESSIONDESC2 by
//     value, flags) ret 0x58 (r18-part5): a temporary
//     WCValSortedVector<CRunningSession> (capacity 10, grow 5; 0x499690)
//     filled by IDirectPlay4::EnumSessions(&desc, 0, 0x5bc310, &temp,
//     flags) (slot 0x34; failure thrown as "CDirectPlay::DPEnumSessions");
//     the result constructed empty (0x499690(0)) and given the temporary's
//     elements (CopyPart 0x463dd0; length only with a block, grow copied);
//     the temporary destroyed inline (names 0x401b60, block freed). EAX =
//     the result.
//   CDirectPlay::GetPlayers 0x5bbfe0 (hidden result, CRunningSession*)
//     ret 8 (r18-part5): a temporary WCPtrSortedVector<CPlayer> (0x462c70
//     (10, 5), exception flags 0x6e); with a running session: +0x90 = the
//     temporary, IDirectPlay4::EnumPlayers(its GetInstance, 0x5bc770, this,
//     DPENUMPLAYERS_SESSION) (slot 0x30, "CDirectPlay::DPEnumPlayers"),
//     +0x90 = 0 (also in a catch (...) that rethrows); without one, every
//     index entry's player inserted sorted (0x4729a0, find mode 3,
//     insertAt 0x428d10). The result: 0x468330(0, 0), CopyPart 0x4732f0,
//     grow and length as EnumSessions. EAX = the result.
//   CTCPConnectionShortcut(string host by value) 0x5bacb0 ret 0x10
//     (r18-part5): CConnectionShortcut() (0x5ba300), vtable 0x65ccb8; a
//     local CDirectPlay (0x5c0700): DPLConnect, DPLCreateCompoundAddress(
//     {DPAID_ServiceProvider: DPSPGUID_TCPIP, DPAID_INet: host and its
//     zero}, 2, a 0x400-byte buffer, &size), DPLDisconnect; the provider
//     DPSPGUID_TCPIP, the address copied to a new block (null:
//     ThrowOutOfMemory("lpConnection", line 197)); short name "Configured
//     Internet Connection", long name "Internet connection to " + host;
//     flags 0; ~CDirectPlay; the host destroyed. EAX = this.
//   CollectSession 0x5bc310 (desc, timeout*, flags, list) stdcall ret 0x10
//     (r18-part5): EnumSessions' callback: flags DPESC_TIMEDOUT -> 0;
//     otherwise a local CRunningSession(desc) (0x5bb0b0) inserted sorted
//     into the list (find slot 3 mode 3; the inlined insertAt growing
//     through 0x463bc0 by grow, copy constructor 0x45ffd0, operator=
//     0x5be000), the local destroyed (~CRunningSession 0x45f060 on a
//     throw, else its name inline). EAX 1.
//   OnDestroyPlayer (slot 4) 0x5bcad0 (msg) ret 4 (r18-part5): a temporary
//     CPlayer(id, "", "") built and destroyed unused; the index entry of
//     the message's id: its player deleted (checked operator[]), then the
//     entry removed. EAX: ~CPlayer's.
//   FindSession 0x5bbed0 (DPSESSIONDESC2* desc, flags) ret 8: remembers
//     desc's guidInstance (+0x94), found (+0xf4) = 0, DebugLog "NET:
//     Starting find session"; for 20 seconds (timeGetTime through the
//     import): EnumSessions(desc, 0, 0x5bc580, this, flags | ASYNC) (slot
//     0x34; checked "CDirectPlay::DPEnumSessions"), stop when the callback
//     set found, else Sleep(250) (import); on the timeout EnumSessions with
//     flags | STOPASYNC. DebugLog "NET: Stop find session %i" with found;
//     found: desc = the description the callback stored (+0xa4, 0x50
//     bytes). AL = found (the byte as stored).
//   CollectConnection 0x5bc1a0 (provider GUID*, connection, size, DPNAME*,
//     flags, CGameNetSession*) stdcall ret 0x18, the EnumConnections
//     callback: a CConnectionShortcut built on the stack (0x5ba380; the
//     copies are made from the constructor's EAX), appended to the
//     session's connection list (append() inlined: a full
//     list grows by `grow` through 0x463c10, nothing appended when that
//     fails or grow is 0; the element copy-constructed (0x5ba5f0) into the
//     slot at the end, entries above a lower position moved up by
//     operator= 0x5ba9c0), the temporary destroyed (0x5ba7b0, also when the
//     append throws). EAX = 1 (go on).
//   CollectPlayer 0x5bc770 (id, type, name, flags, CGameNetSession*)
//     stdcall ret 0x14, the EnumPlayers callback of GetPlayers: a new
//     CRemotePlayer(id, name) (0x2c bytes; null: ThrowOutOfMemory
//     "lpPlayer" line 621), its session set (0x5c0ee0), inserted into the
//     sorted player list at +0x90 (as InsertIndex, 4-byte entries, resize
//     0x429a00). EAX = 1.
//   GetConnections 0x5bbb00: when the connection list is empty: DPConnect
//     first when there is no IDirectPlay4A (released again at the end,
//     0x5c2030); DPEnumConnections(the application GUID at +0x48, or null
//     for GUID_NULL, CollectConnection 0x5bc1a0, this, 1) (0x5c0890); then
//     every connection tried with Connect (0x5bb810; through the checked
//     operator[]): one that throws DPERR_UNAVAILABLE (0x887700FA) is removed
//     from the list (the entries above it moved down by operator=, the last
//     one destroyed through its slot 0 with 0) and the exception deleted;
//     other exceptions go on. EAX = &the connection list.
//   OnSystemMessage 0x5bcdc0 (msg, size) ret 8: by the DPSYS type (msg+0,
//     a DebugLog "... empfangen" first where named): CREATEPLAYERORGROUP 3
//     (player, msg+4 == 1: slot 3 OnCreatePlayer unless the id msg+8 is in
//     the index; a group: slot 5), DESTROYPLAYERORGROUP 5 (player: slot 4
//     when the id is in the index; group: slot 6), SESSIONLOST 0x31 (slot
//     7), HOST 0x101 (slot 11), SETPLAYERORGROUPDATA 0x102 (no DebugLog;
//     player: slot 9, group: slot 10), SETSESSIONDESC 0x104 (slot 8);
//     others: ThrowAssertmentFailed("Unsupported DPSYS Message", line
//     769). EAX not read by the caller.
//   GetPlayer 0x5bd080 (id) ret 4: the player of the id's index entry (the
//     index's find, slot 3, mode 1), through the vector's checked
//     operator[] (index -1 when not found: the last entry, or for an empty
//     index a fresh one, see watcom::CheckedIndex). EAX = the player.
//   ResizeIndex 0x5bdcb0 (n) ret 4: the player index's bare resize: a block
//     of n entries (none for 0; null from operator new: EAX 0, nothing
//     changed), the first min(filled, n) entries copied, the old block
//     freed; filled = that count, capacity = n. EAX = 1.
// InsertIndex (inlined in 0x5bc950 and 0x5bd680): the position from the
//   index's find (slot 3, mode 3) when it is not empty, clamped to 0..length;
//   a full index grows by `grow` (0x5bdcb0; nothing inserted when grow is 0
//   or the resize fails, EAX 0), the length clamped to the new capacity;
//   the entries from the position moved up, the entry stored, length and
//   filled + 1 (EAX: the new filled).
// CPlayerIndex: CPlayerIndex(CPlayer*) 0x5bd220 ret 4 (id = the player's,
//   or 0); DeletePlayer 0x5bd240 (the player deleted through its slot 0
//   with 1, then 0); operator< 0x5bd260 (ids, unsigned; EAX 0 / 1).
//
// CGameLocalPlayer (0x48 bytes; vtables 0x65cd34, +0x2c 0x65cd24, +0x30
// 0x65cd18; +0x44 a byte: set when GetMessageCount failed, then Clear
// forgets the id):
//   CGameLocalPlayer() 0x5bd270: CLocalPlayer() (0x5c1140), +0x44 = 0, the
//     vtables. EAX = this.
//   scalar deleting destructor 0x5bd2a0; ~CGameLocalPlayer 0x5bd2c0: the
//     vtables, Clear (0x5bd330) when the player exists, ~CLocalPlayer
//     (0x5c1220; also when Clear throws). EAX: ~CLocalPlayer's.
//   Clear (slot 1) 0x5bd330: removes the player's index entry from its
//     session (found by id, mode 0; then by the entry, mode 1, and removed),
//     id = 0 when +0x44 is set, then CLocalPlayer::Clear (0x5c1350) with the
//     catch ("...during DestroyPlayer %x").
//   GetPlayerData (slot 2) 0x5bd7f0 (a, b, c) ret 0xc: CPlayer::GetPlayerData
//     (0x5c0f30) with the catch ("...during getplayerdata...", then *b = 0).
//   Send (slot 4) 0x5bd5b0 (to, flags, data, size) ret 0x10:
//     CLocalPlayer::Send (0x5c13f0) with the catch ("...send from %x to %x
//     flags %u", or "to all").
//   GetMessageCount (slot 5) 0x5bd890: CLocalPlayer::GetMessageCount
//     (0x5c1450); on the exception the session's slot 7 gets a
//     DPSYS_SESSIONLOST message (0x31; then 0), +0x44 = 1, EAX 0.
//   Create (slot 6) 0x5bd680 (name, data, size, flags) ret 0x10:
//     CLocalPlayer::Create (0x5c12d0), the index entry inserted into the
//     session's index (InsertIndex), +0x44 = 0.
//   Receive (slot 7) 0x5bd490 (data, size*, CPlayer** from) ret 0xc:
//     CLocalPlayer::Receive (0x5c1380) with the sender id in the stack slot
//     of the second argument (the compiler reuses it; a sender DirectPlay
//     does not write is the size pointer). Not received: AL as returned. A
//     system message (sender 0): the session's 0x5bcdc0(data, *size), AL 0.
//     Otherwise the sender's index entry (mode 0): found: *from = the
//     session's GetPlayer(sender) (when `from` is not null), AL 1; not
//     found: DebugLog("NET: Message received from unknown player %x"), AL
//     0.
// CGameRemotePlayer (vtable 0x65cd58):
//   scalar deleting destructor 0x5bd940; CGameRemotePlayer(id, name) 0x5bd960
//     ret 8 (CRemotePlayer(id, name) 0x5c14d0, the vtable; EAX = this);
//     ~CGameRemotePlayer 0x5bd980 (the vtable, Clear 0x5bd9f0 when the
//     player exists, ~CPlayer 0x5c0d20, also when Clear throws; EAX:
//     ~CPlayer's).
//   Clear (slot 1) 0x5bd9f0: CPlayer::Clear (0x5c0ef0) with the catch
//     ("...during DestroyPlayer %x"). GetPlayerData (slot 2) 0x5bdb10 as the
//     local player's. DestroyPlayer (slot 3) 0x5bda80:
//     CRemotePlayer::DestroyPlayer (0x5c1560) with the catch ("...during
//     Kill %x").
// The catches: catch (CDirectPlayException* e) { DebugLog(text, e's code
// (0x613900), id, ...); directPlay->ReportError(code) (slot 1); delete e;
// }. EAX after a catch is the address the catch continues at (the
// compiler's catch funclet returns it; callers do not read it): ours
// returns the same values (kAfterCatch*).

#include "game/debug_log.h"
#include "game/framework/direct_play.h"
#include "game/framework/directx_input_layout.h"
#include "game/framework/local_player.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/clock.h"
#include "system/threads.h"
#include "watcom/vector_base.h"
#include "game/call.h"
#include "game/replacements.h"
#include "game/framework/directx_sound.h"
#include "game/framework/exception_strings.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/framework/running_session.h"
#include "watcom/value_vectors.h"
#include "msvc6/virtual_class.h"
#include "watcom/error_hook.h"
#include "watcom/vector_lifetime.h"
#include "game/net/message_bytes.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <functional>

namespace s3re::game {

// The callbacks (below).
std::uint32_t DirectX_CGameNetSession_IndexSessionPlayer(std::uint32_t id, std::uint32_t, const framework::DirectPlayName* name,
                                                         std::uint32_t, framework::CGameNetSession* session);
std::uint32_t DirectX_CGameNetSession_MatchSession(const std::uint8_t* desc, std::uint32_t,
                                                   std::uint32_t flags, framework::CGameNetSession* session);
std::uint32_t DirectX_CGameNetSession_CollectConnection(const s3re::game::framework::Guid* provider, const void* connection,
                                                        std::uint32_t size, const framework::DirectPlayName* name,
                                                        std::uint32_t flags, framework::CGameNetSession* session);
std::uint32_t DirectX_CGameNetSession_CollectPlayer(std::uint32_t id, std::uint32_t, const framework::DirectPlayName* name,
                                                    std::uint32_t, framework::CGameNetSession* session);
std::uint32_t DirectX_CDirectPlay_CollectSession(const framework::SessionDescription* desc, std::uint32_t* timeout,
                                                          std::uint32_t flags, watcom::WCValSortedVector<framework::CRunningSession>* list);

// Our replacements called here.
std::uint32_t DirectX_CPlayer_Clear(framework::CPlayer* self);  // framework/framework_helpers.cpp
std::uint32_t DirectX_CPlayer_GetPlayerData(framework::CPlayer* self, void* data, std::uint32_t* size,
                                            std::uint32_t flags);  // framework/directx_play.cpp
std::uint32_t DirectX_CLocalPlayer_Clear(s3re::game::framework::CPlayer* self);
std::uint32_t DirectX_CGameLocalPlayer_Clear(s3re::game::framework::CPlayer* self);  // framework/directx_netsession_game.cpp
std::uint32_t DirectX_CGameRemotePlayer_Clear(
    s3re::game::framework::CPlayer* self);  // framework/directx_netsession_game.cpp        // framework/directx_play_players.cpp
std::uint32_t DirectX_CLocalPlayer_Send(s3re::game::framework::CPlayer* self, const framework::CPlayer* to, std::uint32_t flags,
                                        const void* data,
                                        std::uint32_t size);            // framework/directx_play_players.cpp
std::uint32_t DirectX_CLocalPlayer_GetMessageCount(s3re::game::framework::CPlayer* self);  // framework/directx_play_players.cpp
void DirectX_CLocalPlayer_Create(s3re::game::framework::CLocalPlayer* self, const framework::DirectPlayName* name,
                                                     const void* data, std::uint32_t size,
                                                     std::uint32_t flags);  // framework/directx_play_players.cpp
std::uint32_t DirectX_CLocalPlayer_Receive(s3re::game::framework::CPlayer* self, void* data, std::uint32_t* size,
                                           std::uint32_t* from);  // framework/directx_play_players.cpp
std::uint32_t DirectX_CRemotePlayer_DestroyPlayer(s3re::game::framework::CPlayer* self);  // framework/directx_play_players.cpp
void NoOp();                                                          // ai/ai_constant_slots.cpp
std::uint32_t DirectX_ThrowIfDPFailed(std::int32_t hr, const char* where);  // graphics/directx_surface.cpp
void Win32_ThrowOutOfMemory(const char* text, const char* file,
                            std::int32_t line);  // framework/win32_errors.cpp
framework::CPlayer* DirectX_CPlayer_Construct(s3re::game::framework::CPlayer* self, std::uint32_t id, msvc6::String name0c,
                                           msvc6::String name1c);  // framework/directx_play.cpp

namespace {

using framework::CConnectionShortcut;
using framework::CGameNetSession;
using framework::CPlayer;
using PlayerIndex = framework::SessionPlayerIndex;
using watcom::VectorBase;

constexpr std::uint32_t kDPErrNotLobbied = 0x8877042Eu;      // DPERR_NOTLOBBIED
constexpr std::uint32_t kDPErrUnavailable = 0x887700FAu;     // DPERR_UNAVAILABLE (a connection that cannot be used)
constexpr std::uint32_t kEnumConnectionsFlags = 1;           // DPCONNECTION_DIRECTPLAY
constexpr std::uint32_t kEnumSessionsAsync = 0x10;           // DPENUMSESSIONS_ASYNC
// CDirectPlay::EnumSessions 0x5bbd60 (r18-part5)
// CDirectPlay::GetPlayers 0x5bbfe0 (r18-part5)
constexpr std::uint32_t kEnumPlayersSession = 0x80;            // DPENUMPLAYERS_SESSION
// CollectSession 0x5bc310 (r18-part5)
constexpr std::uint32_t kEnumSessionsTimedOut = 1;            // DPESC_TIMEDOUT
// CTCPConnectionShortcut(host) 0x5bacb0 (r18-part5)
constexpr std::uint32_t kAddressBufferBytes = 0x400;
constexpr std::uint32_t kGuidBytes = 16;
constexpr std::uint32_t kEnumSessionsStopAsync = 0x20;       // DPENUMSESSIONS_STOPASYNC
constexpr std::uint32_t kFindSessionMilliseconds = 20000;
constexpr std::uint32_t kFindSessionPollMilliseconds = 250;
constexpr std::uint32_t kConnectionSettingsBytes = 0x400;
constexpr std::uint32_t kLineUnsupportedMessage = 769;
// DirectPlay system message types (DPSYS_*) and DPPLAYERTYPE_PLAYER.
constexpr std::uint32_t kDPSysCreatePlayerOrGroup = 0x0003;
constexpr std::uint32_t kDPSysDestroyPlayerOrGroup = 0x0005;
constexpr std::uint32_t kDPSysSessionLost = 0x0031;
constexpr std::uint32_t kDPSysHost = 0x0101;
constexpr std::uint32_t kDPSysSetPlayerOrGroupData = 0x0102;
constexpr std::uint32_t kDPSysSetSessionDesc = 0x0104;
constexpr std::uint32_t kPlayerTypePlayer = 1;

// For the tests' stub table: a callee and its stack-argument count.
template <int N, std::uintptr_t A>
struct StubTag {
    static constexpr int args = N;
    static constexpr std::uintptr_t address = A;
};

// The continuation addresses the catches return in EAX (see above).
constexpr std::uint32_t kAfterCatchLocalClear = 0x005bd437;
constexpr std::uint32_t kAfterCatchLocalSend = 0x005bd5f0;
constexpr std::uint32_t kAfterCatchLocalGetPlayerData = 0x005bd82c;
constexpr std::uint32_t kAfterCatchRemoteClear = 0x005bda20;
constexpr std::uint32_t kAfterCatchRemoteDestroyPlayer = 0x005bdab0;
constexpr std::uint32_t kAfterCatchRemoteGetPlayerData = 0x005bdb4c;

constexpr std::uint32_t kLineSlot7 = 677;
constexpr std::uint32_t kLineSlot11 = 684;
constexpr std::uint32_t kSessionLost = 0x31;  // DPSYS_SESSIONLOST

// Find modes of the sorted vector (the second argument; meaning from use).

std::uint32_t ThrowIfFailed(std::int32_t hr, const GameText& where) {
    return DirectX_ThrowIfDPFailed(hr, where.c_str());
}

framework::CGameLocalPlayer* AsLocal(CPlayer* self) { return static_cast<framework::CGameLocalPlayer*>(self); }
// The session a player belongs to (its CDirectPlay is a CGameNetSession).
CGameNetSession* SessionOf(const CPlayer* player) { return static_cast<CGameNetSession *>(player->directPlay); }

using ShortcutVector = watcom::WCValOrderedVector<CConnectionShortcut>;
using RunningSessionVector = watcom::WCValSortedVector<framework::CRunningSession>;
using PlayerVector = watcom::WCPtrSortedVector<CPlayer>;

std::uint32_t CodeOf(framework::CException* exception) { return exception->GetCode(); }

// The end of every catch: the code reported to the session (its slot 1),
// the exception deleted.
void ReportAndDelete(const CPlayer* player, framework::CException* exception) {
    SessionOf(player)->ReportError(CodeOf(exception));
    delete exception;
}

}  // namespace

// ---------------------------------------------------------------------------
// CGameNetSession
// ---------------------------------------------------------------------------

// Purpose: the game's DirectPlay session object (empty player index and
// connection list, no connection chosen).
framework::CGameNetSession::CGameNetSession(const Guid* applicationGuid)
    : application(applicationGuid), open(0), playerList(nullptr) {
}

// Purpose: destructor of the session (closes it, frees the lists).
framework::CGameNetSession::~CGameNetSession() noexcept(false) {
    Close();
}

// Purpose: closes the session: DPClose when one is open, the player index
// and the connection list emptied.
void framework::CGameNetSession::Close() {
    if (open != 0) {
        DPClose();
    }
    playerIndex.Clear();
    shortcuts.Clear();
}

// Purpose: connects DirectPlay through a connection (service provider and
// address) and remembers it.
void framework::CGameNetSession::Connect(const CConnectionShortcut& chosen) {
    DPDisconnect();
    DPConnect();
    DPInitializeConnection(chosen.connection, 0);
    shortcut = chosen;
}

// Purpose: the place of a player's entry in the index: false when the
// session has no such player.
bool framework::CGameNetSession::FindIndex(std::uint32_t id, std::int32_t* at) {
    const PlayerIndex key{id, nullptr};
    *at = 0;
    return playerIndex.length != 0 && playerIndex.Find(&key, watcom::FindMode::Any, at) != 0;
}

namespace {

std::uint32_t EnumPlayers(CGameNetSession* session) {
    session->open = 1;
    const std::int32_t hr = session->play->EnumPlayers(nullptr, CallAddress(&DirectX_CGameNetSession_IndexSessionPlayer), session, 0);
    return ThrowIfFailed(hr, texts::kDPEnumPlayers);
}

}  // namespace

// Purpose: opens (joins or hosts) a session and enumerates its players.
std::uint32_t framework::CGameNetSession::Open(s3re::game::framework::SessionDescription* desc, std::uint32_t flags) {
    CGameNetSession* const session = this;
    ThrowIfFailed(session->play->Open(desc, flags), texts::kDPOpen);
    return EnumPlayers(session);
}

// Purpose: opens the session the DirectPlay lobby launched the game for and
// enumerates its players.
std::uint32_t framework::CGameNetSession::OpenFromLobby(std::uint32_t value) {
    DPLConnectApplication(value);
    return EnumPlayers(this);
}

std::uint32_t framework::CGameNetSession::ReportError(std::uint32_t code) {
    DebugLog(texts::kDPlayErrorReported, code);
    return code;  // the original's EAX: the code it loaded (DebugLog is a bare `ret`)
}

CPlayer* framework::CGameNetSession::CreateRemotePlayer(std::uint32_t id, const DirectPlayName* name) {
    return new CRemotePlayer(id, name);
}

std::uint32_t framework::CGameNetSession::OnCreatePlayer(const CreatePlayerMessage* message) {
    CPlayer* const player = CreateRemotePlayer(message->id, &message->name);
    player->SetDirectPlay(this);
    playerIndex.Insert(PlayerIndex{player->id, player});
    return playerIndex.length;
}

// Purpose: DirectPlay's "player created" system message: makes the
// player's record and adds it to the player index.
std::uint32_t DirectX_CGameNetSession_OnCreatePlayer(framework::CGameNetSession* self, const s3re::game::framework::CreatePlayerMessage* message) {
    return self->CGameNetSession::OnCreatePlayer(message);
}

// The messages the class has no handler for (the original's vtable: the
// shared empty function 0x582530).
void framework::CGameNetSession::OnCreateGroup(const std::uint32_t*) {}
void framework::CGameNetSession::OnDestroyGroup(const std::uint32_t*) {}
void framework::CGameNetSession::OnSetSessionDesc(const std::uint32_t*) {}
void framework::CGameNetSession::OnSetPlayerData(const std::uint32_t*) {}
void framework::CGameNetSession::OnSetGroupData(const std::uint32_t*) {}

void framework::CGameNetSession::OnSessionLost(const std::uint32_t*) {
    Win32_ThrowAssertmentFailed(
        texts::kNotSupportedYet.c_str(), texts::kNetsessionFile.c_str(), kLineSlot7);
}

void framework::CGameNetSession::OnHost(const std::uint32_t*) {
    Win32_ThrowAssertmentFailed(
        texts::kNotSupportedYet.c_str(), texts::kNetsessionFile.c_str(), kLineSlot11);
}

// Purpose: the player record of a DirectPlay id (of an unknown one: the
// first player's, as the original's checked index gives it).
s3re::game::framework::CPlayer* framework::CGameNetSession::GetPlayer(std::uint32_t id) {
    std::int32_t at = 0;
    return playerIndex.Nearest(FindIndex(id, &at) ? at : 0).player;
}

// ---------------------------------------------------------------------------
// CGameLocalPlayer
// ---------------------------------------------------------------------------

// Purpose: the local player of the game's session.
framework::CGameLocalPlayer::CGameLocalPlayer() : sessionLost(0) {
}

framework::CGameLocalPlayer::~CGameLocalPlayer() noexcept(false) {
    if (id != 0) {
        DirectX_CGameLocalPlayer_Clear(this);
    }
}

namespace {

// 0x5bd355..0x5bd416: the player's entry removed from its session's index.
void RemoveFromIndex(CPlayer* player) {
    CGameNetSession* const session = SessionOf(player);
    std::int32_t at = 0;
    if (session->FindIndex(player->id, &at)) {
        session->playerIndex.RemoveAt(at);
    }
}

}  // namespace

// Purpose: removes the local player from the session (and its index).
std::uint32_t DirectX_CGameLocalPlayer_Clear(s3re::game::framework::CPlayer* self) {
    return AsLocal(self)->CGameLocalPlayer::Clear();
}

std::uint32_t framework::CGameLocalPlayer::Clear() {
    RemoveFromIndex(this);
    if (sessionLost != 0) {
        id = 0;
    }
    try {
        return DirectX_CLocalPlayer_Clear(this);
    } catch (framework::CDirectPlayException* exception) {
        DebugLog(texts::kDPlayDestroyPlayerError, CodeOf(exception), id);
        ReportAndDelete(this, exception);
        return kAfterCatchLocalClear;
    }
}

namespace {

// GetPlayerData with the catch (the local and remote players' slot 2).
std::uint32_t GetPlayerDataCatching(CPlayer* self, void* data, std::uint32_t* size, std::uint32_t flags,
                                    std::uint32_t afterCatch) {
    CPlayer* const player = self;
    try {
        return DirectX_CPlayer_GetPlayerData(self, data, size, flags);
    } catch (framework::CDirectPlayException* exception) {
        DebugLog(texts::kDPlayGetPlayerDataError, CodeOf(exception), player->id, flags);
        ReportAndDelete(player, exception);
        *size = 0;
        return afterCatch;
    }
}

}  // namespace

std::uint32_t framework::CGameLocalPlayer::GetPlayerData(void* data, std::uint32_t* size, std::uint32_t flags) {
    return GetPlayerDataCatching(this, data, size, flags, kAfterCatchLocalGetPlayerData);
}

std::uint32_t framework::CGameLocalPlayer::Send(const CPlayer* to, std::uint32_t flags, const void* data, std::uint32_t size) {
    try {
        return DirectX_CLocalPlayer_Send(this, to, flags, data, size);
    } catch (framework::CDirectPlayException* exception) {
        if (to != nullptr) {
            DebugLog(texts::kDPlaySendError, CodeOf(exception), id, to->id, flags);
        } else {
            DebugLog(texts::kDPlaySendToAllError, CodeOf(exception), id, flags);
        }
        ReportAndDelete(this, exception);
        return kAfterCatchLocalSend;
    }
}

std::uint32_t framework::CGameLocalPlayer::GetMessageCount() {
    try {
        return DirectX_CLocalPlayer_GetMessageCount(this);
    } catch (framework::CDirectPlayException* exception) {
        std::uint32_t message = kSessionLost;
        DebugLog(texts::kDPlayGetMessageCountError, CodeOf(exception), id);
        SessionOf(this)->OnSessionLost(&message);
        delete exception;
        sessionLost = 1;
        return 0;
    }
}

void framework::CGameLocalPlayer::Create(const DirectPlayName* name, const void* data, std::uint32_t size,
                                                  std::uint32_t flags) {
    DirectX_CLocalPlayer_Create(this, name, data, size, flags);
    SessionOf(this)->playerIndex.Insert(PlayerIndex{id, this});
    sessionLost = 0;
}

std::uint8_t framework::CGameLocalPlayer::ReceiveFrom(void* data, std::uint32_t* size, CPlayer** from) {
    std::uint32_t sender = 0;
    const auto received = static_cast<std::uint8_t>(
        DirectX_CLocalPlayer_Receive(this, data, size, &sender));
    if (received != 1) {
        return received;  // AL as Receive returned it
    }
    CGameNetSession* const session = SessionOf(this);
    if (sender == 0) {
        session->OnSystemMessage(static_cast<const std::uint32_t*>(data), *size);
        return 0;
    }
    std::int32_t at = 0;
    if (!session->FindIndex(sender, &at)) {
        DebugLog(texts::kNetUnknownSender, sender);
        return 0;
    }
    if (from != nullptr) {
        *from = session->GetPlayer(sender);
    }
    return received;
}

// ---------------------------------------------------------------------------
// CGameRemotePlayer
// ---------------------------------------------------------------------------

// Purpose: the record of another computer's player in the game's session.
framework::CGameRemotePlayer::CGameRemotePlayer(std::uint32_t playerId, const DirectPlayName* name)
    : CRemotePlayer(playerId, name) {
}

framework::CGameRemotePlayer::~CGameRemotePlayer() noexcept(false) {
    if (id != 0) {
        DirectX_CGameRemotePlayer_Clear(this);
    }
}

std::uint32_t framework::CGameRemotePlayer::Clear() {
    try {
        return DirectX_CPlayer_Clear(this);
    } catch (framework::CDirectPlayException* exception) {
        DebugLog(texts::kDPlayDestroyPlayerError, CodeOf(exception), id);
        ReportAndDelete(this, exception);
        return kAfterCatchRemoteClear;
    }
}

// Purpose: clears a remote player's record (a failure is logged and
// reported).
std::uint32_t DirectX_CGameRemotePlayer_Clear(s3re::game::framework::CPlayer* self) {
    return static_cast<framework::CGameRemotePlayer*>(self)->CGameRemotePlayer::Clear();
}

std::uint32_t framework::CGameRemotePlayer::GetPlayerData(void* data, std::uint32_t* size, std::uint32_t flags) {
    return GetPlayerDataCatching(this, data, size, flags, kAfterCatchRemoteGetPlayerData);
}

std::uint32_t framework::CGameRemotePlayer::DestroyPlayer() {
    try {
        return DirectX_CRemotePlayer_DestroyPlayer(this);
    } catch (framework::CDirectPlayException* exception) {
        DebugLog(texts::kDPlayKillError, CodeOf(exception), id);
        ReportAndDelete(this, exception);
        return kAfterCatchRemoteDestroyPlayer;
    }
}

S3RE_METHOD(0x005bb410, framework::CGameNetSession::CGameNetSession);
S3RE_METHOD(0x005bb520, framework::CGameNetSession::~CGameNetSession);
S3RE_METHOD(0x005bb790, framework::CGameNetSession::Close);
S3RE_METHOD(0x005bb810, framework::CGameNetSession::Connect);
S3RE_METHOD(0x005bb840, framework::CGameNetSession::Open);
S3RE_METHOD(0x005bb910, framework::CGameNetSession::OpenFromLobby);
S3RE_FUNCTION(0x005bc950, DirectX_CGameNetSession_OnCreatePlayer);
S3RE_METHOD(0x005bd080, framework::CGameNetSession::GetPlayer);
S3RE_METHOD(0x005bd270, framework::CGameLocalPlayer::CGameLocalPlayer);
S3RE_FUNCTION(0x005bd330, DirectX_CGameLocalPlayer_Clear);
S3RE_METHOD(0x005bd960, framework::CGameRemotePlayer::CGameRemotePlayer);
S3RE_FUNCTION(0x005bd9f0, DirectX_CGameRemotePlayer_Clear);

// ---------------------------------------------------------------------------
// CGameNetSession: closing, starting, finding a session, system messages
// ---------------------------------------------------------------------------

namespace {

// DPClose's inlined throw (as ThrowIfDPFailed 0x5bb890).
[[noreturn]] void ThrowDirectPlayError(std::int32_t hr, const GameText& where) {
    throw new framework::CDirectPlayException(hr, where.c_str());
}

}  // namespace

// Purpose: closes the DirectPlay session: deletes the player records,
// closes DirectPlay and reconnects with the same connection.
void framework::CGameNetSession::DPClose() {
    DebugLog(texts::kNetCloseBegin);
    for (PlayerIndex& entry : playerIndex) {
        delete entry.player;
        entry.player = nullptr;
    }
    playerIndex.Clear();
    try {
        const std::int32_t hr = play->Close();
        if (hr != 0) {
            ThrowDirectPlayError(hr, texts::kDPClose);
        }
        Connect(CConnectionShortcut(shortcut));
    } catch (...) {
        open = 0;
        DebugLog(texts::kNetCloseEndException);
        throw;
    }
    open = 0;
    DebugLog(texts::kNetCloseEnd);
}

namespace {

// DPLGetConnectionSettings: true when the game was started by a lobby.
bool TakeConnectionSettings(CGameNetSession* session) {
    std::uint8_t settings[kConnectionSettingsBytes];
    std::uint32_t size = kConnectionSettingsBytes;
    try {
        session->DPLGetConnectionSettings(0, settings, &size);
        return true;
    } catch (framework::CDirectPlayException* exception) {
        if (CodeOf(exception) != kDPErrNotLobbied) {
            throw;
        }
        delete exception;
    }
    return false;
}

}  // namespace

// Purpose: prepares the session for a new game: empties the player index
// and the connection list, connects the DirectPlay lobby and takes its
// connection settings when a lobby started the game, else creates
// DirectPlay.
bool framework::CGameNetSession::Startup() {
    CGameNetSession* const session = this;
    session->playerIndex.Clear();
    session->shortcuts.Clear();
    DPLConnect();
    if (TakeConnectionSettings(session)) {
        session->lobbyConnected = 1;
    } else {
        session->lobbyConnected = 0;
    }
    if (session->lobbyConnected == 0) {
        DPConnect();
    }
    return true;
}

// Purpose: the description of the open session.
framework::CRunningSession framework::CGameNetSession::GetSessionDesc() {
    // DirectPlay writes the record and the texts it points to.
    union {
        std::uint8_t bytes[kConnectionSettingsBytes];
        framework::SessionDescription desc;
    } buffer;
    std::uint32_t size = kConnectionSettingsBytes;
    DPGetSessionDesc(&buffer.desc, &size);
    return CRunningSession(&buffer.desc);
}

// Purpose: looks for a session (by its instance GUID) for up to 20
// seconds; true with its description copied to `desc` when found.
std::uint8_t framework::CGameNetSession::FindSession(s3re::game::framework::SessionDescription* desc,
                                                     std::uint32_t flags) {
    CGameNetSession* const session = this;
    std::uint8_t found = 0;
    const std::uint32_t start = Milliseconds();
    std::memcpy(&session->findInstance, &desc->instance, sizeof(framework::Guid));
    session->found = 0;
    DebugLog(texts::kNetStartFindSession);
    for (;;) {
        if (Milliseconds() - start >= kFindSessionMilliseconds) {
            ThrowIfFailed(
                session->play->EnumSessions(desc, 0, CallAddress(&DirectX_CGameNetSession_MatchSession), session, flags | kEnumSessionsStopAsync),
                texts::kDPEnumSessions);
            break;
        }
        ThrowIfFailed(session->play->EnumSessions(desc, 0, CallAddress(&DirectX_CGameNetSession_MatchSession), session, flags | kEnumSessionsAsync),
                      texts::kDPEnumSessions);
        found = session->found;
        if (found != 0) {
            break;
        }
        PauseThread(kFindSessionPollMilliseconds);
    }
    DebugLog(texts::kNetStopFindSession, found);
    if (found != 0) {
        std::memcpy(desc, &session->foundDesc, sizeof(session->foundDesc));
    }
    return found;
}

// Purpose: the sessions DirectPlay finds for a session description (the
// list of running games to join).
watcom::WCValSortedVector<framework::CRunningSession> framework::CGameNetSession::EnumSessions(
    const SessionDescription& wanted, std::uint32_t enumFlags) {
    RunningSessionVector found;
    const std::int32_t hr = play->EnumSessions(&wanted, 0, CallAddress(&DirectX_CDirectPlay_CollectSession), &found, enumFlags);
    if (hr != 0) {
        ThrowDirectPlayError(hr, texts::kDPEnumSessions);
    }
    return found;
}

// Purpose: the players of a running session (asked from DirectPlay; the
// caller owns the records), or without one the players of the session's own
// index, as a sorted list.
watcom::WCPtrSortedVector<CPlayer> framework::CGameNetSession::GetPlayers(CRunningSession* runningSession) {
    PlayerVector players;
    if (runningSession == nullptr) {
        for (const PlayerIndex& entry : playerIndex) {
            players.Insert(entry.player);
        }
        return players;
    }
    // DirectPlay's players, collected through the EnumPlayers callback
    // (CollectPlayer 0x5bc770).
    playerList = &players;
    const auto* const instance = static_cast<const framework::Guid*>(runningSession->GetInstance());
    std::int32_t hr = 0;
    try {
        hr = play->EnumPlayers(instance, CallAddress(&DirectX_CGameNetSession_CollectPlayer), this, kEnumPlayersSession);
    } catch (...) {
        playerList = nullptr;
        throw;
    }
    playerList = nullptr;
    if (hr != 0) {
        ThrowDirectPlayError(hr, texts::kDPEnumPlayers);
    }
    return players;
}

void framework::CGameNetSession::OnDestroyPlayer(const std::uint32_t* message) {
    std::int32_t at = 0;
    if (FindIndex(message[2], &at)) {  // the DPSYS message's player id (+8)
        delete playerIndex[at].player;
        // (deleting the local player takes its entry out itself)
        if (FindIndex(message[2], &at)) {
            playerIndex.RemoveAt(at);
        }
    }
}

// Purpose: DPSYS_DESTROYPLAYERORGROUP: the player leaves the session: its
// record deleted and its index entry removed.
void DirectX_CGameNetSession_OnDestroyPlayer(framework::CGameNetSession* self, const std::uint32_t* message) {
    self->CGameNetSession::OnDestroyPlayer(message);
}

// Purpose: IDirectPlay4::EnumSessions callback of EnumSessions: adds each
// session found to the sorted list of running sessions; stops on the
// timeout.
std::uint32_t DirectX_CDirectPlay_CollectSession(const framework::SessionDescription* desc, std::uint32_t* /*timeout*/,
                                                 std::uint32_t flags, RunningSessionVector* list) {
    if (flags == kEnumSessionsTimedOut) {
        return 0;
    }
    list->Insert(framework::CRunningSession(desc));
    return 1;
}

// A DPCOMPOUNDADDRESSELEMENT.
struct AddressElement {
    std::uint32_t guidDataType[4];
    std::uint32_t dataSize;
    const void* data;
};
static_assert(sizeof(void*) != 4 || sizeof(AddressElement) == 0x18);

// Purpose: the connection record of a TCP/IP connection to a host (an
// Internet game): its DirectPlay address built by the lobby interface.
framework::CTCPConnectionShortcut::CTCPConnectionShortcut(const msvc6::String& host) {
    framework::CDirectPlay play;
    AddressElement elements[2];
    std::memcpy(elements[0].guidDataType, g_dpaidServiceProvider.get(), kGuidBytes);
    elements[0].dataSize = kGuidBytes;
    elements[0].data = g_dpspGuidTcpip.get();
    std::memcpy(elements[1].guidDataType, g_dpaidINet.get(), kGuidBytes);
    elements[1].dataSize = host.len + 1;
    elements[1].data = msvc6::detail::CStr(&host);
    std::uint32_t size = kAddressBufferBytes;
    std::uint8_t buffer[kAddressBufferBytes];
    play.DPLConnect();
    play.DPLCreateCompoundAddress(elements, 2, buffer, &size);
    play.DPLDisconnect();
    std::memcpy(&serviceProvider, g_dpspGuidTcpip.get(), kGuidBytes);
    connection = msvc6::GameOperatorNew(size);
    std::memcpy(connection, buffer, size);
    connectionSize = size;
    shortName = texts::kConfiguredInternetConnection.c_str();
    longName = msvc6::String(texts::kInternetConnectionTo.c_str()) + host;
}

// Purpose: dispatches a DirectPlay system message to the session's handler
// for it.
void framework::CGameNetSession::OnSystemMessage(const std::uint32_t* message,
                                                 std::uint32_t) {
    const auto known = [this](std::uint32_t id) {
        std::int32_t at = 0;
        return FindIndex(id, &at);
    };
    // message[1]: the DPPLAYERTYPE of the player / group messages (read only
    // for them, like the original).
    const auto player = [message] { return message[1] == kPlayerTypePlayer; };
    switch (message[0]) {
    case kDPSysSessionLost:
        DebugLog(texts::kDPSysSessionLost);
        OnSessionLost(message);
        return;
    case kDPSysDestroyPlayerOrGroup:
        DebugLog(texts::kDPSysDestroyPlayer);
        if (!player()) {
            OnDestroyGroup(message);
        } else if (known(message[2])) {
            OnDestroyPlayer(message);
        }
        return;
    case kDPSysCreatePlayerOrGroup:
        DebugLog(texts::kDPSysCreatePlayer);
        if (!player()) {
            OnCreateGroup(message);
        } else if (!known(message[2])) {
            OnCreatePlayer(MessageAs<framework::CreatePlayerMessage>(message));
        }
        return;
    case kDPSysHost:
        DebugLog(texts::kDPSysHost);
        OnHost(message);
        return;
    case kDPSysSetPlayerOrGroupData:
        if (player()) {
            OnSetPlayerData(message);
        } else {
            OnSetGroupData(message);
        }
        return;
    case kDPSysSetSessionDesc:
        DebugLog(texts::kDPSysSetSessionDesc);
        OnSetSessionDesc(message);
        return;
    default:
        Win32_ThrowAssertmentFailed(
            texts::kDPSysUnsupported.c_str(), texts::kNetsessionFile.c_str(), kLineUnsupportedMessage);
        return;
    }
}

S3RE_METHOD(0x005bb950, framework::CGameNetSession::DPClose);
S3RE_METHOD(0x005bb630, framework::CGameNetSession::Startup);
S3RE_METHOD(0x005bbd10, framework::CGameNetSession::GetSessionDesc);
S3RE_METHOD(0x005bbed0, framework::CGameNetSession::FindSession);
S3RE_METHOD(0x005bacb0, framework::CTCPConnectionShortcut::CTCPConnectionShortcut);
S3RE_FUNCTION(0x005bc310, DirectX_CDirectPlay_CollectSession);
S3RE_FUNCTION(0x005bcad0, DirectX_CGameNetSession_OnDestroyPlayer);
S3RE_METHOD(0x005bbd60, framework::CGameNetSession::EnumSessions);
S3RE_METHOD(0x005bbfe0, framework::CGameNetSession::GetPlayers);
S3RE_METHOD(0x005bcdc0, framework::CGameNetSession::OnSystemMessage);

// ---------------------------------------------------------------------------
// CGameNetSession: the enumeration callbacks
// ---------------------------------------------------------------------------

// Purpose: IDirectPlay4::EnumConnections callback: adds each connection
// (service provider) DirectPlay reports to the session's list.
std::uint32_t DirectX_CGameNetSession_CollectConnection(const s3re::game::framework::Guid* provider, const void* connection,
                                                        std::uint32_t size, const framework::DirectPlayName* name,
                                                        std::uint32_t flags, CGameNetSession* session) {
    session->shortcuts.Append(CConnectionShortcut(provider, connection, size, name, flags));
    return 1;
}

// Purpose: IDirectPlay4::EnumPlayers callback of GetPlayers: adds a record
// of each player to the list GetPlayers fills.
std::uint32_t DirectX_CGameNetSession_CollectPlayer(std::uint32_t id, std::uint32_t, const framework::DirectPlayName* name,
                                                    std::uint32_t, CGameNetSession* session) {
    CPlayer* const player = new framework::CRemotePlayer(id, name);
    player->SetDirectPlay(session);
    session->playerList->Insert(player);
    return 1;
}

S3RE_FUNCTION(0x005bc1a0, DirectX_CGameNetSession_CollectConnection);
S3RE_FUNCTION(0x005bc770, DirectX_CGameNetSession_CollectPlayer);

// The callbacks of Open and FindSession (b2-part2; function starts Ghidra
// missed, re/extra_functions.tsv):
//   IndexSessionPlayer 0x5bc5f0 (id, type, name, flags, CGameNetSession*)
//     stdcall ret 0x14, the EnumPlayers callback of Open / OpenFromLobby:
//     slot 2 CreateRemotePlayer(id, name) (null: ThrowOutOfMemory("lpPlayer",
//     line 596)), its session set (0x5c0ee0), a local CPlayerIndex built
//     from it (0x5bd220) and inserted into the index (InsertIndex), the local
//     destroyed (0x59f200, an empty function). EAX = 1 (go on).
//   MatchSession 0x5bc580 (DPSESSIONDESC2*, timeout*, flags,
//     CGameNetSession*) stdcall ret 0x10, the EnumSessions callback of
//     FindSession: DPESC_TIMEDOUT (flags 1): found = 0, EAX 0 (stop).
//     Otherwise a description whose guidInstance (+8) is the one looked for
//     (+0x94) is copied to +0xa4 (0x50 bytes), found = 1, DebugLog("NET:
//     Found session"), EAX 0; any other: EAX 1 (go on).
namespace {

constexpr std::uint32_t kDescInstanceOffset = 8;    // DPSESSIONDESC2::guidInstance

}  // namespace

// Purpose: IDirectPlay4::EnumPlayers callback of Open: adds a record of
// each player already in the joined session to the player index.
std::uint32_t DirectX_CGameNetSession_IndexSessionPlayer(std::uint32_t id, std::uint32_t, const framework::DirectPlayName* name,
                                                         std::uint32_t, CGameNetSession* session) {
    framework::CPlayer* const player =
        session->CreateRemotePlayer(id, name);
    player->SetDirectPlay(session);
    session->playerIndex.Insert(PlayerIndex{player->id, player});
    return 1;
}

// Purpose: IDirectPlay4::EnumSessions callback of FindSession: stops the
// search when the session looked for shows up and keeps its description.
std::uint32_t DirectX_CGameNetSession_MatchSession(const std::uint8_t* desc, std::uint32_t,
                                                   std::uint32_t flags, CGameNetSession* session) {
    if (flags == kEnumSessionsTimedOut) {
        session->found = 0;
        return 0;
    }
    if (std::memcmp(desc + kDescInstanceOffset, &session->findInstance, sizeof(session->findInstance)) != 0) {
        return 1;
    }
    std::memcpy(&session->foundDesc, desc, sizeof(session->foundDesc));
    session->found = 1;
    DebugLog(texts::kNetFoundSession);
    return 0;
}

S3RE_FUNCTION(0x005bc5f0, DirectX_CGameNetSession_IndexSessionPlayer);
S3RE_FUNCTION(0x005bc580, DirectX_CGameNetSession_MatchSession);

// ---------------------------------------------------------------------------
// CGameNetSession::GetConnections
// ---------------------------------------------------------------------------

namespace {

// Connects through connection `i`: false when this kind of connection isn't there.
bool TryConnectAt(CGameNetSession* session, std::uint32_t i) {
    try {
        session->Connect(CConnectionShortcut(session->shortcuts[i]));
        return true;
    } catch (framework::CDirectPlayException* exception) {
        if (CodeOf(exception) != kDPErrUnavailable) {
            throw;
        }
        delete exception;
        return false;
    }
}

}  // namespace

// Purpose: the list of connections (service providers) DirectPlay offers
// for the game; built on the first call, without the ones that cannot be
// used.
watcom::WCValOrderedVector<CConnectionShortcut>& framework::CGameNetSession::GetConnections() {
    if (shortcuts.length != 0) {
        return shortcuts;
    }
    const bool created = play == nullptr;
    if (created) {
        DPConnect();
    }
    const bool anyApplication = std::memcmp(application, &g_guidNull, sizeof(framework::Guid)) == 0;
    DPEnumConnections(anyApplication ? nullptr : application, CallAddress(&DirectX_CGameNetSession_CollectConnection), this,
                      kEnumConnectionsFlags);
    for (std::uint32_t i = 0; i < shortcuts.length;) {
        if (TryConnectAt(this, i)) {
            ++i;
        } else {
            shortcuts.RemoveAt(static_cast<std::int32_t>(i));
        }
    }
    if (created) {
        DPDisconnect();
    }
    return shortcuts;
}

S3RE_METHOD(0x005bbb00, framework::CGameNetSession::GetConnections);

}  // namespace s3re::game
