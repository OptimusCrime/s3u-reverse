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
#include "game/framework/local_player.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/callee_stub.h"
#include "test/scene.h"
#include "watcom/vector_base.h"
#include "game/call.h"
#include "game/replacements.h"
#include "game/fileformats/map_file_test_support.h"
#include "game/framework/directx_sound.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/framework/running_session.h"
#include "watcom/value_vectors.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_class.h"
#include "watcom/error_hook.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall ElementVectorDestructor_4627b0(VectorBase* self, void*);  // ../watcom/vectors_sessions.cpp
std::uint32_t __fastcall VectorDestructor_5bdbd0(VectorBase* self, void*);         // ../watcom/vectors_sessions.cpp
std::uint32_t __fastcall ConnectionShortcutVector_BareResize(VectorBase* self, void*,
                                                             std::uint32_t n);     // ../watcom/vector_copies.cpp
std::uint32_t __fastcall ElementVectorDestructor_5bde60(VectorBase* self, void*);  // ../watcom/vectors_sessions.cpp
std::uint32_t __fastcall ElementVectorDestructor_4629a0(VectorBase* self, void*);  // ../watcom/vectors_sessions.cpp
std::uint32_t __fastcall RunningSessionVector_CopyPart(VectorBase* self, void*,
                                                       const VectorBase* from);  // ../watcom/running_session_vector.cpp
VectorBase* __fastcall BareVectorConstructor_499690(VectorBase* self, void*,
                                                    std::uint32_t capacity);  // ../watcom/vectors_sessions.cpp
std::uint32_t __fastcall VectorDestructor_5bdf70(VectorBase* self, void*);    // ../watcom/vectors_sessions.cpp
std::uint32_t __fastcall VectorDestructor_462b00(VectorBase* self, void*);    // ../watcom/vectors_sessions.cpp
std::uint32_t __fastcall Record8Vector_FixIndex(VectorBase* self, void*,
                                                std::uint32_t index);  // ../watcom/record8_vector.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index,
                                            std::uint32_t value);  // ../watcom/vector_insert.cpp
void __fastcall VectorBaseCopy_4732f0(VectorBase* self, void*,
                                      const VectorBase* from);  // ../watcom/skiplist_nodes2.cpp
VectorBase* __fastcall VectorConstructor_462c70(VectorBase* self, void*, std::uint32_t capacity,
                                                std::uint32_t grow);  // ../watcom/vectors_sessions.cpp
VectorBase* __fastcall VectorConstructor_468330(VectorBase* self, void*, std::uint32_t capacity,
                                                std::uint32_t grow);  // ../watcom/vectors_sessions.cpp
}  // namespace s3re::watcom

namespace s3re::msvc6 {
void __cdecl JmpThunk_5bd9e0();                                             // ../msvc6/thunks_adjustor.cpp (naked)
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall GetMemberDword18(void* self, void* /*edx*/);            // framework/win32_exception_copies.cpp
void __fastcall DirectX_CConnectionShortcut_Destroy(s3re::game::framework::CConnectionShortcut* self, void*);  // framework/directx_netsession.cpp
void __fastcall DirectX_CDirectPlay_Destroy(s3re::game::framework::CDirectPlay* self, void* /*edx*/);  // framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CGameNetSession_Close(framework::CGameNetSession* self, void*);  // framework/directx_netsession_game.cpp
void __fastcall DirectX_CGameNetSession_DPClose(framework::CGameNetSession* self, void*);         // framework/directx_netsession_game.cpp
s3re::game::framework::CConnectionShortcut* __fastcall DirectX_CConnectionShortcut_Assign(
    framework::CConnectionShortcut* self, void*, const framework::CConnectionShortcut* other);  // framework/directx_netsession.cpp
s3re::game::framework::CPlayer* __fastcall DirectX_CRemotePlayer_Construct(
    s3re::game::framework::CPlayer* self, void*, std::uint32_t id, const framework::DirectPlayName* name);  // framework/directx_play_players.cpp
std::uint32_t __fastcall DirectX_CPlayer_Clear(framework::CPlayer* self, void* edx);  // framework/framework_helpers.cpp
std::uint32_t __fastcall DirectX_CPlayer_GetPlayerData(framework::CPlayer* self, void* edx, void* data, std::uint32_t* size,
                                                       std::uint32_t flags);  // framework/directx_play.cpp
s3re::game::framework::CPlayer* __fastcall DirectX_CLocalPlayer_Construct(s3re::game::framework::CPlayer* self, void*);                // framework/directx_play_players.cpp
void __fastcall DirectX_CGameLocalPlayer_Destroy(s3re::game::framework::CPlayer* self, void*);  // framework/directx_netsession_game.cpp
void __fastcall DirectX_CLocalPlayer_Destroy(s3re::game::framework::CPlayer* self, void*);      // framework/directx_play_players.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_Clear(s3re::game::framework::CPlayer* self, void*);
std::uint32_t __fastcall DirectX_CGameLocalPlayer_Clear(s3re::game::framework::CPlayer* self, void*);  // framework/directx_netsession_game.cpp
std::uint32_t __fastcall DirectX_CGameNetSession_ResizeIndex(watcom::VectorBase* self, void*, std::uint32_t count);  // below
std::uint32_t __fastcall DirectX_CGameRemotePlayer_Clear(
    s3re::game::framework::CPlayer* self, void*);  // framework/directx_netsession_game.cpp        // framework/directx_play_players.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_Send(s3re::game::framework::CPlayer* self, void*, const framework::CPlayer* to, std::uint32_t flags,
                                                   const void* data,
                                                   std::uint32_t size);            // framework/directx_play_players.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_GetMessageCount(s3re::game::framework::CPlayer* self, void*);  // framework/directx_play_players.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_Create(s3re::game::framework::CLocalPlayer* self, void*, const framework::DirectPlayName* name,
                                                     const void* data, std::uint32_t size,
                                                     std::uint32_t flags);  // framework/directx_play_players.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_Receive(s3re::game::framework::CPlayer* self, void*, void* data, std::uint32_t* size,
                                                      std::uint32_t* from);  // framework/directx_play_players.cpp
void __fastcall DirectX_CGameNetSession_OnSystemMessage(framework::CGameNetSession* self, void*, const std::uint32_t* message,
                                                        std::uint32_t);         // framework/directx_netsession_game.cpp
void __fastcall DirectX_CGameRemotePlayer_Destroy(s3re::game::framework::CPlayer* self, void*);  // framework/directx_netsession_game.cpp
std::uint32_t __fastcall DirectX_CRemotePlayer_DestroyPlayer(s3re::game::framework::CPlayer* self, void*);  // framework/directx_play_players.cpp
s3re::game::framework::CDirectPlayException* __fastcall DirectX_CDirectPlayException_Construct(s3re::game::framework::CDirectPlayException* self, void* /*edx*/, std::int32_t hr, const char* where,
                                                        std::uint32_t mostDerived);  // framework/directx_input.cpp
s3re::game::framework::CRunningSession* __fastcall DirectX_CRunningSession_ConstructFromDescription(s3re::game::framework::CRunningSession* self, void* /*edx*/,
                                              const s3re::game::framework::SessionDescription* desc);                // framework/string_members.cpp
const void* __fastcall DirectX_CRunningSession_GetInstance(s3re::game::framework::CRunningSession* self, void*);  // framework/directx_netsession.cpp
std::uint32_t __fastcall RunningSessionVector_Resize(s3re::watcom::VectorBase* self, void*, std::uint32_t n);  // net/net_small.cpp
s3re::game::framework::CRunningSession* __fastcall DirectX_CRunningSession_Assign(s3re::game::framework::CRunningSession* self, void* /*edx*/, const s3re::game::framework::CRunningSession* x);  // framework/string_members.cpp
void __fastcall DestroyStringMember50_45f060(s3re::game::framework::CRunningSession* self, void* /*edx*/);               // framework/string_members.cpp
framework::CConnectionShortcut* __fastcall DirectX_CConnectionShortcut_CopyConstruct(
    s3re::game::framework::CConnectionShortcut* self, void*, const framework::CConnectionShortcut* other);  // framework/directx_netsession.cpp
void NoOp();                                                          // ai/ai_constant_slots.cpp
std::uint32_t __stdcall DirectX_ThrowIfDPFailed(std::int32_t hr, const char* where);  // graphics/directx_surface.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // framework/win32_errors.cpp
framework::CPlayer* __fastcall DirectX_CPlayer_Construct(s3re::game::framework::CPlayer* self, void* /*edx*/, std::uint32_t id, msvc6::String name0c,
                                           msvc6::String name1c);  // framework/directx_play.cpp

namespace {

using framework::CConnectionShortcut;
using framework::CGameNetSession;
using framework::CPlayer;
using PlayerIndex = framework::SessionPlayerIndex;
using watcom::VectorBase;

constexpr std::uintptr_t kDirectPlayConstruct = 0x005c0700;   // CDirectPlay::CDirectPlay
constexpr std::uintptr_t kDirectPlayDestroy = 0x005c0740;     // CDirectPlay::~CDirectPlay
constexpr std::uintptr_t kShortcutConstructEmpty = 0x005ba300;
constexpr std::uintptr_t kShortcutDestroy = 0x005ba7b0;
constexpr std::uintptr_t kShortcutAssign = 0x005ba9c0;
constexpr std::uintptr_t kShortcutVectorDestroy = 0x004627b0;  // ~WCValOrderedVector<CConnectionShortcut>
constexpr std::uintptr_t kIndexVectorDestroy = 0x005bdbd0;     // ~WCValSortedVector<CPlayerIndex>
constexpr std::uintptr_t kShortcutBareResize = 0x00463c10;     // WCBareVectorBase<CConnectionShortcut>::resize
constexpr std::uintptr_t kSessionClose = 0x005bb790;
constexpr std::uintptr_t kDPClose = 0x005bb950;
constexpr std::uintptr_t kReleasePlay = 0x005c2030;            // releases the interface at +4
constexpr std::uintptr_t kDPConnect = 0x005c07f0;
constexpr std::uintptr_t kDPInitializeConnection = 0x005c08d0;
constexpr std::uintptr_t kDPLConnectApplication = 0x005c0af0;
constexpr std::uintptr_t kThrowIfDPFailed = 0x005bb890;        // stdcall (hr, where)
constexpr std::uintptr_t kRemotePlayerConstruct = 0x005c14d0;  // CRemotePlayer(id, name)
constexpr std::uintptr_t kPlayerSetDirectPlay = 0x005c0ee0;
constexpr std::uintptr_t kPlayerClear = 0x005c0ef0;
constexpr std::uintptr_t kPlayerGetPlayerData = 0x005c0f30;
constexpr std::uintptr_t kPlayerDestroy = 0x005c0d20;          // ~CPlayer
constexpr std::uintptr_t kLocalConstruct = 0x005c1140;
constexpr std::uintptr_t kLocalDestroy = 0x005c1220;
constexpr std::uintptr_t kLocalCreate = 0x005c12d0;
constexpr std::uintptr_t kLocalClear = 0x005c1350;
constexpr std::uintptr_t kLocalReceive = 0x005c1380;
constexpr std::uintptr_t kLocalSend = 0x005c13f0;
constexpr std::uintptr_t kLocalGetMessageCount = 0x005c1450;
constexpr std::uintptr_t kRemoteDestroyPlayer = 0x005c1560;
constexpr std::uintptr_t kGameLocalClear = 0x005bd330;
constexpr std::uintptr_t kGameLocalDestroy = 0x005bd2c0;
#if S3RE_WITH_TESTS
constexpr std::uintptr_t kGameLocalConstruct = 0x005bd270;
constexpr std::uintptr_t kEventConstruct = 0x0060c510;  // Win32::CEvent::CEvent
constexpr std::uintptr_t kEventCreate = 0x0060c530;     // Win32::CEvent::Create
#endif  // S3RE_WITH_TESTS
constexpr std::uintptr_t kGameRemoteClear = 0x005bd9f0;
constexpr std::uintptr_t kGameRemoteDestroy = 0x005bd980;
#if S3RE_WITH_TESTS
constexpr std::uintptr_t kGameRemoteConstruct = 0x005bd960;
constexpr std::uintptr_t kGameNetSessionConstruct = 0x005bb410;
constexpr std::uintptr_t kGameNetSessionDestroy = 0x005bb520;
constexpr std::uintptr_t kTcpShortcutConstruct = 0x005bacb0;
#endif  // S3RE_WITH_TESTS
constexpr std::uintptr_t kSessionGetPlayer = 0x005bd080;
constexpr std::uintptr_t kSessionSystemMessage = 0x005bcdc0;
constexpr std::uintptr_t kIndexDeletePlayer = 0x005bd240;
S3RE_CODE_CONSTANT std::uintptr_t kShortcutConstruct = S3RE_CODE(0x005ba380, DirectX_CConnectionShortcut_Construct);      // CConnectionShortcut(provider, data, size, name, flags)
constexpr std::uintptr_t kShortcutCopyConstruct = 0x005ba5f0;
S3RE_CODE_CONSTANT std::uintptr_t kPlayerListResize = S3RE_CODE(0x00429a00, PtrVector_Resize);       // WCBareVectorBase<CPlayer*>::resize
constexpr std::uintptr_t kDPEnumConnections = 0x005c0890;      // (application GUID*, callback, context, flags)
constexpr std::uintptr_t kDirectPlayExceptionConstruct = 0x005bfdb0;  // CDirectPlayException(hr, where, 1)
constexpr std::uint32_t kDirectPlayExceptionBytes = 0x20;
constexpr std::uintptr_t kSessionConnect = 0x005bb810;
constexpr std::uintptr_t kDPLConnect = 0x005c0830;
constexpr std::uintptr_t kDPLGetConnectionSettings = 0x005c0a90;
constexpr std::uintptr_t kDPGetSessionDesc = 0x005c0900;
constexpr std::uintptr_t kSessionDescConstruct = 0x005bb0b0;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;
constexpr std::uintptr_t kDebugLog = 0x00428720;
S3RE_CODE_CONSTANT std::uint32_t kEnumPlayersCallback = S3RE_CODE(0x005bc5f0, DirectX_CGameNetSession_IndexSessionPlayer);
S3RE_CODE_CONSTANT std::uint32_t kEnumSessionsCallback = S3RE_CODE(0x005bc580, DirectX_CGameNetSession_MatchSession);
constexpr std::uint32_t kDPErrNotLobbied = 0x8877042Eu;      // DPERR_NOTLOBBIED
constexpr std::uint32_t kDPErrUnavailable = 0x887700FAu;     // DPERR_UNAVAILABLE (a connection that cannot be used)
S3RE_CODE_CONSTANT std::uint32_t kCollectConnectionCallback = S3RE_CODE(0x005bc1a0, DirectX_CGameNetSession_CollectConnection);
constexpr std::uint32_t kEnumConnectionsFlags = 1;           // DPCONNECTION_DIRECTPLAY
constexpr std::uint32_t kEnumSessionsAsync = 0x10;           // DPENUMSESSIONS_ASYNC
// CDirectPlay::EnumSessions 0x5bbd60 (r18-part5)
constexpr std::uintptr_t kRunningSessionsConstruct = 0x00499690;  // WCBareVectorBase<CRunningSession>(capacity)
constexpr std::uintptr_t kRunningSessionsCopyPart = 0x00463dd0;
constexpr std::uintptr_t kRunningSessionsDestroy = 0x004629a0;    // ~WCValSortedVector<CRunningSession>
constexpr std::uintptr_t kRunningSessionsBareDestroy = 0x005bde60;  // ~WCBareVectorBase<CRunningSession>
constexpr std::uintptr_t kStringDestroy = 0x00401b60;              // std::string::~string
S3RE_CODE_CONSTANT std::uint32_t kCollectSessionCallback = S3RE_CODE(0x005bc310, DirectX_CDirectPlay_CollectSession);
constexpr std::uint32_t kRunningSessionsCapacity = 10;
constexpr std::uint32_t kRunningSessionsGrow = 5;
constexpr std::uint32_t kRunningSessionBytes = 0x60;
constexpr std::uint32_t kRunningSessionName = 0x50;  // the element's std::string
// CDirectPlay::GetPlayers 0x5bbfe0 (r18-part5)
constexpr std::uintptr_t kPlayerVectorConstruct = 0x00462c70;  // WCSortedVectorBase<void*>(capacity, grow)
constexpr std::uintptr_t kPlayerVectorConstructEmpty = 0x00468330;  // WCVectorBase<void*>(0, 0)
constexpr std::uintptr_t kPlayerVectorCopyPart = 0x004732f0;
constexpr std::uintptr_t kPlayerVectorDestroy = 0x00462b00;    // ~WCPtrSortedVector<CPlayer>
constexpr std::uintptr_t kPlayerVectorBareDestroy = 0x005bdf70;  // ~WCBareVectorBase<void*>
constexpr std::uintptr_t kIndexFixIndex = 0x004729a0;          // the index's checked operator[]
S3RE_CODE_CONSTANT std::uint32_t kCollectPlayerCallback = S3RE_CODE(0x005bc770, DirectX_CGameNetSession_CollectPlayer);
constexpr std::uint32_t kEnumPlayersSession = 0x80;            // DPENUMPLAYERS_SESSION
constexpr std::uint32_t kPlayerVectorCapacity = 10;
constexpr std::uint32_t kPlayerVectorGrow = 5;
constexpr std::uint32_t kPlayerVectorExceptions = 0x6e;
// CGameNetSession::OnDestroyPlayer 0x5bcad0 (r18-part5)
constexpr std::uintptr_t kPlayerConstructNamed = 0x005c0bb0;  // CPlayer(id, string, string)
constexpr std::uint32_t kWholeString = 0xFFFFFFFFu;
// CollectSession 0x5bc310 (r18-part5)
constexpr std::uintptr_t kSessionDestroy = 0x0045f060;        // ~CRunningSession
constexpr std::uintptr_t kRunningSessionsResize = 0x00463bc0;
constexpr std::uint32_t kEnumSessionsTimedOut = 1;            // DPESC_TIMEDOUT
// CTCPConnectionShortcut(host) 0x5bacb0 (r18-part5)
constexpr std::uintptr_t kDPLCreateCompoundAddress = 0x005c0a50;
constexpr std::uintptr_t kDPLDisconnect = 0x005c0870;
constexpr std::uintptr_t kStringTidyFree = 0x00401d20;
constexpr std::uint32_t kLineTcpConnection = 197;
constexpr std::uint32_t kAddressBufferBytes = 0x400;
constexpr std::uint32_t kGuidBytes = 16;
constexpr std::uint32_t kEnumSessionsStopAsync = 0x20;       // DPENUMSESSIONS_STOPASYNC
constexpr std::uint32_t kFindSessionMilliseconds = 20000;
constexpr std::uint32_t kFindSessionPollMilliseconds = 250;
constexpr std::uint32_t kShortcutListExceptions = 0x6e;      // WCExcept flags set by Startup
constexpr std::uint32_t kPlayerIndexExceptions = 0x6f;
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

constexpr std::uint32_t kIndexCapacity = 10;
constexpr std::uint32_t kListGrow = 5;
constexpr std::uint32_t kLineCreatePlayer = 644;
constexpr std::uint32_t kLineCollectPlayer = 621;
constexpr std::uint32_t kLineSlot7 = 677;
constexpr std::uint32_t kLineSlot11 = 684;
constexpr std::uint32_t kSessionLost = 0x31;  // DPSYS_SESSIONLOST

// Find modes of the sorted vector (the second argument; meaning from use).
constexpr std::uint32_t kFindAny = 0;
constexpr std::uint32_t kFindExact = 1;
constexpr std::uint32_t kFindInsert = 3;

std::uint32_t ThrowIfFailed(std::int32_t hr, const GameText& where) {
    using Fn = std::uint32_t(__stdcall*)(std::int32_t hr, const char* where);
    return S3RE_CALL(kThrowIfDPFailed, DirectX_ThrowIfDPFailed)(hr, where.c_str());
}

template <typename... Args>
void DebugLog(const GameText& format, Args... args) {
    S3RE_CALL(kDebugLog, Hooked_DebugLog)(format.c_str(), static_cast<std::uint32_t>(args)...);
}

CGameNetSession* AsSession(void* self) { return static_cast<CGameNetSession*>(self); }
framework::CGameLocalPlayer* AsLocal(CPlayer* self) { return static_cast<framework::CGameLocalPlayer*>(self); }
// The session a player belongs to (its CDirectPlay is a CGameNetSession).
CGameNetSession* SessionOf(const CPlayer* player) { return static_cast<CGameNetSession *>(player->directPlay); }

using PlayerIndexVector = watcom::ValueVector<PlayerIndex>;
using ShortcutVector = watcom::ValueVector<CConnectionShortcut>;
using RunningSessionVector = watcom::ValueVector<framework::CRunningSession>;
using PlayerVector = watcom::ValueVector<CPlayer*>;

// The sorted index's find (its vtable slot 3): true when found; the
// position in *at.
bool Find(VectorBase* index, const void* key, std::uint32_t mode, std::int32_t* at) {
    return index->Find(key, mode, at) != 0;
}

// The index entry of `id`: found (mode 0) when the index is not empty.
bool Contains(VectorBase* index, std::uint32_t id) {
    const PlayerIndex key{id, nullptr};
    std::int32_t at = 0;
    return index->length != 0 && Find(index, &key, kFindAny, &at);
}

// ResizeIndex (0x5bdcb0) as our code calls it (the original inlines a
// copy of it in places; its calls are not observable).
std::uint32_t Resize(VectorBase* index, std::uint32_t count);

// InsertIndex (see the file comment), for the sorted vectors of `T`
// (`resize`: their bare resize). EAX: the new filled, or 0.
template <typename T, typename Vector>
std::uint32_t InsertSorted(watcom::ValueVector<T>* index, const T& entry,
                           std::uint32_t(__fastcall* resize)(Vector* self, void* edx, std::uint32_t capacity)) {
    std::int32_t at = 0;
    if (index->length != 0) {
        Find(index, &entry, kFindInsert, &at);
    }
    if (at > static_cast<std::int32_t>(index->length)) {
        at = static_cast<std::int32_t>(index->length);
    } else if (at < 0) {
        at = 0;
    }
    if (index->length == index->capacity) {
        if (index->grow == 0) {
            return 0;
        }
        const std::uint32_t capacity = index->capacity + index->grow;
        if (resize(index, nullptr, capacity) == 0) {
            return 0;
        }
        if (index->length > capacity) {
            index->length = capacity;
        }
    }
    T* const entries = index->Elements();
    const auto length = static_cast<std::int32_t>(index->length);
    // The original tests the slot's address for null (as integers here: the
    // compiler may not drop the test).
    const auto slotAddress = [index](std::int32_t n) {
        return reinterpret_cast<std::uintptr_t>(index->data) +
               static_cast<std::uint32_t>(n) * static_cast<std::uint32_t>(sizeof(T));
    };
    if (at == length) {
        if (slotAddress(at) != 0) {
            entries[at] = entry;
        }
    } else {
        if (slotAddress(length) != 0) {
            entries[length] = entries[length - 1];
        }
        for (std::int32_t i = length - 2; i >= at; --i) {
            entries[i + 1] = entries[i];
        }
        entries[at] = entry;
    }
    ++index->length;
    return static_cast<std::uint32_t>(++index->filled);
}

std::uint32_t InsertIndex(PlayerIndexVector* index, const PlayerIndex& entry) {
    return InsertSorted(index, entry, S3RE_CALL(0x005bdcb0, DirectX_CGameNetSession_ResizeIndex));
}

// Removes the entry at `at` (the entries above it moved down).
void RemoveIndexAt(PlayerIndexVector* index, std::int32_t at) {
    PlayerIndex* const entries = index->Elements();
    for (std::int32_t i = at; i < static_cast<std::int32_t>(index->length) - 1; ++i) {
        entries[i] = entries[i + 1];
    }
    --index->length;
    --index->filled;
}

// The catch of the players' members: a CDirectPlayException* (recorded in
// *caught).
struct CaughtException {
    bool caught = false;
    void* object = nullptr;  // the thrown pointer (may be null: ThrowIfDPFailed throws a null one when
                             // operator new fails)
};

int DirectPlayExceptionFilter(const EXCEPTION_RECORD* record, CaughtException* caught) {
    static constexpr char kName[] = ".PAVCDirectPlayException@DirectX@@";
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCDirectPlayExceptionPointer, kName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    caught->caught = true;
    caught->object = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

std::uint32_t CodeOf(void* exception) { return static_cast<framework::CException*>(exception)->GetCode(); }

// The end of every catch: the code reported to the session (its slot 1),
// the exception deleted.
void ReportAndDelete(const CPlayer* player, void* exception) {
    SessionOf(player)->ReportError(CodeOf(exception));
    msvc6::DeleteCaughtException(exception);
}

// A call guarded by the catch; *caught is the exception when it threw.
template <typename Body>
std::uint32_t Guarded(Body body, CaughtException* caught) {
    std::uint32_t eax = 0;
    __try {
        eax = body();
    } __except (DirectPlayExceptionFilter(GetExceptionInformation()->ExceptionRecord, caught)) {
    }
    return eax;
}

// The destructors' frames: a throw from the body unwinds the base part
// (`unwind`) first, then lets the exception pass.
template <typename Self, typename Target>
int UnwindThen(Target unwind, Self* self) {
    unwind(self, nullptr);
    return EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace

// ---------------------------------------------------------------------------
// CGameNetSession
// ---------------------------------------------------------------------------

framework::CGameNetSession::CGameNetSession(const Guid* applicationGuid) {
    S3RE_ORIGINAL_VTABLE(this, kCGameNetSession);
    watcom::ConstructVector(&playerIndex, kIndexCapacity, kListGrow, sizeof(PlayerIndex),
                            vtables::kWCBareVectorBase_NetPlayerIndex, vtables::kWCValSortedVector_NetPlayerIndex);
    watcom::ConstructVector(&shortcuts, kIndexCapacity, kListGrow, sizeof(CConnectionShortcut),
                            vtables::kWCBareVectorBase_CConnectionShortcut, vtables::kWCValOrderedVector_CConnectionShortcut);
    application = applicationGuid;
    open = 0;
    shortcut->ConstructEmpty();
    playerList = nullptr;
}

// Purpose: the game's DirectPlay session object (empty player index and
// connection list, no connection chosen).
s3re::game::framework::CGameNetSession* __fastcall DirectX_CGameNetSession_Construct(s3re::game::framework::CGameNetSession* self, void*, const s3re::game::framework::Guid* application) {
    return ::new (self) CGameNetSession(application);
}

namespace {

int UnwindSession(CGameNetSession* session) {
    session->shortcut->Destroy();
    S3RE_CALL(kShortcutVectorDestroy, watcom::ElementVectorDestructor_4627b0)(&session->shortcuts, nullptr);
    S3RE_CALL(kIndexVectorDestroy, watcom::VectorDestructor_5bdbd0)(&session->playerIndex, nullptr);
    return EXCEPTION_CONTINUE_SEARCH;  // (then the CDirectPlay part, by the C++ destructor)
}

void CloseUnwinding(CGameNetSession* session) {
    __try {
        session->Close();
    } __finally {
        if (AbnormalTermination()) {
            UnwindSession(session);
        }
    }
}

}  // namespace

framework::CGameNetSession::~CGameNetSession() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCGameNetSession);
    msvc6::DestroyingBaseOnFault([this] { CloseUnwinding(this); }, [this] { this->CDirectPlay::~CDirectPlay(); });
    shortcut->Destroy();
    shortcuts.vtable = vtables::kWCBareVectorBase_CConnectionShortcut;
    if (shortcuts.data != 0) {
        for (std::int32_t i = 0; i < shortcuts.filled; ++i) {
            DestructorOf(&shortcuts[static_cast<std::uint32_t>(i)]).DeletingDestructor(0);
        }
        msvc6::GameOperatorDelete(shortcuts.Elements());
    }
    shortcuts.vtable = vtables::kWCExcept;
    playerIndex.vtable = vtables::kWCBareVectorBase_NetPlayerIndex;
    if (playerIndex.data != 0) {
        msvc6::GameOperatorDelete(playerIndex.Elements());
    }
    playerIndex.vtable = vtables::kWCExcept;
}

// Purpose: destructor of the session (closes it, frees the lists).
void __fastcall DirectX_CGameNetSession_Destroy(s3re::game::framework::CGameNetSession* self, void*) {
    self->CGameNetSession::~CGameNetSession();
}

// Purpose: destroys the session object and frees it when asked.
framework::CGameNetSession* __fastcall DirectX_CGameNetSession_ScalarDeletingDestructor(framework::CGameNetSession* self, void*, std::uint32_t flags) {
    self->Destroy();
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

namespace {

// The index emptied (clear(), inlined): the block freed, filled kept only
// when negative (the library's quirk), no entries.
void ClearIndex(PlayerIndexVector* index) {
    const std::int32_t kept = index->filled < 0 ? index->filled : 0;
    msvc6::GameOperatorDelete(index->Elements());
    index->filled = kept;
    index->data = 0;
    index->capacity = 0;
    index->length = 0;
}

}  // namespace

// Purpose: closes the session: DPClose when one is open, the player index
// and the connection list emptied.
std::uint32_t __fastcall DirectX_CGameNetSession_Close(framework::CGameNetSession* self, void*) {
    CGameNetSession* const session = self;
    if (session->open != 0) {
        self->DPClose();
    }
    ClearIndex(&session->playerIndex);
    const std::uint32_t eax =
        S3RE_CALL(kShortcutBareResize, watcom::ConnectionShortcutVector_BareResize)(&session->shortcuts, nullptr, 0);
    session->shortcuts.length = 0;
    return eax;
}

// Purpose: connects DirectPlay through a connection (service provider and
// address) and remembers it.
framework::CConnectionShortcut* __fastcall DirectX_CGameNetSession_Connect(framework::CGameNetSession* self, void*, const CConnectionShortcut* shortcut) {
    self->DPDisconnect();
    self->DPConnect();
    self->DPInitializeConnection(shortcut->connection, 0);
    return self->shortcut->Assign(shortcut);
}

namespace {

std::uint32_t EnumPlayers(CGameNetSession* session) {
    session->open = 1;
    const std::int32_t hr = session->play->EnumPlayers(nullptr, kEnumPlayersCallback, session, 0);
    return ThrowIfFailed(hr, texts::kDPEnumPlayers);
}

}  // namespace

// Purpose: opens (joins or hosts) a session and enumerates its players.
std::uint32_t __fastcall DirectX_CGameNetSession_Open(framework::CGameNetSession* self, void*, s3re::game::framework::SessionDescription* desc, std::uint32_t flags) {
    CGameNetSession* const session = self;
    ThrowIfFailed(session->play->Open(desc, flags), texts::kDPOpen);
    return EnumPlayers(session);
}

// Purpose: opens the session the DirectPlay lobby launched the game for and
// enumerates its players.
std::uint32_t __fastcall DirectX_CGameNetSession_OpenFromLobby(framework::CGameNetSession* self, void*, std::uint32_t value) {
    self->DPLConnectApplication(value);
    return EnumPlayers(self);
}

std::uint32_t framework::CGameNetSession::ReportError(std::uint32_t code) {
    DebugLog(texts::kDPlayErrorReported, code);
    return code;  // the original's EAX: the code it loaded (DebugLog is a bare `ret`)
}

// Purpose: logs a DirectPlay error code a player reported.
std::uint32_t __fastcall DirectX_CGameNetSession_ReportError(framework::CGameNetSession* self, void*, std::uint32_t code) {
    return self->CGameNetSession::ReportError(code);
}

namespace {

int FreeBlock(void* block) {
    msvc6::GameOperatorDelete(block);
    return EXCEPTION_CONTINUE_SEARCH;
}

CPlayer* ConstructRemote(void* block, std::uint32_t id, const framework::DirectPlayName* name) {
    CPlayer* made = nullptr;
    __try {
        made = S3RE_CALL(kRemotePlayerConstruct, DirectX_CRemotePlayer_Construct)(static_cast<CPlayer*>(block), nullptr, id, name);
    } __finally {
        if (AbnormalTermination()) {
            FreeBlock(block);
        }
    }
    return made;
}

}  // namespace

CPlayer* framework::CGameNetSession::CreateRemotePlayer(std::uint32_t id, const DirectPlayName* name) {
    void* const block = msvc6::GameOperatorNew(sizeof(CRemotePlayer));
    if (block == nullptr) {
        return nullptr;
    }
    return ConstructRemote(block, id, name);
}

// Purpose: makes the record of a player another computer created.
s3re::game::framework::CPlayer* __fastcall DirectX_CGameNetSession_CreateRemotePlayer(framework::CGameNetSession* self, void*, std::uint32_t id,
                                                                   const s3re::game::framework::DirectPlayName* name) {
    return self->CGameNetSession::CreateRemotePlayer(id, name);
}

std::uint32_t framework::CGameNetSession::OnCreatePlayer(const CreatePlayerMessage* message) {
    CPlayer* const player = CreateRemotePlayer(message->id, &message->name);
    if (player == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
            texts::kLpPlayer.c_str(), texts::kNetsessionFile.c_str(), kLineCreatePlayer);
    }
    player->SetDirectPlay(this);
    const PlayerIndex entry{player->id, player};
    return InsertIndex(&playerIndex, entry);
}

// Purpose: DirectPlay's "player created" system message: makes the
// player's record and adds it to the player index.
std::uint32_t __fastcall DirectX_CGameNetSession_OnCreatePlayer(framework::CGameNetSession* self, void*, const s3re::game::framework::CreatePlayerMessage* message) {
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
    S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
        texts::kNotSupportedYet.c_str(), texts::kNetsessionFile.c_str(), kLineSlot7);
}

// Purpose: DPSYS_SESSIONLOST (slot 7; the game's session classes override
// it, this one asserts).
void __fastcall DirectX_CGameNetSession_OnSessionLost(framework::CGameNetSession* self, void*, const std::uint32_t* message) {
    self->CGameNetSession::OnSessionLost(message);
}

void framework::CGameNetSession::OnHost(const std::uint32_t*) {
    S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
        texts::kNotSupportedYet.c_str(), texts::kNetsessionFile.c_str(), kLineSlot11);
}

// Purpose: DPSYS_HOST (slot 11; asserts here, see OnSessionLost).
void __fastcall DirectX_CGameNetSession_OnHost(framework::CGameNetSession* self, void*, const std::uint32_t* message) {
    self->CGameNetSession::OnHost(message);
}

// Purpose: the player record of a DirectPlay id.
s3re::game::framework::CPlayer* __fastcall DirectX_CGameNetSession_GetPlayer(framework::CGameNetSession* self, void*, std::uint32_t id) {
    PlayerIndexVector* const index = &self->playerIndex;
    const PlayerIndex key{id, nullptr};
    std::int32_t at = 0;
    std::int32_t position = -1;
    if (index->length != 0 && Find(index, &key, kFindExact, &at)) {
        position = at;
    }
    const std::uint32_t checked = watcom::CheckedIndex(index, position, [&] { return Resize(index, 1); });
    return (*index)[checked].player;
}

// Purpose: resizes the player index's block (the entries that fit are
// kept).
std::uint32_t __fastcall DirectX_CGameNetSession_ResizeIndex(s3re::watcom::VectorBase* self, void*, std::uint32_t count) {
    auto* const index = static_cast<PlayerIndexVector*>(self);
    const std::int32_t kept = index->filled < static_cast<std::int32_t>(count) ? index->filled
                                                                               : static_cast<std::int32_t>(count);
    PlayerIndex* block = nullptr;
    if (count != 0) {
        block = static_cast<PlayerIndex*>(msvc6::GameOperatorNew(count * sizeof(PlayerIndex)));
        if (block == nullptr) {
            return 0;
        }
        for (std::int32_t i = 0; i < kept; ++i) {
            if (block + i != nullptr) {
                block[i] = (*index)[i];
            }
        }
    }
    msvc6::GameOperatorDelete(index->Elements());
    index->filled = kept;
    index->SetElements(block);
    index->capacity = count;
    return 1;
}

namespace {

std::uint32_t Resize(VectorBase* index, std::uint32_t count) {
    return DirectX_CGameNetSession_ResizeIndex(index, nullptr, count);
}

}  // namespace

// ---------------------------------------------------------------------------
// CGameNetSession::CPlayerIndex
// ---------------------------------------------------------------------------

// Purpose: an index entry for a player (its id, or 0 without one).
void* __fastcall DirectX_CPlayerIndex_Construct(framework::SessionPlayerIndex* self, void*, CPlayer* player) {
    self->id = 0;
    self->player = player;
    if (player != nullptr) {
        self->id = player->id;
    }
    return self;
}

// Purpose: deletes the player an index entry owns.
void __fastcall DirectX_CPlayerIndex_DeletePlayer(framework::SessionPlayerIndex* self, void*) {
    delete self->player;
    self->player = nullptr;
}

// Purpose: the index's order: by DirectPlay id.
std::uint32_t __fastcall DirectX_CPlayerIndex_Less(framework::SessionPlayerIndex* self, void*,
                                                      const framework::SessionPlayerIndex* other) {
    return self->id < other->id ? 1 : 0;
}

// ---------------------------------------------------------------------------
// CGameLocalPlayer
// ---------------------------------------------------------------------------

// Purpose: the local player of the game's session.
framework::CPlayer* __fastcall DirectX_CGameLocalPlayer_Construct(s3re::game::framework::CPlayer* self, void*) {
    return ::new (self) framework::CGameLocalPlayer();
}

framework::CGameLocalPlayer::CGameLocalPlayer() : sessionLost(0) {
    CWin32Waitable* const waitablePart = this;
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCGameLocalPlayer);
    S3RE_ORIGINAL_VTABLE(waitablePart, kCGameLocalPlayer_waitable);
    S3RE_ORIGINAL_VTABLE(handlePart, kCGameLocalPlayer_handle);
}

// Purpose: destroys the local player and frees it when asked.
framework::CPlayer* __fastcall DirectX_CGameLocalPlayer_ScalarDeletingDestructor(s3re::game::framework::CPlayer* self, void*, std::uint32_t flags) {
    S3RE_CALL(kGameLocalDestroy, DirectX_CGameLocalPlayer_Destroy)(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: destructor of the local player (removes it from the session).
void __fastcall DirectX_CGameLocalPlayer_Destroy(s3re::game::framework::CPlayer* self, void*) {
    AsLocal(self)->CGameLocalPlayer::~CGameLocalPlayer();
}

framework::CGameLocalPlayer::~CGameLocalPlayer() noexcept(false) {
    CWin32Waitable* const waitablePart = this;
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCGameLocalPlayer);
    S3RE_ORIGINAL_VTABLE(waitablePart, kCGameLocalPlayer_waitable);
    S3RE_ORIGINAL_VTABLE(handlePart, kCGameLocalPlayer_handle);
    if (id != 0) {
        msvc6::DestroyingBaseOnFault([this] { S3RE_CALL(kGameLocalClear, DirectX_CGameLocalPlayer_Clear)(this, nullptr); },
                                     [this] { this->CLocalPlayer::~CLocalPlayer(); });
    }
}

namespace {

// 0x5bd355..0x5bd416: the player's entry removed from its session's index.
void RemoveFromIndex(CPlayer* player) {
    PlayerIndexVector* const index = &SessionOf(player)->playerIndex;
    if (!Contains(index, player->id)) {
        return;
    }
    const PlayerIndex entry{player->id, player};
    std::int32_t at = 0;
    if (index->length != 0 && Find(index, &entry, kFindExact, &at)) {
        RemoveIndexAt(index, at);
    }
}

}  // namespace

// Purpose: removes the local player from the session (and its index).
std::uint32_t __fastcall DirectX_CGameLocalPlayer_Clear(s3re::game::framework::CPlayer* self, void*) {
    return AsLocal(self)->CGameLocalPlayer::Clear();
}

std::uint32_t framework::CGameLocalPlayer::Clear() {
    RemoveFromIndex(this);
    if (sessionLost != 0) {
        id = 0;
    }
    CaughtException caught;
    const std::uint32_t eax =
        Guarded([&] { return S3RE_CALL(kLocalClear, DirectX_CLocalPlayer_Clear)(this, nullptr); }, &caught);
    if (!caught.caught) {
        return eax;
    }
    DebugLog(texts::kDPlayDestroyPlayerError, CodeOf(caught.object), id);
    ReportAndDelete(this, caught.object);
    return kAfterCatchLocalClear;
}

namespace {

// GetPlayerData with the catch (the local and remote players' slot 2).
std::uint32_t GetPlayerDataCatching(CPlayer* self, void* data, std::uint32_t* size, std::uint32_t flags,
                                    std::uint32_t afterCatch) {
    CPlayer* const player = self;
    CaughtException caught;
    const std::uint32_t eax = Guarded(
        [&] {
            return S3RE_CALL(kPlayerGetPlayerData, DirectX_CPlayer_GetPlayerData)(self, nullptr, data, size, flags);
        },
        &caught);
    if (!caught.caught) {
        return eax;
    }
    DebugLog(texts::kDPlayGetPlayerDataError, CodeOf(caught.object), player->id, flags);
    ReportAndDelete(player, caught.object);
    *size = 0;
    return afterCatch;
}

}  // namespace

// Purpose: reads the player's DirectPlay data (a failure is logged and
// reported, the size set to 0).
std::uint32_t __fastcall DirectX_CGameLocalPlayer_GetPlayerData(s3re::game::framework::CPlayer* self, void*, void* data, std::uint32_t* size,
                                                                std::uint32_t flags) {
    return AsLocal(self)->CGameLocalPlayer::GetPlayerData(data, size, flags);
}

std::uint32_t framework::CGameLocalPlayer::GetPlayerData(void* data, std::uint32_t* size, std::uint32_t flags) {
    return GetPlayerDataCatching(this, data, size, flags, kAfterCatchLocalGetPlayerData);
}

// Purpose: sends a message from the local player (a failure is logged and
// reported).
std::uint32_t __fastcall DirectX_CGameLocalPlayer_Send(s3re::game::framework::CPlayer* self, void*, const CPlayer* to, std::uint32_t flags,
                                                       const void* data, std::uint32_t size) {
    return AsLocal(self)->CGameLocalPlayer::Send(to, flags, data, size);
}

std::uint32_t framework::CGameLocalPlayer::Send(const CPlayer* to, std::uint32_t flags, const void* data, std::uint32_t size) {
    CaughtException caught;
    const std::uint32_t eax = Guarded(
        [&] { return S3RE_CALL(kLocalSend, DirectX_CLocalPlayer_Send)(this, nullptr, to, flags, data, size); },
        &caught);
    if (!caught.caught) {
        return eax;
    }
    if (to != nullptr) {
        DebugLog(texts::kDPlaySendError, CodeOf(caught.object), id, to->id, flags);
    } else {
        DebugLog(texts::kDPlaySendToAllError, CodeOf(caught.object), id, flags);
    }
    ReportAndDelete(this, caught.object);
    return kAfterCatchLocalSend;
}

// Purpose: the number of messages waiting for the local player; a failure
// is logged and treated as a lost session.
std::uint32_t __fastcall DirectX_CGameLocalPlayer_GetMessageCount(s3re::game::framework::CPlayer* self, void*) {
    return AsLocal(self)->CGameLocalPlayer::GetMessageCount();
}

std::uint32_t framework::CGameLocalPlayer::GetMessageCount() {
    CaughtException caught;
    const std::uint32_t eax = Guarded(
        [&] { return S3RE_CALL(kLocalGetMessageCount, DirectX_CLocalPlayer_GetMessageCount)(this, nullptr); }, &caught);
    if (!caught.caught) {
        return eax;
    }
    std::uint32_t message = kSessionLost;
    DebugLog(texts::kDPlayGetMessageCountError, CodeOf(caught.object), id);
    SessionOf(this)->OnSessionLost(&message);
    msvc6::DeleteCaughtException(caught.object);
    sessionLost = 1;
    return 0;
}

// Purpose: creates the local player in the session and adds it to the
// session's player index.
std::uint32_t __fastcall DirectX_CGameLocalPlayer_Create(s3re::game::framework::CPlayer* self, void*, const s3re::game::framework::DirectPlayName* name, const void* data,
                                                         std::uint32_t size, std::uint32_t flags) {
    return AsLocal(self)->CGameLocalPlayer::Create(name, data, size, flags);
}

std::uint32_t framework::CGameLocalPlayer::Create(const DirectPlayName* name, const void* data, std::uint32_t size,
                                                  std::uint32_t flags) {
    S3RE_CALL(kLocalCreate, DirectX_CLocalPlayer_Create)(this, nullptr, name, data, size, flags);
    const PlayerIndex entry{id, this};
    const std::uint32_t eax = InsertIndex(&SessionOf(this)->playerIndex, entry);
    sessionLost = 0;
    return eax;
}

// Purpose: takes the next message for the local player; system messages go
// to the session, messages from unknown players are dropped. True with the
// sender's record for a player's message.
std::uint8_t __fastcall DirectX_CGameLocalPlayer_Receive(s3re::game::framework::CPlayer* self, void*, void* data, std::uint32_t* size,
                                                 s3re::game::framework::CPlayer** from) {
    return AsLocal(self)->CGameLocalPlayer::ReceiveFrom(data, size, from);
}

std::uint8_t framework::CGameLocalPlayer::ReceiveFrom(void* data, std::uint32_t* size, CPlayer** from) {
    std::uint32_t sender = reinterpret_cast<std::uintptr_t>(size);  // the stack slot of `size` (see the file comment)
    const auto received = static_cast<std::uint8_t>(
        S3RE_CALL(kLocalReceive, DirectX_CLocalPlayer_Receive)(this, nullptr, data, size, &sender));
    if (received != 1) {
        return received;  // AL as Receive returned it
    }
    CGameNetSession* const session = SessionOf(this);
    if (sender == 0) {
        session->OnSystemMessage(static_cast<const std::uint32_t*>(data), *size);
        return 0;
    }
    if (!Contains(&session->playerIndex, sender)) {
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

// Purpose: destroys a remote player's record and frees it when asked.
framework::CPlayer* __fastcall DirectX_CGameRemotePlayer_ScalarDeletingDestructor(s3re::game::framework::CPlayer* self, void*, std::uint32_t flags) {
    S3RE_CALL(kGameRemoteDestroy, DirectX_CGameRemotePlayer_Destroy)(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

framework::CGameRemotePlayer::CGameRemotePlayer(std::uint32_t playerId, const DirectPlayName* name)
    : CRemotePlayer(playerId, name) {
    S3RE_ORIGINAL_VTABLE(this, kCGameRemotePlayer);
}

// Purpose: the record of another computer's player in the game's session.
framework::CPlayer* __fastcall DirectX_CGameRemotePlayer_Construct(s3re::game::framework::CPlayer* self, void*, std::uint32_t id, const s3re::game::framework::DirectPlayName* name) {
    return ::new (self) framework::CGameRemotePlayer(id, name);
}

framework::CGameRemotePlayer::~CGameRemotePlayer() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCGameRemotePlayer);
    if (id != 0) {
        msvc6::DestroyingBaseOnFault([this] { S3RE_CALL(kGameRemoteClear, DirectX_CGameRemotePlayer_Clear)(this, nullptr); },
                                     [this] { this->CRemotePlayer::~CRemotePlayer(); });
    }
}

// Purpose: destructor of a remote player's record.
void __fastcall DirectX_CGameRemotePlayer_Destroy(framework::CPlayer* self, void*) {
    static_cast<framework::CGameRemotePlayer*>(self)->CGameRemotePlayer::~CGameRemotePlayer();
}

std::uint32_t framework::CGameRemotePlayer::Clear() {
    CaughtException caught;
    const std::uint32_t eax =
        Guarded([&] { return S3RE_CALL(kPlayerClear, DirectX_CPlayer_Clear)(this, nullptr); }, &caught);
    if (!caught.caught) {
        return eax;
    }
    DebugLog(texts::kDPlayDestroyPlayerError, CodeOf(caught.object), id);
    ReportAndDelete(this, caught.object);
    return kAfterCatchRemoteClear;
}

// Purpose: clears a remote player's record (a failure is logged and
// reported).
std::uint32_t __fastcall DirectX_CGameRemotePlayer_Clear(s3re::game::framework::CPlayer* self, void*) {
    return static_cast<framework::CGameRemotePlayer*>(self)->CGameRemotePlayer::Clear();
}

std::uint32_t framework::CGameRemotePlayer::GetPlayerData(void* data, std::uint32_t* size, std::uint32_t flags) {
    return GetPlayerDataCatching(this, data, size, flags, kAfterCatchRemoteGetPlayerData);
}

// Purpose: reads a remote player's DirectPlay data (a failure is logged and
// reported, the size set to 0).
std::uint32_t __fastcall DirectX_CGameRemotePlayer_GetPlayerData(s3re::game::framework::CPlayer* self, void*, void* data,
                                                                 std::uint32_t* size, std::uint32_t flags) {
    return static_cast<framework::CGameRemotePlayer*>(self)->CGameRemotePlayer::GetPlayerData(data, size, flags);
}

std::uint32_t framework::CGameRemotePlayer::DestroyPlayer() {
    CaughtException caught;
    const std::uint32_t eax = Guarded(
        [&] { return S3RE_CALL(kRemoteDestroyPlayer, DirectX_CRemotePlayer_DestroyPlayer)(this, nullptr); }, &caught);
    if (!caught.caught) {
        return eax;
    }
    DebugLog(texts::kDPlayKillError, CodeOf(caught.object), id);
    ReportAndDelete(this, caught.object);
    return kAfterCatchRemoteDestroyPlayer;
}

// Purpose: removes a remote player from the session (a failure is logged
// and reported).
std::uint32_t __fastcall DirectX_CGameRemotePlayer_DestroyPlayer(s3re::game::framework::CPlayer* self, void*) {
    return static_cast<framework::CGameRemotePlayer*>(self)->CGameRemotePlayer::DestroyPlayer();
}

S3RE_HOOK(0x005bb410, DirectX_CGameNetSession_Construct, decltype(&DirectX_CGameNetSession_Construct), Original_DirectX_CGameNetSession_Construct,
          DirectX_CGameNetSession_Construct);
S3RE_HOOK(0x005bb500, DirectX_CGameNetSession_ScalarDeletingDestructor, decltype(&DirectX_CGameNetSession_ScalarDeletingDestructor),
          Original_DirectX_CGameNetSession_ScalarDeletingDestructor, DirectX_CGameNetSession_ScalarDeletingDestructor);
S3RE_HOOK(0x005bb520, DirectX_CGameNetSession_Destroy,decltype(&DirectX_CGameNetSession_Destroy), Original_DirectX_CGameNetSession_Destroy,
          DirectX_CGameNetSession_Destroy);
S3RE_HOOK(0x005bb790, DirectX_CGameNetSession_Close, decltype(&DirectX_CGameNetSession_Close), Original_DirectX_CGameNetSession_Close,
          DirectX_CGameNetSession_Close);
S3RE_HOOK(0x005bb810, DirectX_CGameNetSession_Connect, decltype(&DirectX_CGameNetSession_Connect), Original_DirectX_CGameNetSession_Connect,
          DirectX_CGameNetSession_Connect);
S3RE_HOOK(0x005bb840, DirectX_CGameNetSession_Open, decltype(&DirectX_CGameNetSession_Open), Original_DirectX_CGameNetSession_Open,
          DirectX_CGameNetSession_Open);
S3RE_HOOK(0x005bb910, DirectX_CGameNetSession_OpenFromLobby, decltype(&DirectX_CGameNetSession_OpenFromLobby), Original_DirectX_CGameNetSession_OpenFromLobby,
          DirectX_CGameNetSession_OpenFromLobby);
S3RE_HOOK(0x005bd060, DirectX_CGameNetSession_ReportError, decltype(&DirectX_CGameNetSession_ReportError), Original_DirectX_CGameNetSession_ReportError,
          DirectX_CGameNetSession_ReportError);
S3RE_HOOK(0x005bc8e0, DirectX_CGameNetSession_CreateRemotePlayer, decltype(&DirectX_CGameNetSession_CreateRemotePlayer),
          Original_DirectX_CGameNetSession_CreateRemotePlayer, DirectX_CGameNetSession_CreateRemotePlayer);
S3RE_HOOK(0x005bc950, DirectX_CGameNetSession_OnCreatePlayer, decltype(&DirectX_CGameNetSession_OnCreatePlayer),
          Original_DirectX_CGameNetSession_OnCreatePlayer, DirectX_CGameNetSession_OnCreatePlayer);
S3RE_HOOK(0x005bcd80, DirectX_CGameNetSession_OnSessionLost, decltype(&DirectX_CGameNetSession_OnSessionLost), Original_DirectX_CGameNetSession_OnSessionLost,
          DirectX_CGameNetSession_OnSessionLost);
S3RE_HOOK(0x005bcda0, DirectX_CGameNetSession_OnHost, decltype(&DirectX_CGameNetSession_OnHost), Original_DirectX_CGameNetSession_OnHost,
          DirectX_CGameNetSession_OnHost);
S3RE_HOOK(0x005bd080, DirectX_CGameNetSession_GetPlayer, decltype(&DirectX_CGameNetSession_GetPlayer), Original_DirectX_CGameNetSession_GetPlayer,
          DirectX_CGameNetSession_GetPlayer);
S3RE_HOOK(0x005bdcb0, DirectX_CGameNetSession_ResizeIndex, decltype(&DirectX_CGameNetSession_ResizeIndex), Original_DirectX_CGameNetSession_ResizeIndex,
          DirectX_CGameNetSession_ResizeIndex);
S3RE_HOOK(0x005bd220, DirectX_CPlayerIndex_Construct, decltype(&DirectX_CPlayerIndex_Construct), Original_DirectX_CPlayerIndex_Construct,
          DirectX_CPlayerIndex_Construct);
S3RE_HOOK(0x005bd240, DirectX_CPlayerIndex_DeletePlayer, decltype(&DirectX_CPlayerIndex_DeletePlayer), Original_DirectX_CPlayerIndex_DeletePlayer,
          DirectX_CPlayerIndex_DeletePlayer);
S3RE_HOOK(0x005bd260, DirectX_CPlayerIndex_Less, decltype(&DirectX_CPlayerIndex_Less), Original_DirectX_CPlayerIndex_Less,
          DirectX_CPlayerIndex_Less);
S3RE_HOOK(0x005bd270, DirectX_CGameLocalPlayer_Construct, decltype(&DirectX_CGameLocalPlayer_Construct), Original_DirectX_CGameLocalPlayer_Construct,
          DirectX_CGameLocalPlayer_Construct);
S3RE_HOOK(0x005bd2a0, DirectX_CGameLocalPlayer_ScalarDeletingDestructor, decltype(&DirectX_CGameLocalPlayer_ScalarDeletingDestructor),
          Original_DirectX_CGameLocalPlayer_ScalarDeletingDestructor,
          DirectX_CGameLocalPlayer_ScalarDeletingDestructor);
S3RE_HOOK(0x005bd2c0, DirectX_CGameLocalPlayer_Destroy,decltype(&DirectX_CGameLocalPlayer_Destroy), Original_DirectX_CGameLocalPlayer_Destroy,
          DirectX_CGameLocalPlayer_Destroy);
S3RE_HOOK(0x005bd330, DirectX_CGameLocalPlayer_Clear, decltype(&DirectX_CGameLocalPlayer_Clear), Original_DirectX_CGameLocalPlayer_Clear,
          DirectX_CGameLocalPlayer_Clear);
S3RE_HOOK(0x005bd7f0, DirectX_CGameLocalPlayer_GetPlayerData, decltype(&DirectX_CGameLocalPlayer_GetPlayerData),
          Original_DirectX_CGameLocalPlayer_GetPlayerData, DirectX_CGameLocalPlayer_GetPlayerData);
S3RE_HOOK(0x005bd5b0, DirectX_CGameLocalPlayer_Send, decltype(&DirectX_CGameLocalPlayer_Send), Original_DirectX_CGameLocalPlayer_Send,
          DirectX_CGameLocalPlayer_Send);
S3RE_HOOK(0x005bd890, DirectX_CGameLocalPlayer_GetMessageCount, decltype(&DirectX_CGameLocalPlayer_GetMessageCount),
          Original_DirectX_CGameLocalPlayer_GetMessageCount, DirectX_CGameLocalPlayer_GetMessageCount);
S3RE_HOOK(0x005bd680, DirectX_CGameLocalPlayer_Create, decltype(&DirectX_CGameLocalPlayer_Create), Original_DirectX_CGameLocalPlayer_Create,
          DirectX_CGameLocalPlayer_Create);
S3RE_HOOK(0x005bd490, DirectX_CGameLocalPlayer_Receive, decltype(&DirectX_CGameLocalPlayer_Receive), Original_DirectX_CGameLocalPlayer_Receive,
          DirectX_CGameLocalPlayer_Receive);
S3RE_HOOK(0x005bd940, DirectX_CGameRemotePlayer_ScalarDeletingDestructor, decltype(&DirectX_CGameRemotePlayer_ScalarDeletingDestructor),
          Original_DirectX_CGameRemotePlayer_ScalarDeletingDestructor,
          DirectX_CGameRemotePlayer_ScalarDeletingDestructor);
S3RE_HOOK(0x005bd960, DirectX_CGameRemotePlayer_Construct, decltype(&DirectX_CGameRemotePlayer_Construct), Original_DirectX_CGameRemotePlayer_Construct,
          DirectX_CGameRemotePlayer_Construct);
S3RE_HOOK(0x005bd980, DirectX_CGameRemotePlayer_Destroy,decltype(&DirectX_CGameRemotePlayer_Destroy), Original_DirectX_CGameRemotePlayer_Destroy,
          DirectX_CGameRemotePlayer_Destroy);
S3RE_HOOK(0x005bd9f0, DirectX_CGameRemotePlayer_Clear, decltype(&DirectX_CGameRemotePlayer_Clear), Original_DirectX_CGameRemotePlayer_Clear,
          DirectX_CGameRemotePlayer_Clear);
S3RE_HOOK(0x005bdb10, DirectX_CGameRemotePlayer_GetPlayerData, decltype(&DirectX_CGameRemotePlayer_GetPlayerData),
          Original_DirectX_CGameRemotePlayer_GetPlayerData, DirectX_CGameRemotePlayer_GetPlayerData);
S3RE_HOOK(0x005bda80, DirectX_CGameRemotePlayer_DestroyPlayer, decltype(&DirectX_CGameRemotePlayer_DestroyPlayer),
          Original_DirectX_CGameRemotePlayer_DestroyPlayer, DirectX_CGameRemotePlayer_DestroyPlayer);

// ---------------------------------------------------------------------------
// CGameNetSession: closing, starting, finding a session, system messages
// ---------------------------------------------------------------------------

namespace {

// DPClose's catch (...): open = 0, the DebugLog, then the exception goes on.
int CloseFailed(CGameNetSession* session) {
    session->open = 0;
    DebugLog(texts::kNetCloseEndException);
    return EXCEPTION_CONTINUE_SEARCH;
}

void* ConstructDirectPlayException(void* block, std::int32_t hr, const char* where) {
    void* made = nullptr;
    __try {
        made = S3RE_CALL(kDirectPlayExceptionConstruct, DirectX_CDirectPlayException_Construct)(static_cast<framework::CDirectPlayException*>(block), nullptr, hr,
                                                                                                where, 1);
    } __finally {
        if (AbnormalTermination()) {
            FreeBlock(block);
        }
    }
    return made;
}

// DPClose's inlined throw (as ThrowIfDPFailed 0x5bb890: new(0x20),
// CDirectPlayException(hr, where, 1) - the block freed when the
// constructor throws -, thrown as a pointer; a null one when operator new
// fails).
void ThrowDirectPlayError(std::int32_t hr, const GameText& where) {
    void* const block = msvc6::GameOperatorNew(kDirectPlayExceptionBytes);
    void* exception = block != nullptr ? ConstructDirectPlayException(block, hr, where.c_str()) : nullptr;
    msvc6::ThrowObject(&exception, throw_info::kDirectPlayException);
}

// The try block: IDirectPlay4::Close and the reconnection.
void CloseAndReconnect(CGameNetSession* session) {
    __try {
        const std::int32_t hr = session->play->Close();
        if (hr != 0) {
            ThrowDirectPlayError(hr, texts::kDPClose);
        }
        session->Connect(session->shortcut.get());
    } __finally {
        if (AbnormalTermination()) {
            CloseFailed(session);
        }
    }
}

}  // namespace

// Purpose: closes the DirectPlay session: deletes the player records,
// closes DirectPlay and reconnects with the same connection.
void __fastcall DirectX_CGameNetSession_DPClose(framework::CGameNetSession* self, void*) {
    CGameNetSession* const session = self;
    DebugLog(texts::kNetCloseBegin);
    PlayerIndexVector* const index = &session->playerIndex;
    for (std::uint32_t i = 0; i < index->length; ++i) {
        const std::uint32_t at =
            watcom::CheckedIndex(index, static_cast<std::int32_t>(i), [&] { return Resize(index, 1); });
        (*index)[at].DeletePlayer();
    }
    ClearIndex(index);
    CloseAndReconnect(session);
    session->open = 0;
    DebugLog(texts::kNetCloseEnd);
}

namespace {

// The connection list emptied (clear(), inlined): its elements destroyed
// through their slot 0 with 0 (filled and the block re-read), as ClearIndex.
void ClearShortcuts(ShortcutVector* list) {
    const std::int32_t kept = list->filled < 0 ? list->filled : 0;
    for (std::int32_t i = 0; i < list->filled; ++i) {
        framework::DestructorOf(&(*list)[static_cast<std::uint32_t>(i)]).DeletingDestructor(0);
    }
    msvc6::GameOperatorDelete(list->Elements());
    list->filled = kept;
    list->data = 0;
    list->capacity = 0;
    list->length = 0;
}

// The catches that keep one error code: a CDirectPlayException* with
// `code` (or a null one, whose code the original's catch reads and faults
// on: the handler does the same); other codes go on (the original
// rethrows them).
int CodeFilter(const EXCEPTION_RECORD* record, CaughtException* caught, std::uint32_t code) {
    if (DirectPlayExceptionFilter(record, caught) != EXCEPTION_EXECUTE_HANDLER) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (caught->object != nullptr && CodeOf(caught->object) != code) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

// DPLGetConnectionSettings: true when the game was started by a lobby.
bool TakeConnectionSettings(CGameNetSession* session) {
    std::uint8_t settings[kConnectionSettingsBytes];
    std::uint32_t size = kConnectionSettingsBytes;
    CaughtException caught;
    __try {
        session->DPLGetConnectionSettings(0, settings, &size);
        return true;
    } __except (CodeFilter(GetExceptionInformation()->ExceptionRecord, &caught, kDPErrNotLobbied)) {
    }
    if (caught.object == nullptr) {
        CodeOf(nullptr);  // faults like the original's catch
    }
    msvc6::DeleteCaughtException(caught.object);
    return false;
}

}  // namespace

// Purpose: prepares the session for a new game: empties the player index
// and the connection list, connects the DirectPlay lobby and takes its
// connection settings when a lobby started the game, else creates
// DirectPlay.
bool __fastcall DirectX_CGameNetSession_Startup(framework::CGameNetSession* self, void*) {
    CGameNetSession* const session = self;
    session->shortcuts.unk04 = kShortcutListExceptions;
    session->playerIndex.unk04 = kPlayerIndexExceptions;
    ClearIndex(&session->playerIndex);
    ClearShortcuts(&session->shortcuts);
    self->DPLConnect();
    if (TakeConnectionSettings(session)) {
        session->lobbyConnected = 1;
    } else {
        session->lobbyConnected = 0;
    }
    if (session->lobbyConnected == 0) {
        self->DPConnect();
    }
    return true;
}

// Purpose: the description of the open session.
framework::CRunningSession* __fastcall DirectX_CGameNetSession_GetSessionDesc(framework::CGameNetSession* self, void*, framework::CRunningSession* out) {
    // DirectPlay writes the record and the texts it points to.
    union {
        std::uint8_t bytes[kConnectionSettingsBytes];
        framework::SessionDescription desc;
    } buffer;
    std::uint32_t size = kConnectionSettingsBytes;
    self->DPGetSessionDesc(&buffer.desc, &size);
    out->ConstructFromDescription(&buffer.desc);
    return out;
}

// Purpose: looks for a session (by its instance GUID) for up to 20
// seconds; true with its description copied to `desc` when found.
std::uint8_t __fastcall DirectX_CGameNetSession_FindSession(framework::CGameNetSession* self, void*, s3re::game::framework::SessionDescription* desc,
                                                            std::uint32_t flags) {
    CGameNetSession* const session = self;
    std::uint8_t found = 0;
    const std::uint32_t start = g_importTimeGetTime.get()();
    std::memcpy(&session->findInstance, &desc->instance, sizeof(framework::Guid));
    session->found = 0;
    DebugLog(texts::kNetStartFindSession);
    for (;;) {
        if (g_importTimeGetTime.get()() - start >= kFindSessionMilliseconds) {
            ThrowIfFailed(
                session->play->EnumSessions(desc, 0, kEnumSessionsCallback, session, flags | kEnumSessionsStopAsync),
                texts::kDPEnumSessions);
            break;
        }
        ThrowIfFailed(session->play->EnumSessions(desc, 0, kEnumSessionsCallback, session, flags | kEnumSessionsAsync),
                      texts::kDPEnumSessions);
        found = session->found;
        if (found != 0) {
            break;
        }
        g_importSleep.get()(kFindSessionPollMilliseconds);
    }
    DebugLog(texts::kNetStopFindSession, found);
    if (found != 0) {
        std::memcpy(desc, &session->foundDesc, sizeof(session->foundDesc));
    }
    return found;
}

namespace {

// The temporary's unwinding (EH states 1 and 3 of 0x5bbd60): the result
// first when it was being filled, then the temporary; the exception goes on.
int UnwindRunningSessions(VectorBase* temp, VectorBase* result) {
    if (result != nullptr) {
        S3RE_CALL(kRunningSessionsBareDestroy, watcom::ElementVectorDestructor_5bde60)(result, nullptr);
    }
    S3RE_CALL(kRunningSessionsDestroy, watcom::ElementVectorDestructor_4629a0)(temp, nullptr);
    return EXCEPTION_CONTINUE_SEARCH;
}

// IDirectPlay4::EnumSessions into `temp`; a failure thrown as
// "CDirectPlay::DPEnumSessions" (inlined as in ThrowIfDPFailed).
void EnumInto(CGameNetSession* session, VectorBase* temp, const framework::SessionDescription* desc, std::uint32_t flags) {
    // The original reads the interface's vtable before its EH state says
    // the temporary is alive: a fault there (no interface) unwinds nothing.
    const volatile std::uint32_t vtable = *reinterpret_cast<const volatile std::uint32_t*>(session->play);
    static_cast<void>(vtable);
    __try {
        const std::int32_t hr =
            session->play->EnumSessions(desc, 0, kCollectSessionCallback, temp, flags);
        if (hr != 0) {
            ThrowDirectPlayError(hr, texts::kDPEnumSessions);
        }
    } __finally {
        if (AbnormalTermination()) {
            UnwindRunningSessions(temp, nullptr);
        }
    }
}

// The result: an empty vector given the temporary's elements.
void CopyInto(VectorBase* result, VectorBase* temp) {
    __try {
        S3RE_CALL(kRunningSessionsCopyPart, watcom::RunningSessionVector_CopyPart)(result, nullptr, temp);
    } __finally {
        if (AbnormalTermination()) {
            UnwindRunningSessions(temp, result);
        }
    }
}

}  // namespace

// Purpose: the sessions DirectPlay finds for a session description (the
// list of running games to join), returned by value.
// Known difference (uninitialized stack data rule): CopyPart 0x463dd0 gives
// each copied name the low byte of the temporary's address as its
// allocator byte; our temporary sits elsewhere on the stack, so that byte
// of the result's elements differs (the test masks it).
VectorBase* __fastcall DirectX_CDirectPlay_EnumSessions(framework::CDirectPlay* self, void*, VectorBase* result, framework::SessionDescription desc,
                                                       std::uint32_t flags) {
    RunningSessionVector temp;
    S3RE_CALL(kRunningSessionsConstruct, watcom::BareVectorConstructor_499690)(&temp, nullptr, kRunningSessionsCapacity);
    temp.length = 0;
    temp.grow = kRunningSessionsGrow;
    temp.vtable = vtables::kWCValSortedVector_CRunningSession;
    EnumInto(AsSession(self), &temp, &desc, flags);

    S3RE_CALL(kRunningSessionsConstruct, watcom::BareVectorConstructor_499690)(result, nullptr, 0);
    result->length = 0;
    result->grow = 0;
    result->vtable = vtables::kWCValSortedVector_CRunningSession;
    CopyInto(result, &temp);
    result->grow = temp.grow;
    result->length = result->data != 0 ? temp.length : 0;

    // The temporary's destructor, inlined (as 0x4629a0; its empty "clear"
    // 0x59f200 call has no effect).
    temp.vtable = vtables::kWCBareVectorBase_CRunningSession;
    if (temp.data != 0) {
        for (std::int32_t i = 0; i < temp.filled; ++i) {
            temp[static_cast<std::uint32_t>(i)].name.Destroy();
        }
        msvc6::GameOperatorDelete(temp.Elements());
    }
    return result;
}

namespace {

// GetPlayers' unwinding (EH states 1 and 5 of 0x5bbfe0): the result first
// when it was being filled, then the temporary; the exception goes on.
int UnwindPlayers(VectorBase* temp, VectorBase* result) {
    if (result != nullptr) {
        S3RE_CALL(kPlayerVectorBareDestroy, watcom::VectorDestructor_5bdf70)(result, nullptr);
    }
    S3RE_CALL(kPlayerVectorDestroy, watcom::VectorDestructor_462b00)(temp, nullptr);
    return EXCEPTION_CONTINUE_SEARCH;
}

// The catch (...) around the enumeration: the list pointer cleared, the
// exception rethrown.
int ClearPlayerList(CGameNetSession* session) {
    session->playerList = nullptr;
    return EXCEPTION_CONTINUE_SEARCH;
}

void EnumPlayersTry(CGameNetSession* session, VectorBase* temp, framework::CRunningSession* runningSession) {
    __try {
        session->playerList = temp;
        const auto* const instance = static_cast<const framework::Guid*>(runningSession->GetInstance());
        const std::int32_t hr =
            session->play->EnumPlayers(instance, kCollectPlayerCallback, session, kEnumPlayersSession);
        if (hr != 0) {
            ThrowDirectPlayError(hr, texts::kDPEnumPlayers);
        }
    } __finally {
        if (AbnormalTermination()) {
            ClearPlayerList(session);
        }
    }
    session->playerList = nullptr;
}

// DirectPlay's players of the running session, collected into `temp`
// through the EnumPlayers callback (CollectPlayer 0x5bc770).
void EnumPlayersInto(CGameNetSession* session, VectorBase* temp, framework::CRunningSession* runningSession) {
    __try {
        EnumPlayersTry(session, temp, runningSession);
    } __finally {
        if (AbnormalTermination()) {
            UnwindPlayers(temp, nullptr);
        }
    }
}

// The players of the session's index, inserted sorted into `temp`.
void CopyIndexPlayers(CGameNetSession* session, VectorBase* temp) {
    __try {
        PlayerIndexVector* const index = &session->playerIndex;
        for (std::uint32_t i = 0; i < index->length; ++i) {
            const std::uint32_t at = S3RE_CALL(kIndexFixIndex, watcom::Record8Vector_FixIndex)(index, nullptr, i);
            CPlayer* player = (*index)[at].player;
            std::int32_t position = 0;
            if (temp->length != 0) {
                temp->Find(&player, kFindInsert, &position);
            }
            watcom::IntVectorOf(temp)->InsertAt(position, &player);
        }
    } __finally {
        if (AbnormalTermination()) {
            UnwindPlayers(temp, nullptr);
        }
    }
}

void CopyPlayers(VectorBase* result, VectorBase* temp) {
    __try {
        S3RE_CALL(kPlayerVectorCopyPart, watcom::VectorBaseCopy_4732f0)(result, nullptr, temp);
    } __finally {
        if (AbnormalTermination()) {
            UnwindPlayers(temp, result);
        }
    }
}

}  // namespace

// Purpose: the players of a running session (asked from DirectPlay), or
// without one the players of the session's own index, as a sorted list
// returned by value.
VectorBase* __fastcall DirectX_CDirectPlay_GetPlayers(framework::CDirectPlay* self, void*, VectorBase* result,
                                                     s3re::game::framework::CRunningSession* runningSession) {
    CGameNetSession* const session = AsSession(self);
    PlayerVector temp;
    S3RE_CALL(kPlayerVectorConstruct, watcom::VectorConstructor_462c70)(&temp, nullptr, kPlayerVectorCapacity, kPlayerVectorGrow);
    temp.vtable = vtables::kWCPtrSortedVector_CPlayer;
    temp.unk04 = kPlayerVectorExceptions;
    if (runningSession != nullptr) {
        EnumPlayersInto(session, &temp, runningSession);
    } else {
        CopyIndexPlayers(session, &temp);
    }

    S3RE_CALL(kPlayerVectorConstructEmpty, watcom::VectorConstructor_468330)(result, nullptr, 0, 0);
    result->vtable = vtables::kWCPtrSortedVector_CPlayer;
    CopyPlayers(result, &temp);
    result->grow = temp.grow;
    result->length = result->data != 0 ? temp.length : 0;

    // The temporary's destructor, inlined (its empty "clear" 0x59f200 call
    // has no effect).
    temp.vtable = vtables::kWCBareVectorBase_voidp;
    if (temp.data != 0) {
        msvc6::GameOperatorDelete(temp.Elements());
    }
    return result;
}

void RemoveDestroyedPlayer(CGameNetSession* session, std::uint32_t id, framework::CPlayer* player);
void RemoveFromIndex(CGameNetSession* session, std::uint32_t id);

// The original first builds a temporary CPlayer(id, "", "") from two
// by-value strings made the long way (copies of copies of ""), which is
// destroyed again unused; the strings' allocator bytes (the low byte of
// the message pointer; the second one an uninitialized frame byte, ours 0)
// only reach that temporary.
void framework::CGameNetSession::OnDestroyPlayer(const std::uint32_t* message) {
    using msvc6::String;
    const auto allocator = msvc6::AllocatorByteFrom(message);
    const std::uint32_t id = message[2];  // the DPSYS message's player id (+8)

    // The first by-value string: "" through two temporaries.
    String first{};
    first.allocator = allocator;
    first.Tidy(0);
    {
        String text{};
        text.allocator = allocator;
        text.Tidy(0);
        text.AssignChars(texts::kEmpty.c_str(), msvc6::detail::Length(texts::kEmpty.c_str()));  // strlen of the (writable) "" global
        String copy{};
        copy.allocator = allocator;
        copy.Tidy(0);
        copy.AssignSubstr(&text, 0, kWholeString);
        first.AssignSubstr(&copy, 0, msvc6::detail::Npos());
        copy.Tidy(1);
        text.Tidy(1);
    }
    String second{};
    second.FromChars(texts::kEmpty.c_str(), kWholeString);

    msvc6::ObjectBytes<CPlayer> player;
    S3RE_CALL(kPlayerConstructNamed, DirectX_CPlayer_Construct)(player.get(), nullptr, id, second, first);

    RemoveDestroyedPlayer(this, id, player.get());
    player->Destroy();
}

// Purpose: DPSYS_DESTROYPLAYERORGROUP: the player leaves the session: its
// record deleted and its index entry removed.
void __fastcall DirectX_CGameNetSession_OnDestroyPlayer(framework::CGameNetSession* self, void*, const std::uint32_t* message) {
    self->CGameNetSession::OnDestroyPlayer(message);
}

namespace {

// The temporary CPlayer destroyed when the index part throws or faults.
int DestroyTemporaryPlayer(framework::CPlayer* player) {
    player->Destroy();
    return EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace

void RemoveDestroyedPlayer(CGameNetSession* session, std::uint32_t id, framework::CPlayer* player) {
    __try {
        RemoveFromIndex(session, id);
    } __finally {
        if (AbnormalTermination()) {
            DestroyTemporaryPlayer(player);
        }
    }
}

void RemoveFromIndex(CGameNetSession* session, std::uint32_t id) {
    // The entry's player deleted (through the checked operator[]).
    PlayerIndexVector* const index = &session->playerIndex;
    const PlayerIndex key{id, nullptr};
    std::int32_t at = 0;
    std::int32_t position = -1;
    if (index->length != 0 && Find(index, &key, kFindExact, &at)) {
        position = at;
    }
    const std::uint32_t checked = watcom::CheckedIndex(index, position, [&] { return Resize(index, 1); });
    (*index)[checked].DeletePlayer();

    // The entry removed.
    const PlayerIndex again{id, nullptr};
    std::int32_t found = 0;
    if (index->length != 0 && Find(index, &again, kFindExact, &found)) {
        RemoveIndexAt(index, found);
    }
}

namespace {

// The running session's sorted insert (the find through the vector's slot
// 3 with mode 3; the inlined insertAt growing through 0x463bc0).
void InsertSession(RunningSessionVector* list, framework::CRunningSession* local) {
    std::int32_t at = 0;
    if (list->length != 0) {
        list->Find(local, kFindInsert, &at);
    }
    if (at > static_cast<std::int32_t>(list->length)) {
        at = static_cast<std::int32_t>(list->length);  // (the library's empty error hook 0x59f200 first)
    } else if (at < 0) {
        at = 0;
    }
    if (list->length == list->capacity) {
        if (list->grow == 0 || S3RE_CALL(kRunningSessionsResize, RunningSessionVector_Resize)(list, nullptr, list->capacity + list->grow) == 0) {
            return;
        }
    }
    framework::CRunningSession* const elements = list->Elements();
    const auto length = static_cast<std::int32_t>(list->length);
    if (at == length) {
        if (elements + at != nullptr) {
            elements[at].CopyConstruct(local);
        }
    } else {
        framework::CRunningSession* const last = elements + length;
        if (last != nullptr) {
            last->CopyConstruct(last - 1);
        }
        for (std::int32_t i = length - 2; i >= at; --i) {
            elements[i + 1].Assign(&elements[i]);
        }
        elements[at].Assign(local);
    }
    ++list->length;
    ++list->filled;
}

int DestroyLocalSession(framework::CRunningSession* local) {
    S3RE_CALL(kSessionDestroy, DestroyStringMember50_45f060)(local, nullptr);
    return EXCEPTION_CONTINUE_SEARCH;
}

void InsertSessionGuarded(RunningSessionVector* list, framework::CRunningSession* local) {
    __try {
        InsertSession(list, local);
    } __finally {
        if (AbnormalTermination()) {
            DestroyLocalSession(local);
        }
    }
}

}  // namespace

// Purpose: IDirectPlay4::EnumSessions callback of EnumSessions: adds each
// session found to the sorted list of running sessions; stops on the
// timeout.
std::uint32_t __stdcall DirectX_CDirectPlay_CollectSession(const framework::SessionDescription* desc, std::uint32_t* timeout,
                                                          std::uint32_t flags, VectorBase* list) {
    static_cast<void>(timeout);
    if (flags == kEnumSessionsTimedOut) {
        return 0;
    }
    framework::CRunningSession local;
    local.ConstructFromDescription(desc);
    InsertSessionGuarded(static_cast<RunningSessionVector*>(list), &local);
    // The local destroyed (its name: split, erase, freed; inlined).
    msvc6::String_Destroy(&local.name, nullptr);
    return 1;
}

// A DPCOMPOUNDADDRESSELEMENT.
struct AddressElement {
    std::uint32_t guidDataType[4];
    std::uint32_t dataSize;
    const void* data;
};
static_assert(sizeof(AddressElement) == 0x18);

namespace {

// The short name: "Configured Internet Connection" through a local (EH
// state 3: the local freed on a throw).
void AssignShortName(msvc6::String* name) {
    msvc6::String local{};
    local.Tidy(0);
    __try {
        local.AssignChars(texts::kConfiguredInternetConnection.c_str(),
                          msvc6::detail::Length(texts::kConfiguredInternetConnection.c_str()));
        name->AssignSubstr(&local, 0, msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            UnwindThen(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &local);
        }
    }
    local.Tidy(1);
}

// The long name: "Internet connection to " + host (EH state 4: the sum
// destroyed on a throw).
void AssignLongName(msvc6::String* name, const msvc6::String* host) {
    msvc6::String sum{};
    const msvc6::String* const result = msvc6::Join(&sum, texts::kInternetConnectionTo.c_str(), host);
    __try {
        msvc6::String_AssignSubstr(name, nullptr, result, 0, msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            UnwindThen(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &sum);
        }
    }
    msvc6::String_Destroy(&sum, nullptr);
}

// The body with the local CDirectPlay alive (EH state 2).
void BuildTcpConnection(CConnectionShortcut* shortcut, framework::CDirectPlay* play, const msvc6::String* host) {
    __try {
        AddressElement elements[2];
        std::memcpy(elements[0].guidDataType, g_dpaidServiceProvider.get(), kGuidBytes);
        elements[0].dataSize = kGuidBytes;
        elements[0].data = g_dpspGuidTcpip.get();
        std::memcpy(elements[1].guidDataType, g_dpaidINet.get(), kGuidBytes);
        elements[1].dataSize = host->len + 1;
        elements[1].data = host->ptr != nullptr ? host->ptr : g_stringNullBuffer;
        std::uint32_t size = kAddressBufferBytes;
        std::uint8_t buffer[kAddressBufferBytes];
        play->DPLConnect();
        play->DPLCreateCompoundAddress(elements, 2, buffer, &size);
        play->DPLDisconnect();
        std::memcpy(&shortcut->serviceProvider, g_dpspGuidTcpip.get(), kGuidBytes);
        shortcut->connection = msvc6::GameOperatorNew(size);
        if (shortcut->connection == nullptr) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
                texts::kLpConnection.c_str(), texts::kNetsessionFile.c_str(), kLineTcpConnection);
        }
        std::memcpy(shortcut->connection, buffer, size);
        shortcut->connectionSize = size;
        AssignShortName(&shortcut->shortName);
        AssignLongName(&shortcut->longName, host);
        shortcut->flags = 0;
    } __finally {
        if (AbnormalTermination()) {
            UnwindThen(S3RE_CALL(kDirectPlayDestroy, DirectX_CDirectPlay_Destroy), play);
        }
    }
}

}  // namespace

// (A throw destroys the CConnectionShortcut part.)
framework::CTCPConnectionShortcut::CTCPConnectionShortcut(const msvc6::String& host) {
    S3RE_ORIGINAL_VTABLE(this, kCTCPConnectionShortcut);
    msvc6::ObjectBytes<CDirectPlay> play;
    play->Construct();
    BuildTcpConnection(this, play.get(), &host);
    play->Destroy();
}

namespace {

void ConstructTcp(CConnectionShortcut* shortcut, const msvc6::String* host) {
    ::new (shortcut) framework::CTCPConnectionShortcut(*host);
}

void ConstructTcpGuarded(CConnectionShortcut* shortcut, msvc6::String* host) {
    __try {
        ConstructTcp(shortcut, host);
    } __finally {
        if (AbnormalTermination()) {
            UnwindThen(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), host);
        }
    }
}

}  // namespace

// Purpose: the connection record of a TCP/IP connection to a host (an
// Internet game): its DirectPlay address built by the lobby interface.
s3re::game::framework::CConnectionShortcut* __fastcall DirectX_CTCPConnectionShortcut_Construct(CConnectionShortcut* self, void*, msvc6::String host) {
    ConstructTcpGuarded(self, &host);
    // The by-value host destroyed (inlined: split, erase, freed).
    msvc6::String_Destroy(&host, nullptr);
    return self;
}

// Purpose: dispatches a DirectPlay system message to the session's handler
// for it.
void __fastcall DirectX_CGameNetSession_OnSystemMessage(framework::CGameNetSession* self, void*, const std::uint32_t* message,
                                                        std::uint32_t) {
    PlayerIndexVector* const index = &self->playerIndex;
    // message[1]: the DPPLAYERTYPE of the player / group messages (read only
    // for them, like the original).
    const auto player = [message] { return message[1] == kPlayerTypePlayer; };
    switch (message[0]) {
    case kDPSysSessionLost:
        DebugLog(texts::kDPSysSessionLost);
        self->OnSessionLost(message);
        return;
    case kDPSysDestroyPlayerOrGroup:
        DebugLog(texts::kDPSysDestroyPlayer);
        if (!player()) {
            self->OnDestroyGroup(message);
        } else if (Contains(index, message[2])) {
            self->OnDestroyPlayer(message);
        }
        return;
    case kDPSysCreatePlayerOrGroup:
        DebugLog(texts::kDPSysCreatePlayer);
        if (!player()) {
            self->OnCreateGroup(message);
        } else if (!Contains(index, message[2])) {
            self->OnCreatePlayer(reinterpret_cast<const framework::CreatePlayerMessage*>(message));
        }
        return;
    case kDPSysHost:
        DebugLog(texts::kDPSysHost);
        self->OnHost(message);
        return;
    case kDPSysSetPlayerOrGroupData:
        if (player()) {
            self->OnSetPlayerData(message);
        } else {
            self->OnSetGroupData(message);
        }
        return;
    case kDPSysSetSessionDesc:
        DebugLog(texts::kDPSysSetSessionDesc);
        self->OnSetSessionDesc(message);
        return;
    default:
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
            texts::kDPSysUnsupported.c_str(), texts::kNetsessionFile.c_str(), kLineUnsupportedMessage);
        return;
    }
}

S3RE_HOOK(0x005bb950, DirectX_CGameNetSession_DPClose, decltype(&DirectX_CGameNetSession_DPClose), Original_DirectX_CGameNetSession_DPClose,
          DirectX_CGameNetSession_DPClose);
S3RE_HOOK(0x005bb630, DirectX_CGameNetSession_Startup, decltype(&DirectX_CGameNetSession_Startup), Original_DirectX_CGameNetSession_Startup,
          DirectX_CGameNetSession_Startup);
S3RE_HOOK(0x005bbd10, DirectX_CGameNetSession_GetSessionDesc, decltype(&DirectX_CGameNetSession_GetSessionDesc),
          Original_DirectX_CGameNetSession_GetSessionDesc, DirectX_CGameNetSession_GetSessionDesc);
S3RE_HOOK(0x005bbed0, DirectX_CGameNetSession_FindSession, decltype(&DirectX_CGameNetSession_FindSession),
          Original_DirectX_CGameNetSession_FindSession, DirectX_CGameNetSession_FindSession);
S3RE_HOOK(0x005bacb0, DirectX_CTCPConnectionShortcut_Construct, decltype(&DirectX_CTCPConnectionShortcut_Construct),
          Original_DirectX_CTCPConnectionShortcut_Construct, DirectX_CTCPConnectionShortcut_Construct);
S3RE_HOOK(0x005bc310, DirectX_CDirectPlay_CollectSession, decltype(&DirectX_CDirectPlay_CollectSession), Original_DirectX_CDirectPlay_CollectSession,
          DirectX_CDirectPlay_CollectSession);
S3RE_HOOK(0x005bcad0, DirectX_CGameNetSession_OnDestroyPlayer,decltype(&DirectX_CGameNetSession_OnDestroyPlayer),
          Original_DirectX_CGameNetSession_OnDestroyPlayer, DirectX_CGameNetSession_OnDestroyPlayer);
S3RE_HOOK(0x005bbd60, DirectX_CDirectPlay_EnumSessions, decltype(&DirectX_CDirectPlay_EnumSessions), Original_DirectX_CDirectPlay_EnumSessions,
          DirectX_CDirectPlay_EnumSessions);
S3RE_HOOK(0x005bbfe0, DirectX_CDirectPlay_GetPlayers, decltype(&DirectX_CDirectPlay_GetPlayers), Original_DirectX_CDirectPlay_GetPlayers,
          DirectX_CDirectPlay_GetPlayers);
S3RE_HOOK(0x005bcdc0, DirectX_CGameNetSession_OnSystemMessage, decltype(&DirectX_CGameNetSession_OnSystemMessage),
          Original_DirectX_CGameNetSession_OnSystemMessage, DirectX_CGameNetSession_OnSystemMessage);

// ---------------------------------------------------------------------------
// CGameNetSession: the enumeration callbacks
// ---------------------------------------------------------------------------

namespace {

// WCValOrderedVector<CConnectionShortcut>::append, inlined in 0x5bc1a0.
void AppendShortcut(ShortcutVector* list, const CConnectionShortcut* shortcut) {
    std::int32_t at = static_cast<std::int32_t>(list->length);
    if (at < 0) {
        at = 0;
    }
    if (list->length == list->capacity) {
        if (list->grow == 0) {
            return;
        }
        const std::uint32_t capacity = list->capacity + list->grow;
        if (S3RE_CALL(kShortcutBareResize, watcom::ConnectionShortcutVector_BareResize)(list, nullptr, capacity) == 0) {
            return;
        }
        if (list->length > capacity) {
            list->length = capacity;
        }
    }
    CConnectionShortcut* const elements = list->Elements();
    const auto length = static_cast<std::int32_t>(list->length);
    if (at == length) {
        if (elements + at != nullptr) {
            elements[at].CopyConstruct(shortcut);
        }
    } else {
        CConnectionShortcut* const last = elements + length;
        if (last != nullptr) {
            last->CopyConstruct(last - 1);
        }
        for (std::int32_t i = length - 2; i >= at; --i) {
            elements[i + 1].Assign(&elements[i]);
        }
        elements[at].Assign(shortcut);
    }
    ++list->length;
    ++list->filled;
}

void AppendShortcutUnwinding(ShortcutVector* list, const CConnectionShortcut* made, CConnectionShortcut* shortcut) {
    __try {
        AppendShortcut(list, made);
    } __finally {
        if (AbnormalTermination()) {
            UnwindThen(S3RE_CALL(kShortcutDestroy, DirectX_CConnectionShortcut_Destroy), shortcut);
        }
    }
}

}  // namespace

// Purpose: IDirectPlay4::EnumConnections callback: adds each connection
// (service provider) DirectPlay reports to the session's list.
std::uint32_t __stdcall DirectX_CGameNetSession_CollectConnection(const s3re::game::framework::Guid* provider, const void* connection,
                                                                  std::uint32_t size, const framework::DirectPlayName* name,
                                                                  std::uint32_t flags, CGameNetSession* session) {
    msvc6::ObjectBytes<CConnectionShortcut> shortcut;
    const void* const made = shortcut->Construct(provider, connection, size, name, flags);
    AppendShortcutUnwinding(&session->shortcuts, static_cast<const CConnectionShortcut*>(made), shortcut.get());
    shortcut->Destroy();
    return 1;
}

// Purpose: IDirectPlay4::EnumPlayers callback of GetPlayers: adds a record
// of each player to the list GetPlayers fills.
std::uint32_t __stdcall DirectX_CGameNetSession_CollectPlayer(std::uint32_t id, std::uint32_t, const framework::DirectPlayName* name,
                                                              std::uint32_t, CGameNetSession* session) {
    void* const block = msvc6::GameOperatorNew(sizeof(CPlayer));
    CPlayer* const player = block != nullptr ? ConstructRemote(block, id, name) : nullptr;
    if (player == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
            texts::kLpPlayer.c_str(), texts::kNetsessionFile.c_str(), kLineCollectPlayer);
    }
    player->SetDirectPlay(session);
    InsertSorted(static_cast<PlayerVector*>(session->playerList), player,
                 S3RE_CALL(0x00429a00, watcom::PtrVector_Resize));
    return 1;
}

S3RE_HOOK(0x005bc1a0, DirectX_CGameNetSession_CollectConnection, decltype(&DirectX_CGameNetSession_CollectConnection),
          Original_DirectX_CGameNetSession_CollectConnection, DirectX_CGameNetSession_CollectConnection);
S3RE_HOOK(0x005bc770, DirectX_CGameNetSession_CollectPlayer, decltype(&DirectX_CGameNetSession_CollectPlayer),
          Original_DirectX_CGameNetSession_CollectPlayer, DirectX_CGameNetSession_CollectPlayer);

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

constexpr std::uint32_t kLineIndexSessionPlayer = 596;
constexpr std::uint32_t kDescInstanceOffset = 8;    // DPSESSIONDESC2::guidInstance

}  // namespace

// Purpose: IDirectPlay4::EnumPlayers callback of Open: adds a record of
// each player already in the joined session to the player index.
std::uint32_t __stdcall DirectX_CGameNetSession_IndexSessionPlayer(std::uint32_t id, std::uint32_t, const framework::DirectPlayName* name,
                                                                   std::uint32_t, CGameNetSession* session) {
    framework::CPlayer* const player =
        session->CreateRemotePlayer(id, name);
    if (player == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
            texts::kLpPlayer.c_str(), texts::kNetsessionFile.c_str(), kLineIndexSessionPlayer);
    }
    player->SetDirectPlay(session);
    PlayerIndex entry;
    entry.Construct(player);
    InsertIndex(&session->playerIndex, entry);
    watcom::ErrorHook(&entry);
    return 1;
}

// Purpose: IDirectPlay4::EnumSessions callback of FindSession: stops the
// search when the session looked for shows up and keeps its description.
std::uint32_t __stdcall DirectX_CGameNetSession_MatchSession(const std::uint8_t* desc, std::uint32_t,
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

S3RE_HOOK(0x005bc5f0, DirectX_CGameNetSession_IndexSessionPlayer, decltype(&DirectX_CGameNetSession_IndexSessionPlayer),
          Original_DirectX_CGameNetSession_IndexSessionPlayer, DirectX_CGameNetSession_IndexSessionPlayer);
using MatchSessionFn = decltype(&DirectX_CGameNetSession_MatchSession);
S3RE_HOOK(0x005bc580, DirectX_CGameNetSession_MatchSession, MatchSessionFn,
          Original_DirectX_CGameNetSession_MatchSession, DirectX_CGameNetSession_MatchSession);

// ---------------------------------------------------------------------------
// CGameNetSession::GetConnections
// ---------------------------------------------------------------------------

namespace {

// The try block of GetConnections' loop: the checked operator[] and
// Connect.
void ConnectAt(CGameNetSession* session, std::uint32_t i) {
    ShortcutVector* const list = &session->shortcuts;
    const std::uint32_t at = watcom::CheckedIndex(list, static_cast<std::int32_t>(i), [list] {
        return S3RE_CALL(kShortcutBareResize, watcom::ConnectionShortcutVector_BareResize)(list, nullptr, 1);
    });
    session->Connect(&(*list)[at]);
}

void TryConnectAt(CGameNetSession* session, std::uint32_t i, CaughtException* caught) {
    __try {
        ConnectAt(session, i);
    } __except (CodeFilter(GetExceptionInformation()->ExceptionRecord, caught, kDPErrUnavailable)) {
    }
}

// The catch body: the connection removed (removeAt() inlined: the position
// clamped into the list).
void RemoveShortcutAt(ShortcutVector* list, std::uint32_t i) {
    if (list->length == 0) {
        return;
    }
    const auto last = static_cast<std::int32_t>(list->length - 1);
    auto at = static_cast<std::int32_t>(i);
    if (at < 0) {
        at = 0;
    } else if (at > last) {
        at = last;
    }
    for (std::int32_t k = at; k < static_cast<std::int32_t>(list->length - 1); ++k) {
        CConnectionShortcut* const entry = list->Elements() + k;
        entry->Assign(entry + 1);
    }
    framework::DestructorOf(&(*list)[list->length - 1]).DeletingDestructor(0);
    --list->length;
    --list->filled;
}

}  // namespace

// Purpose: the list of connections (service providers) DirectPlay offers
// for the game; built on the first call, without the ones that cannot be
// used.
VectorBase* __fastcall DirectX_CGameNetSession_GetConnections(framework::CGameNetSession* self, void*) {
    CGameNetSession* const session = self;
    ShortcutVector* const list = &session->shortcuts;
    if (list->length != 0) {
        return list;
    }
    bool created = false;
    if (session->play == nullptr) {
        created = true;
        self->DPConnect();
    }
    const framework::Guid* const application = session->application;
    const bool anyApplication = std::memcmp(application, &g_guidNull, sizeof(framework::Guid)) == 0;
    self->DPEnumConnections(anyApplication ? nullptr : application, kCollectConnectionCallback, self,
                            kEnumConnectionsFlags);
    std::uint32_t i = 0;
    while (i < list->length) {
        CaughtException caught;
        TryConnectAt(session, i, &caught);
        if (!caught.caught) {
            ++i;
            continue;
        }
        if (caught.object == nullptr) {
            CodeOf(nullptr);  // faults like the original's catch
        }
        RemoveShortcutAt(list, i);
        msvc6::DeleteCaughtException(caught.object);
    }
    if (created) {
        self->DPDisconnect();
    }
    return list;
}

S3RE_HOOK(0x005bbb00, DirectX_CGameNetSession_GetConnections, decltype(&DirectX_CGameNetSession_GetConnections),
          Original_DirectX_CGameNetSession_GetConnections, DirectX_CGameNetSession_GetConnections);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: each case runs one member through the original and ours on the
// same scene (test/scene.h). The session, its vectors and the players live
// in the scene with the fake thiscall vtable (their virtual members, the
// index's find included, are recorded and answer from the run's Rng); the
// IDirectPlay4A is a fake COM object; the callees are recording stubs that
// may throw a CDirectPlayException (ThrowIfDPFailed 0x5bb890 with an
// error). Compared: EAX, the throw, the heap / COM / virtual calls, the
// stub calls, DebugLog, the scene and the heap.
// ---------------------------------------------------------------------------

namespace {

using test::scene::Get32;
using test::scene::Put32;
using test::scene::SceneAt;
using test::scene::ScenePtr;

constexpr std::size_t kPlay = 0x40;           // the fake IDirectPlay4A
constexpr std::size_t kSession = 0x100;       // a CGameNetSession (0x94 bytes)
constexpr std::size_t kIndexData = 0x400;     // the player index's entries (up to 16)
constexpr std::size_t kShortcutData = 0x500;  // the connection list's elements (up to 4)
constexpr std::size_t kPlayer = 0x800;        // a CGameLocalPlayer / CGameRemotePlayer (0x48 bytes)
constexpr std::size_t kPlayer2 = 0x880;       // another player
constexpr std::size_t kMessage = 0x900;       // a DirectPlay system message
constexpr std::size_t kSize = 0xa00;          // a size (Receive's second argument)
constexpr std::size_t kFrom = 0xa10;          // Receive's third argument
constexpr std::size_t kShortcut = 0xb00;      // a CConnectionShortcut
constexpr std::size_t kOut = 0xc00;           // a SessionDesc
constexpr std::size_t kDesc = 0xc80;          // a DPSESSIONDESC2
constexpr std::size_t kGuid = 0xe00;          // a GUID
constexpr std::size_t kList = 0xd00;          // the player list of GetPlayers (+0x90)
constexpr std::size_t kHost = 0x1700;          // the host string (CTCPConnectionShortcut)
constexpr std::size_t kHostBuffer = 0x1710;    // its buffer
constexpr std::size_t kSessions = 0x1200;      // a WCValSortedVector<CRunningSession> (CollectSession)
constexpr std::size_t kSessionData = 0x1300;   // its elements (up to 8 x 0x60)
constexpr std::size_t kSessionNames = 0x1600;  // their names' buffers (8 x 0x40)
constexpr std::size_t kNameBuffers = 0x1000;  // the players' name buffers (GetPlayers, 4 x 0x40)
constexpr std::size_t kListData = 0xd40;      // its entries (up to 16)
constexpr std::uint32_t kListSlots = 32;      // its virtual members: slots 32.. of the fake vtable
constexpr std::uint32_t kListFind = (kListSlots + 3) * 4;
// The index's virtual members are slots 16.. of the fake vtable (the
// session's own slots overlap with the find's).
constexpr std::uint32_t kIndexSlots = 16;
constexpr std::uint32_t kIndexFind = (kIndexSlots + 3) * 4;
constexpr std::uint32_t kIndexLengthChanged = (kIndexSlots + 1) * 4;
constexpr std::uint32_t kMaxIndex = 16;

std::uint32_t g_args[4];

std::uint32_t Rand() { return test::scene::Current().rng.Next32(); }
bool Chance(std::uint32_t n, std::uint32_t d) { return test::scene::Current().rng.Chance(n, d); }

// Whether a stub threw in this run; cleared when a run's stubs are installed.
bool g_threw = false;

// Throws a CDirectPlayException the way the DirectPlay wrappers do.
void ThrowDirectPlayException() {
    g_threw = true;
    const auto hr = static_cast<std::int32_t>(0x88770000u | test::scene::Current().rng.Below(0x100));
    ThrowIfFailed(hr, texts::kDPOpen);
}

// The stub effects: a random EAX, sometimes a throw.
std::uint32_t Returns(game::CGameData*, std::uint32_t, const std::uint32_t*) { return Rand(); }
std::uint32_t MayThrow(game::CGameData*, std::uint32_t, const std::uint32_t*);
// DPLCreateCompoundAddress: some address bytes and their size.
std::uint32_t CompoundAddressEffect(game::CGameData* d, std::uint32_t self, const std::uint32_t* args) {
    const std::uint32_t eax = MayThrow(d, self, args);
    auto* const buffer = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(args[2]));
    auto* const size = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[3]));
    *size = Rand() % 0x80;
    for (std::uint32_t i = 0; i < *size; ++i) {
        buffer[i] = static_cast<std::uint8_t>(Rand());
    }
    return eax;
}
// SessionDesc(desc) (0x5bb0b0): the description copied, an empty name.
std::uint32_t DescConstructEffect(game::CGameData*, std::uint32_t self, const std::uint32_t* args) {
    auto* const out = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(self));
    std::memcpy(out, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(args[0])), kRunningSessionName);
    std::memset(out + kRunningSessionName, 0, kRunningSessionBytes - kRunningSessionName);
    return self;
}
std::uint32_t MayThrow(game::CGameData*, std::uint32_t, const std::uint32_t*) {
    if (Chance(1, 4)) {
        ThrowDirectPlayException();
    }
    return Rand();
}
// For what a base class's destructor calls: as MayThrow, but not when this run
// already threw. That exception may be unwinding through the destructor, and
// a second one then ends the process, in the original too.
std::uint32_t MayThrowFirst(game::CGameData* d, std::uint32_t self, const std::uint32_t* args) {
    return g_threw ? Rand() : MayThrow(d, self, args);
}
// CLocalPlayer::Create: the player gets an id.
std::uint32_t CreateEffect(game::CGameData* d, std::uint32_t self, const std::uint32_t* args) {
    const std::uint32_t eax = MayThrow(d, self, args);
    Put32(kPlayer + 8, Chance(1, 4) ? 0 : 1 + Rand() % 40);
    return eax;
}
// DPLGetConnectionSettings: sometimes DPERR_NOTLOBBIED, sometimes another
// error.
std::uint32_t SettingsEffect(game::CGameData* d, std::uint32_t self, const std::uint32_t* args) {
    if (Chance(1, 3)) {
        ThrowIfFailed(static_cast<std::int32_t>(kDPErrNotLobbied), texts::kDPOpen);
    }
    return MayThrow(d, self, args);
}

// Connect: sometimes DPERR_UNAVAILABLE.
std::uint32_t ConnectEffect(game::CGameData* d, std::uint32_t self, const std::uint32_t* args) {
    if (Chance(1, 4)) {
        ThrowIfFailed(static_cast<std::int32_t>(kDPErrUnavailable), texts::kDPOpen);
    }
    return MayThrow(d, self, args);
}

// DPEnumConnections: the list gets entries (as the callback would add).
std::uint32_t EnumConnectionsEffect(game::CGameData* d, std::uint32_t self, const std::uint32_t* args) {
    const std::uint32_t eax = MayThrow(d, self, args);
    const std::uint32_t capacity = Get32(kSession + 0x2c + 0x0c);
    if (Get32(kSession + 0x2c + 8) != 0 && capacity != 0) {
        const std::uint32_t length = 1 + Rand() % capacity;
        Put32(kSession + 0x2c + 0x14, length);
        Put32(kSession + 0x2c + 0x10, length);
    }
    return eax;
}

// The fake clock and Sleep (the import entries are patched during a run).
std::uint32_t g_now = 0;
std::uint32_t __stdcall FakeTimeGetTime() {
    g_now += 1 + test::scene::Current().rng.Below(9000);
    return g_now;
}
void __stdcall FakeSleep(std::uint32_t milliseconds) { test::scene::Log({0x51ee0000u, milliseconds}); }

// CLocalPlayer::Receive: the sender id, AL mostly 1.
std::uint32_t ReceiveEffect(game::CGameData*, std::uint32_t, const std::uint32_t* args) {
    auto* const from = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[2]));
    if (!Chance(1, 8)) {
        *from = Chance(1, 4) ? 0 : 1 + Rand() % 40;
    }
    const std::uint32_t eax = Rand();
    return Chance(3, 4) ? (eax & ~0xFFu) | 1 : eax;
}

// The virtual members of the fake objects.
std::uint32_t VirtualResult(int slot, std::uint32_t self, std::uint32_t* args) {
    switch (slot) {
    case 0x08:  // the session's CreateRemotePlayer; noqa-style: offsets
        return Chance(1, 4) ? 0 : SceneAt(kPlayer2);
    case kIndexFind:
    case kListFind: {  // a sorted vector's find (key*, mode, int* at)
        const std::uint32_t length = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(self) + 0x14);
        if (Chance(3, 4)) {
            *reinterpret_cast<std::int32_t*>(static_cast<std::uintptr_t>(args[2])) =
                static_cast<std::int32_t>(Rand() % (length + 5)) - 2;
        }
        return Chance(1, 3) ? 0 : 1 + Rand() % 3;
    }
    default:
        return Rand();
    }
}

void RandomVector(test::Rng& rng, std::size_t at, std::size_t data, std::uint32_t maxCapacity,
                  std::uint32_t firstSlot) {
    Put32(at, test::scene::ThisVtableAddress() + 4 * firstSlot);
    const bool block = !rng.Chance(1, 8);
    const std::uint32_t capacity = block ? rng.Below(maxCapacity + 1) : 0;
    Put32(at + 8, block ? SceneAt(data) : 0);
    Put32(at + 0x0c, capacity);
    std::uint32_t length = rng.Chance(1, 3) ? capacity : rng.Below(capacity + 1);
    if (rng.Chance(1, 6)) {
        length = rng.Below(3);
    }
    Put32(at + 0x14, length);
    std::int32_t filled = static_cast<std::int32_t>(length);
    if (rng.Chance(1, 6)) {
        filled = static_cast<std::int32_t>(rng.Below(capacity + 1)) - (rng.Chance(1, 2) ? 3 : 0);
    }
    Put32(at + 0x10, static_cast<std::uint32_t>(filled));
    Put32(at + 0x18, rng.Chance(1, 4) ? 0 : rng.Below(6));
}

void RandomPlayer(test::Rng& rng, std::size_t at) {
    Put32(at, test::scene::ThisVtableAddress());
    Put32(at + 4, SceneAt(kSession));
    Put32(at + 8, rng.Chance(1, 6) ? 0 : 1 + rng.Below(40));
    ScenePtr(at)[0x44] = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : rng.Chance(3, 4) ? 1 : rng.Next32());
}

void Setup(test::Rng& rng) {
    Put32(kPlay, test::scene::Address(test::scene::ComVtable()));
    Put32(kSession, test::scene::ThisVtableAddress());
    Put32(kSession + 4, SceneAt(kPlay));
    RandomVector(rng, kSession + 0x10, kIndexData, kMaxIndex, kIndexSlots);
    RandomVector(rng, kSession + 0x2c, kShortcutData, 4, 0);
    RandomVector(rng, kList, kListData, kMaxIndex - 1, kListSlots);
    RandomVector(rng, kSessions, kSessionData, 8, kListSlots);
    if (Get32(kSessions + 8) == 0) {
        Put32(kSessions + 0x14, 0);
        Put32(kSessions + 0x10, 0);
    } else {
        // filled = length (the copies loop over filled); names valid strings
        Put32(kSessions + 0x10, Get32(kSessions + 0x14));
    }
    Put32(kSessions + 0x18, rng.Chance(1, 4) ? 0 : 1 + rng.Below(3));
    for (std::uint32_t i = 0; i < 8; ++i) {
        test::scene::PutRandomString(rng, kSessionData + i * kRunningSessionBytes + kRunningSessionName,
                                     kSessionNames + i * 0x40);
    }
    Put32(kSession + 0x90, SceneAt(kList));
    // The application GUID (+0x48 points to it): GUID_NULL or another.
    Put32(kSession + 0x48, SceneAt(kGuid));
    std::memcpy(ScenePtr(kGuid), &g_guidNull, 16);
    if (rng.Chance(1, 2)) {
        ScenePtr(kGuid)[rng.Below(16)] ^= 1;
    }
    if (rng.Chance(1, 4)) {
        Put32(kSession + 4, 0);  // no IDirectPlay4A yet
    }
    if (rng.Chance(1, 2)) {
        Put32(kSession + 0x2c + 0x14, 0);  // an empty connection list
    }
    for (std::uint32_t i = 0; i < kMaxIndex; ++i) {
        const std::size_t entry = kIndexData + 8 * i;
        Put32(entry, 1 + rng.Below(40));
        const std::uint32_t players[] = {0, SceneAt(kPlayer), SceneAt(kPlayer2)};
        Put32(entry + 4, players[rng.Below(3)]);
    }
    for (std::uint32_t i = 0; i < 4; ++i) {
        Put32(kShortcutData + 0x40 * i, test::scene::ThisVtableAddress());
    }
    ScenePtr(kSession)[0x4c] = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : rng.Chance(3, 4) ? 1 : rng.Next32());
    RandomPlayer(rng, kPlayer);
    RandomPlayer(rng, kPlayer2);
    Put32(kFrom, rng.Next32());
    // A system message: a DPSYS type, the player type, an id.
    const std::uint32_t types[] = {3, 5, 0x31, 0x101, 0x102, 0x103, 0x104, rng.Next32()};
    Put32(kMessage, types[rng.Below(8)]);
    Put32(kMessage + 4, rng.Chance(2, 3) ? 1 : rng.Below(3));
    Put32(kMessage + 8, 1 + rng.Below(40));
    for (std::uint32_t& arg : g_args) {
        arg = rng.Next32();
    }
}

using Fn0 = std::uint32_t(__fastcall*)(std::uint32_t self, std::uint32_t edx);
using Fn1 = std::uint32_t(__fastcall*)(std::uint32_t self, std::uint32_t edx, std::uint32_t a);
using Fn2 = std::uint32_t(__fastcall*)(std::uint32_t self, std::uint32_t edx, std::uint32_t a, std::uint32_t b);
using Fn3 = std::uint32_t(__fastcall*)(std::uint32_t self, std::uint32_t edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c);
using Fn4 = std::uint32_t(__fastcall*)(std::uint32_t self, std::uint32_t edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c, std::uint32_t d);

enum class Self { Session, Index, Entry, Player };

std::uint32_t SelfAddress(Self self) {
    switch (self) {
    case Self::Session:
        return SceneAt(kSession);
    case Self::Index:
        return SceneAt(kSession + 0x10);
    case Self::Entry:
        return SceneAt(kIndexData);
    default:
        return SceneAt(kPlayer);
    }
}

enum class Args {
    None, Value, Small, Shortcut, Message, Entry, Player, PlayerOrNull, Two, RemotePlayer, NamedPlayer, LocalPlayer, Data, Send, Receive, Out, Find, System,
    EnumConnection, EnumPlayer, EnumSessions, GetPlayers, CollectSession, TcpShortcut, MatchSession
};

std::uint32_t Invoke(std::uintptr_t fn, Self self, Args args) {
    const std::uint32_t at = SelfAddress(self);
    switch (args) {
    case Args::None:
        return reinterpret_cast<Fn0>(fn)(at, 0);
    case Args::Value:
        return reinterpret_cast<Fn1>(fn)(at, 0, g_args[0]);
    case Args::Small:
        return reinterpret_cast<Fn1>(fn)(at, 0, g_args[0] % 24);
    case Args::Shortcut:
        return reinterpret_cast<Fn1>(fn)(at, 0, SceneAt(kShortcut));
    case Args::Message:
        Put32(kMessage + 8, 1 + g_args[1] % 40);
        return reinterpret_cast<Fn1>(fn)(at, 0, SceneAt(kMessage));
    case Args::Entry:
        return reinterpret_cast<Fn1>(fn)(at, 0, SceneAt(kIndexData + 8 * (g_args[0] % 4)));
    case Args::Player:
        return reinterpret_cast<Fn1>(fn)(at, 0, SceneAt(kPlayer2));
    case Args::PlayerOrNull:
        return reinterpret_cast<Fn1>(fn)(at, 0, (g_args[0] & 3) == 0 ? 0 : SceneAt(kPlayer2));
    case Args::Two:
        return reinterpret_cast<Fn2>(fn)(at, 0, g_args[0], g_args[1]);
    case Args::RemotePlayer: {
        // A DPNAME whose texts are there or null.
        test::Rng& rng = test::scene::Current().rng;
        for (const std::size_t text : {kNameBuffers, kNameBuffers + 0x40}) {
            const std::uint32_t length = rng.Below(0x3f);
            for (std::uint32_t i = 0; i < length; ++i) {
                ScenePtr(text)[i] = static_cast<std::uint8_t>(1 + rng.Below(255));
            }
            ScenePtr(text)[length] = 0;
        }
        Put32(kDesc + 8, rng.Chance(1, 4) ? 0 : SceneAt(kNameBuffers));
        Put32(kDesc + 0x0c, rng.Chance(1, 4) ? 0 : SceneAt(kNameBuffers + 0x40));
        return reinterpret_cast<Fn2>(fn)(at, 0, g_args[0], SceneAt(kDesc));
    }
    case Args::NamedPlayer:
        // The player's names are valid strings (~CPlayer frees them).
        test::scene::PutRandomString(test::scene::Current().rng, kPlayer + 0x0c, kNameBuffers);
        test::scene::PutRandomString(test::scene::Current().rng, kPlayer + 0x1c, kNameBuffers + 0x40);
        return reinterpret_cast<Fn0>(fn)(at, 0);
    case Args::LocalPlayer:
        // As NamedPlayer, and what ~CLocalPlayer frees: the waitable part
        // without a bag and with a handle it doesn't own, the message event
        // (its handle part is the recording fake kPlayer2) or none.
        test::scene::PutRandomString(test::scene::Current().rng, kPlayer + 0x0c, kNameBuffers);
        test::scene::PutRandomString(test::scene::Current().rng, kPlayer + 0x1c, kNameBuffers + 0x40);
        Put32(kPlayer + 0x38, 0);
        Put32(kPlayer + 0x3c, 0);
        Put32(kPlayer + 0x40, (g_args[1] & 3) == 0 ? 0 : SceneAt(kPlayer2) - 4);
        return reinterpret_cast<Fn0>(fn)(at, 0);
    case Args::Data:
        return reinterpret_cast<Fn3>(fn)(at, 0, g_args[0], SceneAt(kSize), g_args[2]);
    case Args::Send:
        return reinterpret_cast<Fn4>(fn)(at, 0, (g_args[0] & 3) == 0 ? 0 : SceneAt(kPlayer2), g_args[1], g_args[2],
                                         g_args[3]);
    case Args::Out:
        return reinterpret_cast<Fn1>(fn)(at, 0, SceneAt(kOut));
    case Args::Find:
        return reinterpret_cast<Fn2>(fn)(at, 0, SceneAt(kDesc), g_args[1]);
    case Args::System:
        return reinterpret_cast<Fn2>(fn)(at, 0, SceneAt(kMessage), g_args[2]);
    case Args::EnumConnection: {
        using Fn = std::uint32_t(__stdcall*)(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                             std::uint32_t, std::uint32_t);
        return reinterpret_cast<Fn>(fn)(SceneAt(kDesc), SceneAt(kShortcut), g_args[0] % 64, SceneAt(kMessage),
                                        g_args[1], SceneAt(kSession));
    }
    case Args::EnumPlayer: {
        using Fn = std::uint32_t(__stdcall*)(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                             std::uint32_t);
        return reinterpret_cast<Fn>(fn)(1 + g_args[0] % 40, g_args[1], SceneAt(kMessage), g_args[2],
                                        SceneAt(kSession));
    }
    case Args::TcpShortcut: {
        test::scene::PutRandomString(test::scene::Current().rng, kHost, kHostBuffer);
        msvc6::String host;
        std::memcpy(&host, ScenePtr(kHost), sizeof(host));
        using Fn = std::uint32_t(__fastcall*)(std::uint32_t, std::uint32_t, msvc6::String);
        return reinterpret_cast<Fn>(fn)(SceneAt(kShortcut), 0, host);
    }
    case Args::MatchSession: {
        // The description is the one looked for in about half the cases.
        if ((g_args[2] & 1) != 0) {
            std::memcpy(ScenePtr(kDesc) + 8, ScenePtr(kSession) + offsetof(CGameNetSession, findInstance), 16);
        }
        using Fn = std::uint32_t(__stdcall*)(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t);
        return reinterpret_cast<Fn>(fn)(SceneAt(kDesc), SceneAt(kSize), (g_args[0] & 3) == 0 ? 1 : g_args[1] % 3,
                                        SceneAt(kSession));
    }
    case Args::CollectSession: {
        using Fn = std::uint32_t(__stdcall*)(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t);
        return reinterpret_cast<Fn>(fn)(SceneAt(kDesc), SceneAt(kSize), (g_args[0] & 7) == 0 ? 1 : g_args[1] % 3,
                                        SceneAt(kSessions));
    }
    case Args::EnumSessions: {
        using Fn = std::uint32_t(__fastcall*)(std::uint32_t, std::uint32_t, std::uint32_t, framework::SessionDescription,
                                              std::uint32_t);
        framework::SessionDescription desc;
        std::memcpy(&desc, ScenePtr(kDesc), sizeof(desc));
        return reinterpret_cast<Fn>(fn)(at, 0, SceneAt(kOut), desc, g_args[1]);
    }
    case Args::GetPlayers: {
        // The index holds players only (their compare reads them).
        for (std::uint32_t i = 0; i < kMaxIndex; ++i) {
            if (Get32(kIndexData + 8 * i + 4) == 0) {
                Put32(kIndexData + 8 * i + 4, SceneAt(kPlayer));
            }
        }
        if (Get32(kSession + 0x10 + 8) == 0) {
            Put32(kSession + 0x10 + 0x14, 0);  // no block: an empty index
        }
        // The players' names are valid strings (their operator< compares them).
        test::scene::PutRandomString(test::scene::Current().rng, kPlayer + 0x0c, kNameBuffers);
        test::scene::PutRandomString(test::scene::Current().rng, kPlayer + 0x1c, kNameBuffers + 0x40);
        test::scene::PutRandomString(test::scene::Current().rng, kPlayer2 + 0x0c, kNameBuffers + 0x80);
        test::scene::PutRandomString(test::scene::Current().rng, kPlayer2 + 0x1c, kNameBuffers + 0xc0);
        return reinterpret_cast<Fn2>(fn)(at, 0, SceneAt(kOut), (g_args[0] & 1) == 0 ? 0 : SceneAt(kDesc));
    }
    case Args::Receive:
        return reinterpret_cast<Fn3>(fn)(at, 0, g_args[0], SceneAt(kSize),
                                         (g_args[1] & 3) == 0 ? 0 : SceneAt(kFrom));
    }
    return 0;
}

struct Op {
    const char* name;
    std::uintptr_t address;  // the hooked function (not stubbed in its own cases)
    std::uintptr_t original;
    std::uintptr_t ours;
    std::uint32_t eaxMask;
    Self self;
    Args args;
};

// Whether `callee` is the constructor or destructor of the tested function's
// base class: it runs then (ours is part of the C++ constructor or
// destructor, not a call a stub could take).
bool IsBasePart(std::uintptr_t tested, std::uintptr_t callee) {
    switch (tested) {
    case kGameRemoteConstruct:
        return callee == kRemotePlayerConstruct;
    case kGameRemoteDestroy:
        return callee == kPlayerDestroy;
    case kGameLocalConstruct:
        return callee == kLocalConstruct;
    case kGameLocalDestroy:
        return callee == kLocalDestroy || callee == kPlayerDestroy;
    case kGameNetSessionConstruct:
        return callee == kDirectPlayConstruct;
    case kGameNetSessionDestroy:
        return callee == kDirectPlayDestroy;
    case kTcpShortcutConstruct:
        return callee == kShortcutConstructEmpty || callee == kShortcutDestroy;
    default:
        return false;
    }
}

// The callees, stubbed except the one under test and its base class's parts.
void InstallStubs(test::CalleeStubs& stubs, std::uintptr_t tested) {
    g_threw = false;
    const auto install = [&](auto tag, test::StubEffect effect) {
        constexpr std::uintptr_t address = decltype(tag)::address;
        if (address != tested && !IsBasePart(tested, address)) {
            stubs.Install<decltype(tag)::args, address>(std::move(effect));
        }
    };
#define S3RE_STUB(n, a, effect) install(StubTag<n, a>{}, effect)
    S3RE_STUB(0, kDirectPlayConstruct, Returns);
    S3RE_STUB(0, kDirectPlayDestroy, Returns);
    S3RE_STUB(0, kShortcutConstructEmpty, Returns);
    S3RE_STUB(0, kShortcutDestroy, Returns);
    S3RE_STUB(1, kShortcutAssign, MayThrow);
    S3RE_STUB(0, kShortcutVectorDestroy, Returns);
    S3RE_STUB(0, kIndexVectorDestroy, Returns);
    S3RE_STUB(1, kShortcutBareResize, Returns);
    S3RE_STUB(0, kSessionClose, MayThrow);
    S3RE_STUB(0, kDPClose, MayThrow);
    S3RE_STUB(0, kReleasePlay, Returns);
    S3RE_STUB(0, kDPConnect, MayThrow);
    S3RE_STUB(2, kDPInitializeConnection, MayThrow);
    S3RE_STUB(1, kDPLConnectApplication, MayThrow);
    S3RE_STUB(2, kRemotePlayerConstruct, MayThrow);
    S3RE_STUB(1, kPlayerSetDirectPlay, Returns);
    if (tested == kGameLocalConstruct) {  // called by CLocalPlayer's constructor
        S3RE_STUB(0, kEventConstruct, Returns);
        S3RE_STUB(4, kEventCreate, MayThrow);
    }
    if (tested == kGameRemoteDestroy || tested == kGameLocalDestroy) {
        S3RE_STUB(0, kPlayerClear, MayThrowFirst);  // called by ~CPlayer
    } else {
        S3RE_STUB(0, kPlayerClear, MayThrow);
    }
    S3RE_STUB(3, kPlayerGetPlayerData, MayThrow);
    S3RE_STUB(0, kPlayerDestroy, Returns);
    S3RE_STUB(0, kLocalConstruct, Returns);
    S3RE_STUB(0, kLocalDestroy, Returns);
    S3RE_STUB(4, kLocalCreate, CreateEffect);
    if (tested == kGameLocalDestroy) {
        S3RE_STUB(0, kLocalClear, MayThrowFirst);  // called by ~CLocalPlayer
    } else {
        S3RE_STUB(0, kLocalClear, MayThrow);
    }
    S3RE_STUB(3, kLocalReceive, ReceiveEffect);
    S3RE_STUB(4, kLocalSend, MayThrow);
    S3RE_STUB(0, kLocalGetMessageCount, MayThrow);
    S3RE_STUB(0, kRemoteDestroyPlayer, MayThrow);
    S3RE_STUB(0, kGameLocalClear, MayThrow);
    S3RE_STUB(0, kGameLocalDestroy, Returns);
    S3RE_STUB(0, kGameRemoteClear, MayThrow);
    S3RE_STUB(0, kGameRemoteDestroy, Returns);
    S3RE_STUB(1, kSessionGetPlayer, Returns);
    S3RE_STUB(2, kSessionSystemMessage, Returns);
    S3RE_STUB(0, 0x005bb520, Returns);  // ~CGameNetSession (for the scalar deleting destructor)
    S3RE_STUB(1, kThrowAssertmentFailed, Returns);
    S3RE_STUB(0, kIndexDeletePlayer, Returns);
    S3RE_STUB(1, kSessionConnect, ConnectEffect);
    S3RE_STUB(0, kDPLConnect, MayThrow);
    S3RE_STUB(3, kDPLGetConnectionSettings, SettingsEffect);
    S3RE_STUB(2, kDPGetSessionDesc, MayThrow);
    S3RE_STUB(1, kSessionDescConstruct, DescConstructEffect);
    S3RE_STUB(4, kDPLCreateCompoundAddress, CompoundAddressEffect);
    if (tested == kGameNetSessionDestroy) {
        S3RE_STUB(0, kDPLDisconnect, MayThrowFirst);  // called by ~CDirectPlay
    } else {
        S3RE_STUB(0, kDPLDisconnect, MayThrow);
    }
    S3RE_STUB(5, kShortcutConstruct, MayThrow);
    S3RE_STUB(1, kShortcutCopyConstruct, MayThrow);
    S3RE_STUB(1, kPlayerListResize, Returns);
    S3RE_STUB(4, kDPEnumConnections, EnumConnectionsEffect);
#undef S3RE_STUB
}

const Op* Ops(std::size_t* count, bool wrong);

// EnumSessions' result: the allocator bytes of its elements' names (the
// low byte of the temporary's stack address, see the known difference)
// cleared in the heap copy.
void MaskSessionAllocators(test::scene::Result& result) {
    std::uint32_t data = 0;
    std::uint32_t capacity = 0;
    std::memcpy(&data, result.scene.data() + kOut + 8, 4);
    std::memcpy(&capacity, result.scene.data() + kOut + 0x0c, 4);
    const std::uint32_t heap = test::scene::Address(test::scene::Current().heap);
    for (std::uint32_t i = 0; i < capacity && i < 64; ++i) {
        const std::uint32_t at = data - heap + i * kRunningSessionBytes + kRunningSessionName;
        if (data >= heap && at < result.heap.size()) {
            result.heap[at] = 0;
        }
    }
}

// GetPlayers' callback (CollectPlayer 0x5bc770) as seen from GetPlayers:
// the list gets players.
void CollectPlayers(VectorBase* list) {
    if (list == nullptr || list->data == 0 || Chance(1, 5)) {
        return;
    }
    const std::uint32_t count = Rand() % (list->capacity + 1);
    auto* const entries = static_cast<std::uint32_t*>(list->data);
    for (std::uint32_t i = 0; i < count; ++i) {
        entries[i] = Chance(1, 2) ? SceneAt(kPlayer) : SceneAt(kPlayer2);
    }
    list->filled = static_cast<std::int32_t>(count);
    list->length = count;
}

// EnumSessions' callback (0x5bc310) as seen from EnumSessions: the
// temporary gets up to its capacity of sessions (random descriptions,
// empty names), sometimes another grow.
void CollectSessions(VectorBase* temp) {
    if (temp->data == 0 || Chance(1, 5)) {
        return;
    }
    const std::uint32_t count = Rand() % (temp->capacity + 1);
    auto* const bytes = static_cast<std::uint8_t*>(temp->data);
    for (std::uint32_t i = 0; i < count; ++i) {
        std::uint8_t* const element = bytes + i * kRunningSessionBytes;
        for (std::uint32_t b = 0; b < kRunningSessionName; ++b) {
            element[b] = static_cast<std::uint8_t>(Rand());
        }
        std::memset(element + kRunningSessionName, 0, kRunningSessionBytes - kRunningSessionName);
    }
    temp->filled = static_cast<std::int32_t>(count);
    temp->length = count;
    if (Chance(1, 4)) {
        temp->grow = Rand() % 8;
    }
}

int Compare(test::Context& ctx, bool wrong, int cases) {
    std::size_t count = 0;
    const Op* ops = Ops(&count, wrong);
    test::scene::State& state = test::scene::Current();
    state.thisResult = VirtualResult;
    test::scene::ThisSlot(0x00, 1);
    test::scene::ThisSlot(0x04, 1);
    test::scene::ThisSlot(0x08, 2);
    for (std::uint32_t slot = 0x0c; slot <= 0x2c; slot += 4) {  // noqa-style: offsets
        test::scene::ThisSlot(slot, 1);  // the session's message handlers
    }
    test::scene::ThisSlot(kIndexFind, 3);
    test::scene::ThisSlot(kIndexLengthChanged, 1);
    test::scene::ThisSlot(kListFind, 3);
    // IDirectPlay4A methods (byte offsets into its vtable).
    constexpr std::uint32_t kPlayClose = 0x10;
    constexpr std::uint32_t kPlayEnumPlayers = 0x30;
    constexpr std::uint32_t kPlayEnumSessions = 0x34;
    constexpr std::uint32_t kPlayOpen = 0x60;
    test::scene::ComSlot(kPlayClose, 0);
    test::scene::ComSlot(kPlayOpen, 2);
    test::scene::ComSlot(kPlayEnumPlayers, 4);
    test::scene::ComSlot(kPlayEnumSessions, 5);
    state.comEffect = [](int slot, std::uint32_t* args) {
        if (slot == static_cast<int>(kPlayEnumPlayers) && args[1] == kCollectPlayerCallback) {
            CollectPlayers(AsSession(reinterpret_cast<void*>(static_cast<std::uintptr_t>(args[2])))->playerList);
            return;
        }
        if (slot == static_cast<int>(kPlayEnumSessions) && args[2] == kCollectSessionCallback) {
            CollectSessions(reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(args[3])));
            return;
        }
        if (slot == static_cast<int>(kPlayEnumSessions) && Chance(1, 3)) {
            ScenePtr(kSession)[offsetof(CGameNetSession, found)] = static_cast<std::uint8_t>(Chance(1, 2) ? 1 : Rand());
        }
    };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int i = 0; i < cases && failures < 12; ++i) {
        test::Rng& rng = ctx.rng();
        const Op& op = ops[rng.Below(static_cast<std::uint32_t>(count))];
        rng.Fill(state.scene, test::scene::kSceneBytes);
        Setup(rng);
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        if (rng.Chance(1, 4)) {
            options.failAllocation = static_cast<int>(rng.Below(3));
            if (op.args == Args::TcpShortcut) {
                // Only the connection buffer (allocation 0, the "lpConnection"
                // out-of-memory throw). The later ones are the names' string
                // buffers: _Copy (0x402270) then writes through the null block
                // and leaves the bogus pointer 1 in the string, whose unwind
                // frees it again: a fault during the unwinding (the process dies).
                options.failAllocation = 0;
            }
        }
        const auto run = [&](std::uintptr_t fn) {
            test::CalleeStubs stubs;
            InstallStubs(stubs, op.address);
            const auto fakeTime = &FakeTimeGetTime;
            const auto fakeSleep = &FakeSleep;
            test::PatchBytes(g_importTimeGetTime.address(), &fakeTime, 4);
            test::PatchBytes(g_importSleep.address(), &fakeSleep, 4);
            g_now = g_args[3];
            test::scene::Result result = test::scene::Run(
                initial.data(), options, [&] { return Invoke(fn, op.self, op.args); }, &stubs);
            test::UnpatchBytes(g_importSleep.address());
            test::UnpatchBytes(g_importTimeGetTime.address());
            if (op.args == Args::EnumSessions) {
                MaskSessionAllocators(result);
            }
            return result;
        };
        const test::scene::Result a = run(op.original);
        const test::scene::Result b = run(op.ours);
        if (!test::scene::Same(ctx, a, b, op.eaxMask, op.name, i)) {
            ++failures;
        }
    }
    state.thisResult = nullptr;
    state.comEffect = nullptr;
    return failures;
}

// Wrong versions: Close always resets filled; Receive turns any AL into 1.
std::uint32_t __fastcall WrongClose(framework::CGameNetSession* self, void* edx) {
    const std::uint32_t eax = DirectX_CGameNetSession_Close(self, edx);
    AsSession(self)->playerIndex.filled = 0;
    return eax;
}

std::uint8_t __fastcall WrongReceive(framework::CGameNetSession* self, void* edx, void* data, std::uint32_t* size,
                                     framework::CPlayer** from) {
    return DirectX_CGameLocalPlayer_Receive(reinterpret_cast<s3re::game::framework::CPlayer*>(self), edx, data, size, from) != 0 ? 1 : 0;
}

void __fastcall WrongSystemMessage(framework::CGameNetSession* self, void* edx, const std::uint32_t* message, std::uint32_t size) {
    if (message[0] == kDPSysSetPlayerOrGroupData) {
        self->OnSetPlayerData(message);  // ignores the player type
        return;
    }
    DirectX_CGameNetSession_OnSystemMessage(self, edx, message, size);
}

// EnumSessions dropping the last session found.
VectorBase* __fastcall WrongEnumSessions(framework::CGameNetSession* self, void* edx, VectorBase* result, framework::SessionDescription desc,
                                         std::uint32_t flags) {
    VectorBase* const out = DirectX_CDirectPlay_EnumSessions(reinterpret_cast<framework::CDirectPlay*>(self), edx, result, desc, flags);
    if (out->length != 0) {
        --out->length;
    }
    return out;
}

// GetPlayers forgetting to clear the list pointer.
VectorBase* __fastcall WrongGetPlayers(framework::CGameNetSession* self, void* edx, VectorBase* result,
                                       framework::CRunningSession* runningSession) {
    VectorBase* const out = DirectX_CDirectPlay_GetPlayers(reinterpret_cast<framework::CDirectPlay*>(self), edx, result, runningSession);
    if (runningSession != nullptr) {
        AsSession(self)->playerList = out;
    }
    return out;
}

template <typename Fn>
std::uintptr_t Addr(Fn fn) {
    return reinterpret_cast<std::uintptr_t>(fn);
}

#define S3RE_OP(name, address, function, mask, self, args)                                                   \
    Op {                                                                                                       \
        name, address, Addr(Original_##function), Addr(&function), mask, Self::self, Args::args               \
    }

const Op* Ops(std::size_t* count, bool wrong) {
    static std::vector<Op> ops;
    static std::vector<Op> wrongOps;
    if (ops.empty()) {
        ops = {
            S3RE_OP("SessionConstruct", 0x005bb410, DirectX_CGameNetSession_Construct, ~0u, Session, Value),
            S3RE_OP("SessionScalarDtor", 0x005bb500, DirectX_CGameNetSession_ScalarDeletingDestructor, ~0u, Session,
                    Value),
            S3RE_OP("SessionDestroy", 0x005bb520, DirectX_CGameNetSession_Destroy, 0, Session, None),
            S3RE_OP("SessionClose", 0x005bb790, DirectX_CGameNetSession_Close, ~0u, Session, None),
            S3RE_OP("SessionConnect", 0x005bb810, DirectX_CGameNetSession_Connect, ~0u, Session, Shortcut),
            S3RE_OP("SessionOpen", 0x005bb840, DirectX_CGameNetSession_Open, ~0u, Session, Two),
            S3RE_OP("SessionOpenFromLobby", 0x005bb910, DirectX_CGameNetSession_OpenFromLobby, ~0u, Session, Value),
            S3RE_OP("SessionReportError", 0x005bd060, DirectX_CGameNetSession_ReportError, 0, Session, Value),
            S3RE_OP("SessionCreateRemote", 0x005bc8e0, DirectX_CGameNetSession_CreateRemotePlayer, ~0u, Session,
                    Two),
            S3RE_OP("SessionOnCreatePlayer", 0x005bc950, DirectX_CGameNetSession_OnCreatePlayer, ~0u, Session,
                    Message),
            S3RE_OP("SessionSlot7", 0x005bcd80, DirectX_CGameNetSession_OnSessionLost, 0, Session, Value),
            S3RE_OP("SessionSlot11", 0x005bcda0, DirectX_CGameNetSession_OnHost, 0, Session, Value),
            S3RE_OP("SessionGetPlayer", 0x005bd080, DirectX_CGameNetSession_GetPlayer, ~0u, Session, Small),
            S3RE_OP("ResizeIndex", 0x005bdcb0, DirectX_CGameNetSession_ResizeIndex, ~0u, Index, Small),
            S3RE_OP("IndexConstruct", 0x005bd220, DirectX_CPlayerIndex_Construct, ~0u, Entry, PlayerOrNull),
            S3RE_OP("IndexDeletePlayer", 0x005bd240, DirectX_CPlayerIndex_DeletePlayer, 0, Entry, None),
            S3RE_OP("IndexLess", 0x005bd260, DirectX_CPlayerIndex_Less, ~0u, Entry, Entry),
            S3RE_OP("LocalConstruct", 0x005bd270, DirectX_CGameLocalPlayer_Construct, ~0u, Player, None),
            S3RE_OP("LocalScalarDtor", 0x005bd2a0, DirectX_CGameLocalPlayer_ScalarDeletingDestructor, ~0u, Player,
                    Value),
            S3RE_OP("LocalDestroy", 0x005bd2c0, DirectX_CGameLocalPlayer_Destroy, 0, Player, LocalPlayer),
            S3RE_OP("LocalClear", 0x005bd330, DirectX_CGameLocalPlayer_Clear, ~0u, Player, None),
            S3RE_OP("LocalGetPlayerData", 0x005bd7f0, DirectX_CGameLocalPlayer_GetPlayerData, ~0u, Player, Data),
            S3RE_OP("LocalSend", 0x005bd5b0, DirectX_CGameLocalPlayer_Send, ~0u, Player, Send),
            S3RE_OP("LocalGetMessageCount", 0x005bd890, DirectX_CGameLocalPlayer_GetMessageCount, ~0u, Player, None),
            S3RE_OP("LocalCreate", 0x005bd680, DirectX_CGameLocalPlayer_Create, ~0u, Player, Send),
            S3RE_OP("LocalReceive", 0x005bd490, DirectX_CGameLocalPlayer_Receive, 0xFF, Player, Receive),
            S3RE_OP("RemoteScalarDtor", 0x005bd940, DirectX_CGameRemotePlayer_ScalarDeletingDestructor, ~0u, Player,
                    Value),
            S3RE_OP("RemoteConstruct", 0x005bd960, DirectX_CGameRemotePlayer_Construct, ~0u, Player,
                    RemotePlayer),
            S3RE_OP("RemoteDestroy", 0x005bd980, DirectX_CGameRemotePlayer_Destroy, 0, Player, NamedPlayer),
            S3RE_OP("RemoteClear", 0x005bd9f0, DirectX_CGameRemotePlayer_Clear, ~0u, Player, None),
            S3RE_OP("RemoteGetPlayerData", 0x005bdb10, DirectX_CGameRemotePlayer_GetPlayerData, ~0u, Player, Data),
            S3RE_OP("RemoteDestroyPlayer", 0x005bda80, DirectX_CGameRemotePlayer_DestroyPlayer, ~0u, Player, None),
            S3RE_OP("SessionDPClose", 0x005bb950, DirectX_CGameNetSession_DPClose, 0, Session, None),
            S3RE_OP("SessionStartup", 0x005bb630, DirectX_CGameNetSession_Startup, 0xFF, Session, None),
            S3RE_OP("SessionGetSessionDesc", 0x005bbd10, DirectX_CGameNetSession_GetSessionDesc, ~0u, Session, Out),
            S3RE_OP("SessionFindSession", 0x005bbed0, DirectX_CGameNetSession_FindSession, 0xFF, Session, Find),
            S3RE_OP("SessionOnSystemMessage", 0x005bcdc0, DirectX_CGameNetSession_OnSystemMessage, 0, Session,
                    System),
            S3RE_OP("SessionCollectConnection", 0x005bc1a0, DirectX_CGameNetSession_CollectConnection, ~0u, Session,
                    EnumConnection),
            S3RE_OP("SessionGetConnections", 0x005bbb00, DirectX_CGameNetSession_GetConnections, ~0u, Session, None),
            S3RE_OP("SessionCollectPlayer", 0x005bc770, DirectX_CGameNetSession_CollectPlayer, ~0u, Session,
                    EnumPlayer),
            S3RE_OP("DirectPlayEnumSessions", 0x005bbd60, DirectX_CDirectPlay_EnumSessions, ~0u, Session,
                    EnumSessions),
            S3RE_OP("DirectPlayGetPlayers", 0x005bbfe0, DirectX_CDirectPlay_GetPlayers, ~0u, Session, GetPlayers),
            S3RE_OP("TcpShortcutConstruct", 0x005bacb0, DirectX_CTCPConnectionShortcut_Construct, ~0u, Session,
                    TcpShortcut),
            S3RE_OP("DirectPlayCollectSession", 0x005bc310, DirectX_CDirectPlay_CollectSession, ~0u, Session,
                    CollectSession),
            S3RE_OP("SessionOnDestroyPlayer", 0x005bcad0, DirectX_CGameNetSession_OnDestroyPlayer, ~0u, Session,
                    Message),
            S3RE_OP("SessionIndexSessionPlayer", 0x005bc5f0, DirectX_CGameNetSession_IndexSessionPlayer, ~0u,
                    Session, EnumPlayer),
            S3RE_OP("SessionMatchSession", 0x005bc580, DirectX_CGameNetSession_MatchSession, ~0u, Session,
                    MatchSession),
        };
        const auto named = [](const char* name) {
            for (const Op& op : ops) {
                if (std::strcmp(op.name, name) == 0) {
                    return op;
                }
            }
            return ops[0];
        };
        wrongOps = {ops[3], ops[25], ops[36], named("DirectPlayEnumSessions"), named("DirectPlayGetPlayers")};
        wrongOps[4].ours = Addr(&WrongGetPlayers);
        wrongOps[3].ours = Addr(&WrongEnumSessions);
        wrongOps[0].ours = Addr(&WrongClose);
        wrongOps[1].ours = Addr(&WrongReceive);
        wrongOps[2].ours = Addr(&WrongSystemMessage);
    }
    const std::vector<Op>& chosen = wrong ? wrongOps : ops;
    *count = chosen.size();
    return chosen.data();
}

#undef S3RE_OP

}  // namespace

S3RE_TEST(DirectXGameNetSession_MatchOriginal) {
    Compare(ctx, false, 12000);
}

S3RE_TEST(DirectXGameNetSession_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, true, 600) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
