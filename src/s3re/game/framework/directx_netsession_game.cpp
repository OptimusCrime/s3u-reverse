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
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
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

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall ElementVectorDestructor_4627b0(VectorBase* self, void*);  // ../watcom/element_vectors.cpp
std::uint32_t __fastcall VectorDestructor_5bdbd0(VectorBase* self, void*);         // ../watcom/bare_vectors.cpp
std::uint32_t __fastcall ConnectionShortcutVector_BareResize(VectorBase* self, void*,
                                                             std::uint32_t n);     // ../watcom/vector_copies.cpp
std::uint32_t __fastcall ElementVectorDestructor_5bde60(VectorBase* self, void*);  // ../watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_4629a0(VectorBase* self, void*);  // ../watcom/element_vectors.cpp
std::uint32_t __fastcall RunningSessionVector_CopyPart(VectorBase* self, void*,
                                                       const VectorBase* from);  // ../watcom/running_session_vector.cpp
VectorBase* __fastcall BareVectorConstructor_499690(VectorBase* self, void*,
                                                    std::uint32_t capacity);  // ../watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_5bdf70(VectorBase* self, void*);    // ../watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_462b00(VectorBase* self, void*);    // ../watcom/bare_vectors.cpp
std::uint32_t __fastcall Record8Vector_FixIndex(VectorBase* self, void*,
                                                std::uint32_t index);  // ../watcom/record8_vector.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index,
                                            std::uint32_t value);  // ../watcom/vector_insert.cpp
void __fastcall VectorBaseCopy_4732f0(VectorBase* self, void*,
                                      const VectorBase* from);  // ../watcom/skiplist_nodes2.cpp
VectorBase* __fastcall VectorConstructor_462c70(VectorBase* self, void*, std::uint32_t capacity,
                                                std::uint32_t grow);  // ../watcom/bare_vectors.cpp
VectorBase* __fastcall VectorConstructor_468330(VectorBase* self, void*, std::uint32_t capacity,
                                                std::uint32_t grow);  // ../watcom/bare_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::msvc6 {
void __cdecl JmpThunk_5bd9e0();                                             // ../msvc6/thunks_adjustor.cpp (naked)
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // ../msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace framework {
struct DirectPlayName;  // framework/directx_play_players.cpp
}  // namespace framework

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall GetMemberDword18(void* self, void* /*edx*/);            // framework/win32_exception_copies.cpp
void* __fastcall DirectX_CDirectPlay_Construct(void* self, void* /*edx*/);       // framework/directx_play.cpp
void* __fastcall DirectX_CConnectionShortcut_ConstructEmpty(void* self, void*);  // framework/directx_netsession.cpp
std::uint32_t __fastcall DirectX_CConnectionShortcut_Destroy(void* self, void*);  // framework/directx_netsession.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_Destroy(void* self, void* /*edx*/);  // framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CGameNetSession_Close(framework::CGameNetSession* self, void*);  // framework/directx_netsession_game.cpp
void __fastcall DirectX_CGameNetSession_DPClose(framework::CGameNetSession* self, void*);         // framework/directx_netsession_game.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPConnect(framework::CDirectPlay* self, void* /*edx*/);  // framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPInitializeConnection(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a,
                                                                    std::uint32_t b);  // framework/directx_play.cpp
void* __fastcall DirectX_CConnectionShortcut_Assign(
    framework::CConnectionShortcut* self, void*, const framework::CConnectionShortcut* other);  // framework/directx_netsession.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPLConnectApplication(framework::CDirectPlay* self, void* /*edx*/,
                                                                   std::uint32_t flags);  // framework/directx_play.cpp
void* __fastcall DirectX_CRemotePlayer_Construct(
    void* self, void*, std::uint32_t id, const framework::DirectPlayName* name);  // framework/directx_play_players.cpp
std::uint32_t __fastcall DirectX_CPlayer_SetDirectPlay(framework::CPlayer* self, void* /*edx*/,
                                                       std::uint32_t directPlay);  // framework/directx_play.cpp
void* __fastcall DirectX_CLocalPlayer_Construct(void* self, void*);                // framework/directx_play_players.cpp
std::uint32_t __fastcall DirectX_CGameLocalPlayer_Destroy(void* self, void*);  // framework/directx_netsession_game.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_Destroy(void* self, void*);      // framework/directx_play_players.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_Clear(void* self, void*);
std::uint32_t __fastcall DirectX_CGameLocalPlayer_Clear(void* self, void*);  // framework/directx_netsession_game.cpp
std::uint32_t __fastcall DirectX_CGameRemotePlayer_Clear(
    void* self, void*);  // framework/directx_netsession_game.cpp        // framework/directx_play_players.cpp
std::uint32_t __fastcall DirectX_CPlayer_GetPlayerData(framework::CPlayer* self, void* /*edx*/, std::uint32_t data,
                                                       std::uint32_t size,
                                                       std::uint32_t flags);  // framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_Send(void* self, void*, const framework::CPlayer* to, std::uint32_t flags,
                                                   std::uint32_t data,
                                                   std::uint32_t size);            // framework/directx_play_players.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_GetMessageCount(void* self, void*);  // framework/directx_play_players.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_Create(void* self, void*, const framework::DirectPlayName* name,
                                                     std::uint32_t data, std::uint32_t size,
                                                     std::uint32_t flags);  // framework/directx_play_players.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_Receive(void* self, void*, std::uint32_t data, std::uint32_t size,
                                                      std::uint32_t from);  // framework/directx_play_players.cpp
void __fastcall DirectX_CGameNetSession_OnSystemMessage(framework::CGameNetSession* self, void*, const std::uint32_t* message,
                                                        std::uint32_t);         // framework/directx_netsession_game.cpp
std::uint32_t __fastcall DirectX_CGameRemotePlayer_Destroy(void* self, void*);  // framework/directx_netsession_game.cpp
std::uint32_t __fastcall DirectX_CPlayer_Destroy(void* self, void* /*edx*/);    // framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CPlayer_Clear(framework::CPlayer* self, void* /*edx*/);      // framework/framework_helpers.cpp
std::uint32_t __fastcall DirectX_CRemotePlayer_DestroyPlayer(void* self, void*);  // framework/directx_play_players.cpp
void* __fastcall DirectX_CDirectPlayException_Construct(void* self, void* /*edx*/, std::int32_t hr, const char* where,
                                                        std::uint32_t mostDerived);  // framework/directx_input.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPLGetConnectionSettings(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a,
                                                                      std::uint32_t b,
                                                                      std::uint32_t c);  // framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPLConnect(framework::CDirectPlay* self, void* /*edx*/);      // framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPGetSessionDesc(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a,
                                                              std::uint32_t b);  // framework/directx_play.cpp
void* __fastcall SessionDesc_Construct_5bb0b0(void* self, void* /*edx*/,
                                              const void* desc);                // framework/string_members.cpp
const void* __fastcall DirectX_CRunningSession_GetInstance(void* self, void*);  // framework/directx_netsession.cpp
std::uint32_t __fastcall RunningSessionVector_Resize(std::uintptr_t self, void*, std::uint32_t n);  // net/net_small.cpp
std::uint32_t __fastcall RunningSession_Copy(std::uintptr_t self, void*,
                                             std::uint32_t other);                     // net/menu_net_thread.cpp
void* __fastcall SessionDesc_Assign_5be000(void* self, void* /*edx*/, const void* x);  // framework/string_members.cpp
void __fastcall DestroyStringMember50_45f060(void* self, void* /*edx*/);               // framework/string_members.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPLCreateCompoundAddress(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a,
                                                                      std::uint32_t b, std::uint32_t c,
                                                                      std::uint32_t d);  // framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPLDisconnect(framework::CDirectPlay* self, void* /*edx*/);   // framework/directx_play.cpp
void* __fastcall DirectX_CConnectionShortcut_CopyConstruct(
    void* self, void*, const framework::CConnectionShortcut* other);  // framework/directx_netsession.cpp
void NoOp();                                                          // ai/ai_constant_slots.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPEnumConnections(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a,
                                                               std::uint32_t b, std::uint32_t c,
                                                               std::uint32_t d);      // framework/directx_play.cpp
std::uint32_t __stdcall DirectX_ThrowIfDPFailed(std::int32_t hr, const char* where);  // graphics/directx_surface.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // framework/win32_errors.cpp
void* __fastcall DirectX_CPlayer_Construct(void* self, void* /*edx*/, std::uint32_t id, msvc6::String name0c,
                                           msvc6::String name1c);  // framework/directx_play.cpp

namespace {

using framework::CConnectionShortcut;
using framework::CGameNetSession;
using framework::CPlayer;
using watcom::VectorBase;

#pragma pack(push, 1)
// CGameNetSession::CPlayerIndex (8 bytes).
struct PlayerIndex {
    std::uint32_t id;    // +0 the DirectPlay id (the sort key)
    CPlayer* player;     // +4 owned: deleted by DeletePlayer
};
static_assert(sizeof(PlayerIndex) == 8);
#pragma pack(pop)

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
constexpr std::uintptr_t kPlayerDestroyThunk = 0x005bd9e0;     // jmp ~CPlayer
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
constexpr std::uintptr_t kGameRemoteClear = 0x005bd9f0;
constexpr std::uintptr_t kGameRemoteDestroy = 0x005bd980;
constexpr std::uintptr_t kSessionGetPlayer = 0x005bd080;
constexpr std::uintptr_t kSessionSystemMessage = 0x005bcdc0;
S3RE_CODE_CONSTANT std::uintptr_t kResizeIndex = S3RE_CODE(0x005bdcb0, DirectX_CGameNetSession_ResizeIndex);
constexpr std::uintptr_t kIndexDeletePlayer = 0x005bd240;
S3RE_CODE_CONSTANT std::uintptr_t kShortcutConstruct = S3RE_CODE(0x005ba380, DirectX_CConnectionShortcut_Construct);      // CConnectionShortcut(provider, data, size, name, flags)
constexpr std::uintptr_t kShortcutCopyConstruct = 0x005ba5f0;
S3RE_CODE_CONSTANT std::uintptr_t kPlayerListResize = S3RE_CODE(0x00429a00, PtrVector_Resize);       // WCBareVectorBase<CPlayer*>::resize
constexpr std::uintptr_t kDPEnumConnections = 0x005c0890;      // (application GUID*, callback, context, flags)
constexpr std::uintptr_t kDirectPlayExceptionConstruct = 0x005bfdb0;  // CDirectPlayException(hr, where, 1)
constexpr std::uintptr_t kCxxThrowException = 0x0061f027;             // _CxxThrowException (stdcall)
constexpr std::uint32_t kDirectPlayExceptionBytes = 0x20;
constexpr std::uintptr_t kSessionConnect = 0x005bb810;
constexpr std::uintptr_t kDPLConnect = 0x005c0830;
constexpr std::uintptr_t kDPLGetConnectionSettings = 0x005c0a90;
constexpr std::uintptr_t kDPGetSessionDesc = 0x005c0900;
constexpr std::uintptr_t kSessionDescConstruct = 0x005bb0b0;
constexpr std::uintptr_t kExceptionCode = 0x00613900;          // GetMemberDword18: the exception's code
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
constexpr std::uintptr_t kPlayerVectorInsertAt = 0x00428d10;
constexpr std::uintptr_t kIndexFixIndex = 0x004729a0;          // the index's checked operator[]
constexpr std::uintptr_t kRunningSessionGetInstance = 0x005bb200;
S3RE_CODE_CONSTANT std::uint32_t kCollectPlayerCallback = S3RE_CODE(0x005bc770, DirectX_CGameNetSession_CollectPlayer);
constexpr std::uint32_t kEnumPlayersSession = 0x80;            // DPENUMPLAYERS_SESSION
constexpr std::uint32_t kPlayerVectorCapacity = 10;
constexpr std::uint32_t kPlayerVectorGrow = 5;
constexpr std::uint32_t kPlayerVectorExceptions = 0x6e;
// CGameNetSession::OnDestroyPlayer 0x5bcad0 (r18-part5)
constexpr std::uintptr_t kStringTidy = 0x00402170;          // std::string::_Tidy(bool)
constexpr std::uintptr_t kStringAssignChars = 0x004021c0;   // assign(const char*, n)
constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;  // assign(const string&, pos, n)
constexpr std::uintptr_t kStringFromText = 0x00401a10;      // string(const char*, n)
constexpr std::uintptr_t kPlayerConstructNamed = 0x005c0bb0;  // CPlayer(id, string, string)
constexpr std::uint32_t kWholeString = 0xFFFFFFFFu;
constexpr std::size_t kPlayerBytes = 0x2c;                  // a CPlayer (a temporary here)
// CollectSession 0x5bc310 (r18-part5)
constexpr std::uintptr_t kSessionCopyConstruct = 0x0045ffd0;  // CRunningSession(const CRunningSession&)
constexpr std::uintptr_t kSessionAssign = 0x005be000;         // CRunningSession::operator=
constexpr std::uintptr_t kSessionDestroy = 0x0045f060;        // ~CRunningSession
constexpr std::uintptr_t kRunningSessionsResize = 0x00463bc0;
constexpr std::uint32_t kEnumSessionsTimedOut = 1;            // DPESC_TIMEDOUT
// CTCPConnectionShortcut(host) 0x5bacb0 (r18-part5)
constexpr std::uintptr_t kShortcutBaseConstruct = 0x005ba300;  // CConnectionShortcut()
constexpr std::uintptr_t kDPLCreateCompoundAddress = 0x005c0a50;
constexpr std::uintptr_t kDPLDisconnect = 0x005c0870;
constexpr std::uintptr_t kStringConcatTextLeft = 0x00408e50;    // operator+(const char*, const string&) (fastcall)
constexpr std::uintptr_t kStringTidyFree = 0x00401d20;
constexpr std::uint32_t kLineTcpConnection = 197;
constexpr std::uint32_t kAddressBufferBytes = 0x400;
constexpr std::uint32_t kGuidBytes = 16;
constexpr std::size_t kLocalDirectPlayBytes = 0x10;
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

// IDirectPlay4A methods (byte offsets into its vtable).
constexpr std::uint32_t kPlayClose = 0x10;
constexpr std::uint32_t kPlayEnumPlayers = 0x30;
constexpr std::uint32_t kPlayEnumSessions = 0x34;
constexpr std::uint32_t kPlayOpen = 0x60;

// Virtual slots (byte offsets).
constexpr std::uint32_t kSlotDelete = 0x00;          // scalar deleting destructor
constexpr std::uint32_t kSlotReportError = 0x04;     // CGameNetSession
constexpr std::uint32_t kSlotCreateRemote = 0x08;    // CGameNetSession
constexpr std::uint32_t kSlotSystemMessage = 0x1c;   // CGameNetSession slot 7 (OnSessionLost)
// The session's handlers of the DPSYS messages (OnSystemMessage).
constexpr std::uint32_t kSlotOnCreatePlayer = 0x0c;
constexpr std::uint32_t kSlotOnDestroyPlayer = 0x10;
constexpr std::uint32_t kSlotOnCreateGroup = 0x14;
constexpr std::uint32_t kSlotOnDestroyGroup = 0x18;
constexpr std::uint32_t kSlotOnSessionLost = 0x1c;
constexpr std::uint32_t kSlotOnSetSessionDesc = 0x20;
constexpr std::uint32_t kSlotOnSetPlayerData = 0x24;
constexpr std::uint32_t kSlotOnSetGroupData = 0x28;
constexpr std::uint32_t kSlotOnHost = 0x2c;
constexpr std::uint32_t kSlotFind = 0x0c;            // the sorted vector's find (key*, mode, int* index)

// Find modes of the sorted vector (the second argument; meaning from use).
constexpr std::uint32_t kFindAny = 0;
constexpr std::uint32_t kFindExact = 1;
constexpr std::uint32_t kFindInsert = 3;

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Arg1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Arg2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using Arg3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);
using Arg4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                          std::uint32_t d);
using FailFn = void(__fastcall*)(const char* text, const char* file, std::uint32_t line);

std::uint32_t Ptr(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

template <typename Target>
std::uint32_t Call(Target fn, const void* self) {
    return reinterpret_cast<ThisFn>(fn)(const_cast<void*>(self), nullptr);
}
template <typename Target>
std::uint32_t Call(Target fn, const void* self, std::uint32_t a) {
    return reinterpret_cast<Arg1Fn>(fn)(const_cast<void*>(self), nullptr, a);
}
template <typename Target>
std::uint32_t Call(Target fn, const void* self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Arg2Fn>(fn)(const_cast<void*>(self), nullptr, a, b);
}
template <typename Target>
std::uint32_t Call(Target fn, const void* self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return reinterpret_cast<Arg3Fn>(fn)(const_cast<void*>(self), nullptr, a, b, c);
}
template <typename Target>
std::uint32_t Call(Target fn, const void* self, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d) {
    return reinterpret_cast<Arg4Fn>(fn)(const_cast<void*>(self), nullptr, a, b, c, d);
}
template <typename Target>
std::uint32_t Call(Target fn, const void* self, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d,
                   std::uint32_t e) {
    using Arg5Fn = std::uint32_t(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t, std::uint32_t,
                                              std::uint32_t, std::uint32_t);
    return reinterpret_cast<Arg5Fn>(fn)(const_cast<void*>(self), nullptr, a, b, c, d, e);
}

// A virtual member through the object's first vtable.
template <typename... Args>
std::uint32_t Virtual(const void* object, std::uint32_t slot, Args... args) {
    const auto vtable = *static_cast<const std::uintptr_t*>(object);
    return Call(*reinterpret_cast<const std::uintptr_t*>(vtable + slot), object, static_cast<std::uint32_t>(args)...);
}

// A COM method of the session's IDirectPlay4A.
template <typename... Args>
std::int32_t PlayCall(const CGameNetSession* session, std::uint32_t slot, Args... args) {
    void* const play = session->play.play;
    using Fn = std::int32_t(__stdcall*)(void*, decltype(static_cast<std::uint32_t>(args))...);
    const auto vtable = *static_cast<const std::uintptr_t*>(play);
    return reinterpret_cast<Fn>(*reinterpret_cast<const std::uintptr_t*>(vtable + slot))(
        play, static_cast<std::uint32_t>(args)...);
}

std::uint32_t ThrowIfFailed(std::int32_t hr, const GameText& where) {
    using Fn = std::uint32_t(__stdcall*)(std::int32_t hr, const char* where);
    return S3RE_CALL_AS(kThrowIfDPFailed, DirectX_ThrowIfDPFailed, Fn)(hr, where.c_str());
}

template <typename... Args>
std::uint32_t DebugLog(const GameText& format, Args... args) {
    using Fn = std::uint32_t(__cdecl*)(const char*, decltype(static_cast<std::uint32_t>(args))...);
    return S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, Fn)(format.c_str(), static_cast<std::uint32_t>(args)...);
}

CGameNetSession* AsSession(void* self) { return static_cast<CGameNetSession*>(self); }
CPlayer* AsPlayer(void* self) { return static_cast<CPlayer*>(self); }
// The session a player belongs to (its CDirectPlay is a CGameNetSession).
CGameNetSession* SessionOf(const CPlayer* player) { return reinterpret_cast<CGameNetSession*>(player->directPlay); }

PlayerIndex* IndexEntries(const VectorBase* index) { return reinterpret_cast<PlayerIndex*>(index->data); }

// The sorted index's find (its vtable slot 3): true when found; the
// position in *at.
bool Find(VectorBase* index, const void* key, std::uint32_t mode, std::int32_t* at) {
    return Virtual(index, kSlotFind, Ptr(key), mode, Ptr(at)) != 0;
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
template <typename T>
std::uint32_t InsertSorted(VectorBase* index, const T& entry, std::uintptr_t resize) {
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
        if (Call(resize, index, capacity) == 0) {
            return 0;
        }
        if (index->length > capacity) {
            index->length = capacity;
        }
    }
    T* const entries = reinterpret_cast<T*>(index->data);
    const auto length = static_cast<std::int32_t>(index->length);
    // The original tests the slot's address for null (as integers here: the
    // compiler may not drop the test).
    const auto slotAddress = [index](std::int32_t n) {
        return index->data + static_cast<std::uint32_t>(n) * static_cast<std::uint32_t>(sizeof(T));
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

std::uint32_t InsertIndex(VectorBase* index, const PlayerIndex& entry) {
    return InsertSorted(index, entry, kResizeIndex);
}

// Removes the entry at `at` (the entries above it moved down).
void RemoveIndexAt(VectorBase* index, std::int32_t at) {
    PlayerIndex* const entries = IndexEntries(index);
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

std::uint32_t CodeOf(void* exception) { return Call(S3RE_CALL(kExceptionCode, GetMemberDword18), exception); }

// The end of every catch: the code reported to the session (its slot 1),
// the exception deleted.
void ReportAndDelete(const CPlayer* player, void* exception) {
    Virtual(player->directPlay, kSlotReportError, CodeOf(exception));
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
template <typename Target>
int UnwindThen(Target unwind, void* self) {
    Call(unwind, self);
    return EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace

// ---------------------------------------------------------------------------
// CGameNetSession
// ---------------------------------------------------------------------------

// Purpose: the game's DirectPlay session object (empty player index and
// connection list, no connection chosen).
void* __fastcall DirectX_CGameNetSession_Construct(void* self, void*, std::uint32_t value) {
    CGameNetSession* const session = AsSession(self);
    Call(S3RE_CALL(kDirectPlayConstruct, DirectX_CDirectPlay_Construct), self);
    watcom::ConstructVector(&session->playerIndex, kIndexCapacity, kListGrow, sizeof(PlayerIndex),
                            vtables::kWCBareVectorBase_NetPlayerIndex, vtables::kNetPlayerIndexVector);
    watcom::ConstructVector(&session->shortcuts, kIndexCapacity, kListGrow, sizeof(CConnectionShortcut),
                            vtables::kWCBareVectorBase_CConnectionShortcut, vtables::kConnectionShortcutVector);
    session->unk48 = value;
    session->open = 0;
    Call(S3RE_CALL(kShortcutConstructEmpty, DirectX_CConnectionShortcut_ConstructEmpty), &session->shortcut);
    session->playerList = nullptr;
    session->play.vtable = vtables::kCGameNetSession;
    return self;
}

namespace {

int UnwindSession(CGameNetSession* session) {
    Call(S3RE_CALL(kShortcutDestroy, DirectX_CConnectionShortcut_Destroy), &session->shortcut);
    Call(S3RE_CALL(kShortcutVectorDestroy, watcom::ElementVectorDestructor_4627b0), &session->shortcuts);
    Call(S3RE_CALL(kIndexVectorDestroy, watcom::VectorDestructor_5bdbd0), &session->playerIndex);
    Call(S3RE_CALL(kDirectPlayDestroy, DirectX_CDirectPlay_Destroy), session);
    return EXCEPTION_CONTINUE_SEARCH;
}

void CloseUnwinding(CGameNetSession* session) {
    __try {
        Call(S3RE_CALL(kSessionClose, DirectX_CGameNetSession_Close), session);
    } __finally {
        if (AbnormalTermination()) {
            UnwindSession(session);
        }
    }
}

}  // namespace

// Purpose: destructor of the session (closes it, frees the lists).
std::uint32_t __fastcall DirectX_CGameNetSession_Destroy(void* self, void*) {
    CGameNetSession* const session = AsSession(self);
    session->play.vtable = vtables::kCGameNetSession;
    CloseUnwinding(session);
    Call(S3RE_CALL(kShortcutDestroy, DirectX_CConnectionShortcut_Destroy), &session->shortcut);
    VectorBase* const shortcuts = &session->shortcuts;
    shortcuts->vtable = vtables::kWCBareVectorBase_CConnectionShortcut;
    if (shortcuts->data != 0) {
        for (std::int32_t i = 0; i < shortcuts->filled; ++i) {
            Virtual(reinterpret_cast<void*>(shortcuts->data + static_cast<std::uint32_t>(i) * sizeof(CConnectionShortcut)),
                    kSlotDelete, 0);
        }
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(shortcuts->data));
    }
    shortcuts->vtable = vtables::kWCExcept;
    VectorBase* const index = &session->playerIndex;
    index->vtable = vtables::kWCBareVectorBase_NetPlayerIndex;
    if (index->data != 0) {
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(index->data));
    }
    index->vtable = vtables::kWCExcept;
    return Call(S3RE_CALL(kDirectPlayDestroy, DirectX_CDirectPlay_Destroy), self);
}

// Purpose: destroys the session object and frees it when asked.
void* __fastcall DirectX_CGameNetSession_ScalarDeletingDestructor(void* self, void*, std::uint32_t flags) {
    Call(S3RE_CALL(0x005bb520, DirectX_CGameNetSession_Destroy), self);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

namespace {

// The index emptied (clear(), inlined): the block freed, filled kept only
// when negative (the library's quirk), no entries.
void ClearIndex(VectorBase* index) {
    const std::int32_t kept = index->filled < 0 ? index->filled : 0;
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(index->data));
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
        Call(S3RE_CALL(kShortcutBareResize, watcom::ConnectionShortcutVector_BareResize), &session->shortcuts, 0);
    session->shortcuts.length = 0;
    return eax;
}

// Purpose: connects DirectPlay through a connection (service provider and
// address) and remembers it.
std::uint32_t __fastcall DirectX_CGameNetSession_Connect(framework::CGameNetSession* self, void*, const CConnectionShortcut* shortcut) {
    Call(S3RE_CALL(kReleasePlay, DirectX_CDirectSoundBuffer_Release), self);
    Call(S3RE_CALL(kDPConnect, DirectX_CDirectPlay_DPConnect), self);
    Call(S3RE_CALL(kDPInitializeConnection, DirectX_CDirectPlay_DPInitializeConnection), self,
         Ptr(shortcut->connection), 0);
    return Call(S3RE_CALL(kShortcutAssign, DirectX_CConnectionShortcut_Assign), &self->shortcut,
                Ptr(shortcut));
}

namespace {

std::uint32_t EnumPlayers(CGameNetSession* session) {
    session->open = 1;
    const std::int32_t hr = PlayCall(session, kPlayEnumPlayers, 0u, kEnumPlayersCallback, Ptr(session), 0u);
    return ThrowIfFailed(hr, texts::kDPEnumPlayers);
}

}  // namespace

// Purpose: opens (joins or hosts) a session and enumerates its players.
std::uint32_t __fastcall DirectX_CGameNetSession_Open(framework::CGameNetSession* self, void*, std::uint32_t desc, std::uint32_t flags) {
    CGameNetSession* const session = self;
    ThrowIfFailed(PlayCall(session, kPlayOpen, desc, flags), texts::kDPOpen);
    return EnumPlayers(session);
}

// Purpose: opens the session the DirectPlay lobby launched the game for and
// enumerates its players.
std::uint32_t __fastcall DirectX_CGameNetSession_OpenFromLobby(framework::CGameNetSession* self, void*, std::uint32_t value) {
    Call(S3RE_CALL(kDPLConnectApplication, DirectX_CDirectPlay_DPLConnectApplication), self, value);
    return EnumPlayers(self);
}

// Purpose: logs a DirectPlay error code a player reported.
std::uint32_t __fastcall DirectX_CGameNetSession_ReportError(framework::CGameNetSession* self, void*, std::uint32_t code) {
    DebugLog(texts::kDPlayErrorReported, code);
    return code;  // the original's EAX: the code it loaded (DebugLog is a bare `ret`)
}

namespace {

int FreeBlock(void* block) {
    msvc6::GameOperatorDelete(block);
    return EXCEPTION_CONTINUE_SEARCH;
}

std::uint32_t ConstructRemote(void* block, std::uint32_t id, std::uint32_t name) {
    std::uint32_t made = 0;
    __try {
        made = Call(S3RE_CALL(kRemotePlayerConstruct, DirectX_CRemotePlayer_Construct), block, id, name);
    } __finally {
        if (AbnormalTermination()) {
            FreeBlock(block);
        }
    }
    return made;
}

}  // namespace

// Purpose: makes the record of a player another computer created.
std::uint32_t __fastcall DirectX_CGameNetSession_CreateRemotePlayer(framework::CGameNetSession* self, void*, std::uint32_t id,
                                                                   std::uint32_t name) {
    void* const block = msvc6::GameOperatorNew(sizeof(CPlayer));
    if (block == nullptr) {
        return 0;
    }
    return ConstructRemote(block, id, name);
}

// Purpose: DirectPlay's "player created" system message: makes the
// player's record and adds it to the player index.
std::uint32_t __fastcall DirectX_CGameNetSession_OnCreatePlayer(framework::CGameNetSession* self, void*, std::uint32_t message) {
    CGameNetSession* const session = self;
    const std::uint32_t id = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(message + 8));
    void* const player =
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Virtual(self, kSlotCreateRemote, id, message + 0x18)));
    if (player == nullptr) {
        S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, FailFn)(
            texts::kLpPlayer.c_str(), texts::kNetsessionFile.c_str(), kLineCreatePlayer);
    }
    Call(S3RE_CALL(kPlayerSetDirectPlay, DirectX_CPlayer_SetDirectPlay), player, Ptr(self));
    const PlayerIndex entry{AsPlayer(player)->id, AsPlayer(player)};
    return InsertIndex(&session->playerIndex, entry);
}

// Purpose: DPSYS_SESSIONLOST (slot 7; the game's session classes override
// it, this one asserts).
void __fastcall DirectX_CGameNetSession_OnSessionLost(framework::CGameNetSession*, void*, std::uint32_t) {
    S3RE_CALL_AS(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed, FailFn)(
        texts::kNotSupportedYet.c_str(), texts::kNetsessionFile.c_str(), kLineSlot7);
}

// Purpose: DPSYS_HOST (slot 11; asserts here, see OnSessionLost).
void __fastcall DirectX_CGameNetSession_OnHost(framework::CGameNetSession*, void*, std::uint32_t) {
    S3RE_CALL_AS(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed, FailFn)(
        texts::kNotSupportedYet.c_str(), texts::kNetsessionFile.c_str(), kLineSlot11);
}

// Purpose: the player record of a DirectPlay id.
std::uint32_t __fastcall DirectX_CGameNetSession_GetPlayer(framework::CGameNetSession* self, void*, std::uint32_t id) {
    VectorBase* const index = &self->playerIndex;
    const PlayerIndex key{id, nullptr};
    std::int32_t at = 0;
    std::int32_t position = -1;
    if (index->length != 0 && Find(index, &key, kFindExact, &at)) {
        position = at;
    }
    const std::uint32_t checked = watcom::CheckedIndex(index, position, [&] { return Resize(index, 1); });
    return Ptr(IndexEntries(index)[checked].player);
}

// Purpose: resizes the player index's block (the entries that fit are
// kept).
std::uint32_t __fastcall DirectX_CGameNetSession_ResizeIndex(framework::CGameNetSession* self, void*, std::uint32_t count) {
    VectorBase* const index = reinterpret_cast<VectorBase*>(self);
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
                block[i] = IndexEntries(index)[i];
            }
        }
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(index->data));
    index->filled = kept;
    index->data = Ptr(block);
    index->capacity = count;
    return 1;
}

namespace {

std::uint32_t Resize(VectorBase* index, std::uint32_t count) {
    return DirectX_CGameNetSession_ResizeIndex(reinterpret_cast<framework::CGameNetSession*>(index), nullptr, count);
}

}  // namespace

// ---------------------------------------------------------------------------
// CGameNetSession::CPlayerIndex
// ---------------------------------------------------------------------------

// Purpose: an index entry for a player (its id, or 0 without one).
void* __fastcall DirectX_CPlayerIndex_Construct(void* self, void*, CPlayer* player) {
    PlayerIndex* const entry = static_cast<PlayerIndex*>(self);
    entry->id = 0;
    entry->player = player;
    if (player != nullptr) {
        entry->id = player->id;
    }
    return self;
}

// Purpose: deletes the player an index entry owns.
void __fastcall DirectX_CPlayerIndex_DeletePlayer(void* self, void*) {
    PlayerIndex* const entry = static_cast<PlayerIndex*>(self);
    if (entry->player != nullptr) {
        Virtual(entry->player, kSlotDelete, 1);
    }
    entry->player = nullptr;
}

// Purpose: the index's order: by DirectPlay id.
std::uint32_t __fastcall DirectX_CPlayerIndex_Less(void* self, void*, const PlayerIndex* other) {
    return static_cast<PlayerIndex*>(self)->id < other->id ? 1 : 0;
}

// ---------------------------------------------------------------------------
// CGameLocalPlayer
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kLocalFlag = 0x44;  // CGameLocalPlayer's byte (see the file comment)

std::uint8_t& LocalFlag(void* self) { return static_cast<std::uint8_t*>(self)[kLocalFlag]; }

void SetGameLocalVtables(void* self) {
    auto* const words = static_cast<std::uint32_t*>(self);
    words[0] = vtables::kCGameLocalPlayer;
    words[0x2c / 4] = vtables::kCGameLocalPlayer_waitable;
    words[0x30 / 4] = vtables::kCGameLocalPlayer_handle;
}

}  // namespace

// Purpose: the local player of the game's session.
void* __fastcall DirectX_CGameLocalPlayer_Construct(void* self, void*) {
    Call(S3RE_CALL(kLocalConstruct, DirectX_CLocalPlayer_Construct), self);
    LocalFlag(self) = 0;
    SetGameLocalVtables(self);
    return self;
}

// Purpose: destroys the local player and frees it when asked.
void* __fastcall DirectX_CGameLocalPlayer_ScalarDeletingDestructor(void* self, void*, std::uint32_t flags) {
    Call(S3RE_CALL(kGameLocalDestroy, DirectX_CGameLocalPlayer_Destroy), self);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

namespace {

template <typename Clear, typename Unwind>
void ClearUnwinding(void* self, Clear clear, Unwind unwind) {
    __try {
        Call(clear, self);
    } __finally {
        if (AbnormalTermination()) {
            UnwindThen(unwind, self);
        }
    }
}

}  // namespace

// Purpose: destructor of the local player (removes it from the session).
std::uint32_t __fastcall DirectX_CGameLocalPlayer_Destroy(void* self, void*) {
    SetGameLocalVtables(self);
    if (AsPlayer(self)->id != 0) {
        ClearUnwinding(self, S3RE_CALL(kGameLocalClear, DirectX_CGameLocalPlayer_Clear),
                       S3RE_CALL(kLocalDestroy, DirectX_CLocalPlayer_Destroy));
    }
    return Call(S3RE_CALL(kLocalDestroy, DirectX_CLocalPlayer_Destroy), self);
}

namespace {

// 0x5bd355..0x5bd416: the player's entry removed from its session's index.
void RemoveFromIndex(CPlayer* player) {
    VectorBase* const index = &SessionOf(player)->playerIndex;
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
std::uint32_t __fastcall DirectX_CGameLocalPlayer_Clear(void* self, void*) {
    CPlayer* const player = AsPlayer(self);
    RemoveFromIndex(player);
    if (LocalFlag(self) != 0) {
        player->id = 0;
    }
    CaughtException caught;
    const std::uint32_t eax =
        Guarded([&] { return Call(S3RE_CALL(kLocalClear, DirectX_CLocalPlayer_Clear), self); }, &caught);
    if (!caught.caught) {
        return eax;
    }
    DebugLog(texts::kDPlayDestroyPlayerError, CodeOf(caught.object), player->id);
    ReportAndDelete(player, caught.object);
    return kAfterCatchLocalClear;
}

namespace {

// GetPlayerData with the catch (the local and remote players' slot 2).
std::uint32_t GetPlayerDataCatching(void* self, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                    std::uint32_t afterCatch) {
    CPlayer* const player = AsPlayer(self);
    CaughtException caught;
    const std::uint32_t eax = Guarded(
        [&] { return Call(S3RE_CALL(kPlayerGetPlayerData, DirectX_CPlayer_GetPlayerData), self, a, b, c); }, &caught);
    if (!caught.caught) {
        return eax;
    }
    DebugLog(texts::kDPlayGetPlayerDataError, CodeOf(caught.object), player->id, c);
    ReportAndDelete(player, caught.object);
    *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(b)) = 0;
    return afterCatch;
}

}  // namespace

// Purpose: reads the player's DirectPlay data (a failure is logged and
// reported, the size set to 0).
std::uint32_t __fastcall DirectX_CGameLocalPlayer_GetPlayerData(void* self, void*, std::uint32_t a, std::uint32_t b,
                                                                std::uint32_t c) {
    return GetPlayerDataCatching(self, a, b, c, kAfterCatchLocalGetPlayerData);
}

// Purpose: sends a message from the local player (a failure is logged and
// reported).
std::uint32_t __fastcall DirectX_CGameLocalPlayer_Send(void* self, void*, const CPlayer* to, std::uint32_t flags,
                                                       std::uint32_t data, std::uint32_t size) {
    CPlayer* const player = AsPlayer(self);
    CaughtException caught;
    const std::uint32_t eax = Guarded(
        [&] { return Call(S3RE_CALL(kLocalSend, DirectX_CLocalPlayer_Send), self, Ptr(to), flags, data, size); },
        &caught);
    if (!caught.caught) {
        return eax;
    }
    if (to != nullptr) {
        DebugLog(texts::kDPlaySendError, CodeOf(caught.object), player->id, to->id, flags);
    } else {
        DebugLog(texts::kDPlaySendToAllError, CodeOf(caught.object), player->id, flags);
    }
    ReportAndDelete(player, caught.object);
    return kAfterCatchLocalSend;
}

// Purpose: the number of messages waiting for the local player; a failure
// is logged and treated as a lost session.
std::uint32_t __fastcall DirectX_CGameLocalPlayer_GetMessageCount(void* self, void*) {
    CPlayer* const player = AsPlayer(self);
    CaughtException caught;
    const std::uint32_t eax = Guarded(
        [&] { return Call(S3RE_CALL(kLocalGetMessageCount, DirectX_CLocalPlayer_GetMessageCount), self); }, &caught);
    if (!caught.caught) {
        return eax;
    }
    std::uint32_t message = kSessionLost;
    DebugLog(texts::kDPlayGetMessageCountError, CodeOf(caught.object), player->id);
    Virtual(player->directPlay, kSlotSystemMessage, Ptr(&message));
    msvc6::DeleteCaughtException(caught.object);
    LocalFlag(self) = 1;
    return 0;
}

// Purpose: creates the local player in the session and adds it to the
// session's player index.
std::uint32_t __fastcall DirectX_CGameLocalPlayer_Create(void* self, void*, std::uint32_t name, std::uint32_t data,
                                                         std::uint32_t size, std::uint32_t flags) {
    CPlayer* const player = AsPlayer(self);
    Call(S3RE_CALL(kLocalCreate, DirectX_CLocalPlayer_Create), self, name, data, size, flags);
    const PlayerIndex entry{player->id, player};
    const std::uint32_t eax = InsertIndex(&SessionOf(player)->playerIndex, entry);
    LocalFlag(self) = 0;
    return eax;
}

// Purpose: takes the next message for the local player; system messages go
// to the session, messages from unknown players are dropped. True with the
// sender's record for a player's message.
std::uint8_t __fastcall DirectX_CGameLocalPlayer_Receive(void* self, void*, std::uint32_t data, std::uint32_t size,
                                                 std::uint32_t from) {
    CPlayer* const player = AsPlayer(self);
    std::uint32_t sender = size;  // the stack slot of `size` (see the file comment)
    const auto received = static_cast<std::uint8_t>(
        Call(S3RE_CALL(kLocalReceive, DirectX_CLocalPlayer_Receive), self, data, size, Ptr(&sender)));
    if (received != 1) {
        return received;  // AL as Receive returned it
    }
    CGameNetSession* const session = SessionOf(player);
    if (sender == 0) {
        Call(S3RE_CALL(kSessionSystemMessage, DirectX_CGameNetSession_OnSystemMessage), session, data,
             *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(size)));
        return 0;
    }
    if (!Contains(&session->playerIndex, sender)) {
        DebugLog(texts::kNetUnknownSender, sender);
        return 0;
    }
    if (from != 0) {
        *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(from)) =
            Call(S3RE_CALL(kSessionGetPlayer, DirectX_CGameNetSession_GetPlayer), session, sender);
    }
    return received;
}

// ---------------------------------------------------------------------------
// CGameRemotePlayer
// ---------------------------------------------------------------------------

// Purpose: destroys a remote player's record and frees it when asked.
void* __fastcall DirectX_CGameRemotePlayer_ScalarDeletingDestructor(void* self, void*, std::uint32_t flags) {
    Call(S3RE_CALL(kGameRemoteDestroy, DirectX_CGameRemotePlayer_Destroy), self);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: the record of another computer's player in the game's session.
void* __fastcall DirectX_CGameRemotePlayer_Construct(void* self, void*, std::uint32_t id, std::uint32_t name) {
    Call(S3RE_CALL(kRemotePlayerConstruct, DirectX_CRemotePlayer_Construct), self, id, name);
    AsPlayer(self)->vtable = vtables::kCGameRemotePlayer;
    return self;
}

// Purpose: destructor of a remote player's record.
std::uint32_t __fastcall DirectX_CGameRemotePlayer_Destroy(void* self, void*) {
    AsPlayer(self)->vtable = vtables::kCGameRemotePlayer;
    if (AsPlayer(self)->id != 0) {
        ClearUnwinding(self, S3RE_CALL(kGameRemoteClear, DirectX_CGameRemotePlayer_Clear),
                       S3RE_CALL_AS(kPlayerDestroyThunk, msvc6::JmpThunk_5bd9e0, ThisFn));
    }
    return Call(S3RE_CALL(kPlayerDestroy, DirectX_CPlayer_Destroy), self);
}

// Purpose: clears a remote player's record (a failure is logged and
// reported).
std::uint32_t __fastcall DirectX_CGameRemotePlayer_Clear(void* self, void*) {
    CPlayer* const player = AsPlayer(self);
    CaughtException caught;
    const std::uint32_t eax =
        Guarded([&] { return Call(S3RE_CALL(kPlayerClear, DirectX_CPlayer_Clear), self); }, &caught);
    if (!caught.caught) {
        return eax;
    }
    DebugLog(texts::kDPlayDestroyPlayerError, CodeOf(caught.object), player->id);
    ReportAndDelete(player, caught.object);
    return kAfterCatchRemoteClear;
}

// Purpose: reads a remote player's DirectPlay data (a failure is logged and
// reported, the size set to 0).
std::uint32_t __fastcall DirectX_CGameRemotePlayer_GetPlayerData(void* self, void*, std::uint32_t a,
                                                                 std::uint32_t b, std::uint32_t c) {
    return GetPlayerDataCatching(self, a, b, c, kAfterCatchRemoteGetPlayerData);
}

// Purpose: removes a remote player from the session (a failure is logged
// and reported).
std::uint32_t __fastcall DirectX_CGameRemotePlayer_DestroyPlayer(void* self, void*) {
    CPlayer* const player = AsPlayer(self);
    CaughtException caught;
    const std::uint32_t eax = Guarded(
        [&] { return Call(S3RE_CALL(kRemoteDestroyPlayer, DirectX_CRemotePlayer_DestroyPlayer), self); }, &caught);
    if (!caught.caught) {
        return eax;
    }
    DebugLog(texts::kDPlayKillError, CodeOf(caught.object), player->id);
    ReportAndDelete(player, caught.object);
    return kAfterCatchRemoteDestroyPlayer;
}

using CtorFn = void*(__fastcall*)(void* self, void* edx);
using Ctor1Fn = void*(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Ctor2Fn = void*(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using ScalarDtorFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t flags);
using Member0Fn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Member3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c);
using Member4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c, std::uint32_t d);
using VoidMember0Fn = void(__fastcall*)(void* self, void* edx);
using IndexCtorFn = void*(__fastcall*)(void* self, void* edx, CPlayer* player);
using IndexLessFn = std::uint32_t(__fastcall*)(void* self, void* edx, const PlayerIndex* other);
using SendFn = std::uint32_t(__fastcall*)(void* self, void* edx, const CPlayer* to, std::uint32_t flags,
                                          std::uint32_t data, std::uint32_t size);
using ReceiveFn = std::uint8_t(__fastcall*)(void* self, void* edx, std::uint32_t data, std::uint32_t size,
                                    std::uint32_t from);

S3RE_HOOK(0x005bb410, DirectX_CGameNetSession_Construct, Ctor1Fn, Original_DirectX_CGameNetSession_Construct,
          DirectX_CGameNetSession_Construct);
S3RE_HOOK(0x005bb500, DirectX_CGameNetSession_ScalarDeletingDestructor, ScalarDtorFn,
          Original_DirectX_CGameNetSession_ScalarDeletingDestructor, DirectX_CGameNetSession_ScalarDeletingDestructor);
S3RE_HOOK(0x005bb520, DirectX_CGameNetSession_Destroy, Member0Fn, Original_DirectX_CGameNetSession_Destroy,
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
S3RE_HOOK(0x005bd220, DirectX_CPlayerIndex_Construct, IndexCtorFn, Original_DirectX_CPlayerIndex_Construct,
          DirectX_CPlayerIndex_Construct);
S3RE_HOOK(0x005bd240, DirectX_CPlayerIndex_DeletePlayer, VoidMember0Fn, Original_DirectX_CPlayerIndex_DeletePlayer,
          DirectX_CPlayerIndex_DeletePlayer);
S3RE_HOOK(0x005bd260, DirectX_CPlayerIndex_Less, IndexLessFn, Original_DirectX_CPlayerIndex_Less,
          DirectX_CPlayerIndex_Less);
S3RE_HOOK(0x005bd270, DirectX_CGameLocalPlayer_Construct, CtorFn, Original_DirectX_CGameLocalPlayer_Construct,
          DirectX_CGameLocalPlayer_Construct);
S3RE_HOOK(0x005bd2a0, DirectX_CGameLocalPlayer_ScalarDeletingDestructor, ScalarDtorFn,
          Original_DirectX_CGameLocalPlayer_ScalarDeletingDestructor,
          DirectX_CGameLocalPlayer_ScalarDeletingDestructor);
S3RE_HOOK(0x005bd2c0, DirectX_CGameLocalPlayer_Destroy, Member0Fn, Original_DirectX_CGameLocalPlayer_Destroy,
          DirectX_CGameLocalPlayer_Destroy);
S3RE_HOOK(0x005bd330, DirectX_CGameLocalPlayer_Clear, Member0Fn, Original_DirectX_CGameLocalPlayer_Clear,
          DirectX_CGameLocalPlayer_Clear);
S3RE_HOOK(0x005bd7f0, DirectX_CGameLocalPlayer_GetPlayerData, Member3Fn,
          Original_DirectX_CGameLocalPlayer_GetPlayerData, DirectX_CGameLocalPlayer_GetPlayerData);
S3RE_HOOK(0x005bd5b0, DirectX_CGameLocalPlayer_Send, SendFn, Original_DirectX_CGameLocalPlayer_Send,
          DirectX_CGameLocalPlayer_Send);
S3RE_HOOK(0x005bd890, DirectX_CGameLocalPlayer_GetMessageCount, Member0Fn,
          Original_DirectX_CGameLocalPlayer_GetMessageCount, DirectX_CGameLocalPlayer_GetMessageCount);
S3RE_HOOK(0x005bd680, DirectX_CGameLocalPlayer_Create, Member4Fn, Original_DirectX_CGameLocalPlayer_Create,
          DirectX_CGameLocalPlayer_Create);
S3RE_HOOK(0x005bd490, DirectX_CGameLocalPlayer_Receive, ReceiveFn, Original_DirectX_CGameLocalPlayer_Receive,
          DirectX_CGameLocalPlayer_Receive);
S3RE_HOOK(0x005bd940, DirectX_CGameRemotePlayer_ScalarDeletingDestructor, ScalarDtorFn,
          Original_DirectX_CGameRemotePlayer_ScalarDeletingDestructor,
          DirectX_CGameRemotePlayer_ScalarDeletingDestructor);
S3RE_HOOK(0x005bd960, DirectX_CGameRemotePlayer_Construct, Ctor2Fn, Original_DirectX_CGameRemotePlayer_Construct,
          DirectX_CGameRemotePlayer_Construct);
S3RE_HOOK(0x005bd980, DirectX_CGameRemotePlayer_Destroy, Member0Fn, Original_DirectX_CGameRemotePlayer_Destroy,
          DirectX_CGameRemotePlayer_Destroy);
S3RE_HOOK(0x005bd9f0, DirectX_CGameRemotePlayer_Clear, Member0Fn, Original_DirectX_CGameRemotePlayer_Clear,
          DirectX_CGameRemotePlayer_Clear);
S3RE_HOOK(0x005bdb10, DirectX_CGameRemotePlayer_GetPlayerData, Member3Fn,
          Original_DirectX_CGameRemotePlayer_GetPlayerData, DirectX_CGameRemotePlayer_GetPlayerData);
S3RE_HOOK(0x005bda80, DirectX_CGameRemotePlayer_DestroyPlayer, Member0Fn,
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
        made = reinterpret_cast<void*>(static_cast<std::uintptr_t>(
            Call(S3RE_CALL(kDirectPlayExceptionConstruct, DirectX_CDirectPlayException_Construct), block,
                 static_cast<std::uint32_t>(hr), Ptr(where), 1)));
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
    using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t info);
    S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&exception,
                                                                            throw_info::kDirectPlayException);
}

// The try block: IDirectPlay4::Close and the reconnection.
void CloseAndReconnect(CGameNetSession* session) {
    __try {
        const std::int32_t hr = PlayCall(session, kPlayClose);
        if (hr != 0) {
            ThrowDirectPlayError(hr, texts::kDPClose);
        }
        Call(S3RE_CALL(kSessionConnect, DirectX_CGameNetSession_Connect), session, Ptr(&session->shortcut));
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
    VectorBase* const index = &session->playerIndex;
    for (std::uint32_t i = 0; i < index->length; ++i) {
        const std::uint32_t at =
            watcom::CheckedIndex(index, static_cast<std::int32_t>(i), [&] { return Resize(index, 1); });
        Call(S3RE_CALL(kIndexDeletePlayer, DirectX_CPlayerIndex_DeletePlayer), &IndexEntries(index)[at]);
    }
    ClearIndex(index);
    CloseAndReconnect(session);
    session->open = 0;
    DebugLog(texts::kNetCloseEnd);
}

namespace {

// The connection list emptied (clear(), inlined): its elements destroyed
// through their slot 0 with 0 (filled and the block re-read), as ClearIndex.
void ClearShortcuts(VectorBase* list) {
    const std::int32_t kept = list->filled < 0 ? list->filled : 0;
    for (std::int32_t i = 0; i < list->filled; ++i) {
        Virtual(reinterpret_cast<void*>(list->data + static_cast<std::uint32_t>(i) * sizeof(CConnectionShortcut)),
                kSlotDelete, 0);
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(list->data));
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
        Call(S3RE_CALL(kDPLGetConnectionSettings, DirectX_CDirectPlay_DPLGetConnectionSettings), session, 0,
             Ptr(settings), Ptr(&size));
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
    Call(S3RE_CALL(kDPLConnect, DirectX_CDirectPlay_DPLConnect), self);
    if (TakeConnectionSettings(session)) {
        session->lobbyConnected = 1;
    } else {
        session->lobbyConnected = 0;
    }
    if (session->lobbyConnected == 0) {
        Call(S3RE_CALL(kDPConnect, DirectX_CDirectPlay_DPConnect), self);
    }
    return true;
}

// Purpose: the description of the open session.
void* __fastcall DirectX_CGameNetSession_GetSessionDesc(framework::CGameNetSession* self, void*, void* out) {
    std::uint8_t buffer[kConnectionSettingsBytes];
    std::uint32_t size = kConnectionSettingsBytes;
    Call(S3RE_CALL(kDPGetSessionDesc, DirectX_CDirectPlay_DPGetSessionDesc), self, Ptr(buffer), Ptr(&size));
    Call(S3RE_CALL(kSessionDescConstruct, SessionDesc_Construct_5bb0b0), out, Ptr(buffer));
    return out;
}

// Purpose: looks for a session (by its instance GUID) for up to 20
// seconds; true with its description copied to `desc` when found.
std::uint8_t __fastcall DirectX_CGameNetSession_FindSession(framework::CGameNetSession* self, void*, std::uint32_t* desc,
                                                            std::uint32_t flags) {
    CGameNetSession* const session = self;
    std::uint8_t found = 0;
    const std::uint32_t start = g_importTimeGetTime.get()();
    std::memcpy(&session->findInstance, desc + 2, sizeof(framework::Guid));  // guidInstance (+8)
    session->found = 0;
    DebugLog(texts::kNetStartFindSession);
    for (;;) {
        if (g_importTimeGetTime.get()() - start >= kFindSessionMilliseconds) {
            ThrowIfFailed(PlayCall(session, kPlayEnumSessions, Ptr(desc), 0u, kEnumSessionsCallback, Ptr(session),
                                   flags | kEnumSessionsStopAsync),
                          texts::kDPEnumSessions);
            break;
        }
        ThrowIfFailed(PlayCall(session, kPlayEnumSessions, Ptr(desc), 0u, kEnumSessionsCallback, Ptr(session),
                               flags | kEnumSessionsAsync),
                      texts::kDPEnumSessions);
        found = session->found;
        if (found != 0) {
            break;
        }
        g_importSleep.get()(kFindSessionPollMilliseconds);
    }
    DebugLog(texts::kNetStopFindSession, found);
    if (found != 0) {
        std::memcpy(desc, session->foundDesc, sizeof(session->foundDesc));
    }
    return found;
}

// The by-value DPSESSIONDESC2 of EnumSessions.
struct SessionDescValue {
    std::uint32_t words[20];
};
static_assert(sizeof(SessionDescValue) == 0x50);

namespace {

// The temporary's unwinding (EH states 1 and 3 of 0x5bbd60): the result
// first when it was being filled, then the temporary; the exception goes on.
int UnwindRunningSessions(VectorBase* temp, VectorBase* result) {
    if (result != nullptr) {
        Call(S3RE_CALL(kRunningSessionsBareDestroy, watcom::ElementVectorDestructor_5bde60), result);
    }
    Call(S3RE_CALL(kRunningSessionsDestroy, watcom::ElementVectorDestructor_4629a0), temp);
    return EXCEPTION_CONTINUE_SEARCH;
}

// IDirectPlay4::EnumSessions into `temp`; a failure thrown as
// "CDirectPlay::DPEnumSessions" (inlined as in ThrowIfDPFailed).
void EnumInto(CGameNetSession* session, VectorBase* temp, const SessionDescValue* desc, std::uint32_t flags) {
    // The original reads the interface's vtable before its EH state says
    // the temporary is alive: a fault there (no interface) unwinds nothing.
    const volatile std::uint32_t vtable = *static_cast<const volatile std::uint32_t*>(session->play.play);
    static_cast<void>(vtable);
    __try {
        const std::int32_t hr =
            PlayCall(session, kPlayEnumSessions, Ptr(desc), 0u, kCollectSessionCallback, Ptr(temp), flags);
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
        Call(S3RE_CALL(kRunningSessionsCopyPart, watcom::RunningSessionVector_CopyPart), result, Ptr(temp));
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
VectorBase* __fastcall DirectX_CDirectPlay_EnumSessions(framework::CDirectPlay* self, void*, VectorBase* result, SessionDescValue desc,
                                                       std::uint32_t flags) {
    VectorBase temp;
    Call(S3RE_CALL(kRunningSessionsConstruct, watcom::BareVectorConstructor_499690), &temp, kRunningSessionsCapacity);
    temp.length = 0;
    temp.grow = kRunningSessionsGrow;
    temp.vtable = vtables::kWCValSortedVector_CRunningSession;
    EnumInto(AsSession(self), &temp, &desc, flags);

    Call(S3RE_CALL(kRunningSessionsConstruct, watcom::BareVectorConstructor_499690), result, 0);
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
            Call(S3RE_CALL(kStringDestroy, msvc6::String_Destroy),
                 reinterpret_cast<void*>(static_cast<std::uintptr_t>(
                     temp.data + static_cast<std::uint32_t>(i) * kRunningSessionBytes + kRunningSessionName)));
        }
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(temp.data)));
    }
    return result;
}

namespace {

// GetPlayers' unwinding (EH states 1 and 5 of 0x5bbfe0): the result first
// when it was being filled, then the temporary; the exception goes on.
int UnwindPlayers(VectorBase* temp, VectorBase* result) {
    if (result != nullptr) {
        Call(S3RE_CALL(kPlayerVectorBareDestroy, watcom::VectorDestructor_5bdf70), result);
    }
    Call(S3RE_CALL(kPlayerVectorDestroy, watcom::VectorDestructor_462b00), temp);
    return EXCEPTION_CONTINUE_SEARCH;
}

// The catch (...) around the enumeration: the list pointer cleared, the
// exception rethrown.
int ClearPlayerList(CGameNetSession* session) {
    session->playerList = nullptr;
    return EXCEPTION_CONTINUE_SEARCH;
}

void EnumPlayersTry(CGameNetSession* session, VectorBase* temp, const void* runningSession) {
    __try {
        session->playerList = temp;
        const std::uint32_t instance =
            Call(S3RE_CALL(kRunningSessionGetInstance, DirectX_CRunningSession_GetInstance), runningSession);
        const std::int32_t hr =
            PlayCall(session, kPlayEnumPlayers, instance, kCollectPlayerCallback, Ptr(session), kEnumPlayersSession);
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
void EnumPlayersInto(CGameNetSession* session, VectorBase* temp, const void* runningSession) {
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
        VectorBase* const index = &session->playerIndex;
        for (std::uint32_t i = 0; i < index->length; ++i) {
            const std::uint32_t at = Call(S3RE_CALL(kIndexFixIndex, watcom::Record8Vector_FixIndex), index, i);
            std::uint32_t player = Ptr(IndexEntries(index)[at].player);
            std::int32_t position = 0;
            if (temp->length != 0) {
                Virtual(temp, kSlotFind, Ptr(&player), kFindInsert, Ptr(&position));
            }
            Call(S3RE_CALL(kPlayerVectorInsertAt, watcom::WordVectorInsertAt), temp,
                 static_cast<std::uint32_t>(position), Ptr(&player));
        }
    } __finally {
        if (AbnormalTermination()) {
            UnwindPlayers(temp, nullptr);
        }
    }
}

void CopyPlayers(VectorBase* result, VectorBase* temp) {
    __try {
        Call(S3RE_CALL(kPlayerVectorCopyPart, watcom::VectorBaseCopy_4732f0), result, Ptr(temp));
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
                                                     const void* runningSession) {
    CGameNetSession* const session = AsSession(self);
    VectorBase temp;
    Call(S3RE_CALL(kPlayerVectorConstruct, watcom::VectorConstructor_462c70), &temp, kPlayerVectorCapacity,
         kPlayerVectorGrow);
    temp.vtable = vtables::kWCPtrSortedVector_CPlayer;
    temp.unk04 = kPlayerVectorExceptions;
    if (runningSession != nullptr) {
        EnumPlayersInto(session, &temp, runningSession);
    } else {
        CopyIndexPlayers(session, &temp);
    }

    Call(S3RE_CALL(kPlayerVectorConstructEmpty, watcom::VectorConstructor_468330), result, 0, 0);
    result->vtable = vtables::kWCPtrSortedVector_CPlayer;
    CopyPlayers(result, &temp);
    result->grow = temp.grow;
    result->length = result->data != 0 ? temp.length : 0;

    // The temporary's destructor, inlined (its empty "clear" 0x59f200 call
    // has no effect).
    temp.vtable = vtables::kWCBareVectorBase_voidp;
    if (temp.data != 0) {
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(temp.data)));
    }
    return result;
}

void RemoveDestroyedPlayer(CGameNetSession* session, std::uint32_t id, void* player);
void RemoveFromIndex(CGameNetSession* session, std::uint32_t id);

// Purpose: DPSYS_DESTROYPLAYERORGROUP: the player leaves the session: its
// record deleted and its index entry removed.
// The original first builds a temporary CPlayer(id, "", "") from two
// by-value strings made the long way (copies of copies of ""), which is
// destroyed again unused; the strings' allocator bytes (the low byte of
// the message pointer; the second one an uninitialized frame byte, ours 0)
// only reach that temporary.
std::uint32_t __fastcall DirectX_CGameNetSession_OnDestroyPlayer(framework::CGameNetSession* self, void*, const std::uint32_t* message) {
    using msvc6::String;
    const auto allocator = static_cast<std::uint8_t>(Ptr(message));
    const std::uint32_t id = message[2];  // the DPSYS message's player id (+8)

    // The first by-value string: "" through two temporaries.
    String first{};
    first.allocator = allocator;
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &first, 0);
    {
        String text{};
        text.allocator = allocator;
        Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &text, 0);
        Call(S3RE_CALL(kStringAssignChars, msvc6::String_AssignChars), &text,
             static_cast<std::uint32_t>(texts::kEmpty.address()),
             msvc6::detail::Length(texts::kEmpty.c_str()));  // strlen of the (writable) "" global
        String copy{};
        copy.allocator = allocator;
        Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &copy, 0);
        Call(S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr), &copy, Ptr(&text), 0, kWholeString);
        Call(S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr), &first, Ptr(&copy), 0, msvc6::detail::Npos());
        Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &copy, 1);
        Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &text, 1);
    }
    String second{};
    Call(S3RE_CALL(kStringFromText, msvc6::String_FromChars), &second,
         static_cast<std::uint32_t>(texts::kEmpty.address()), kWholeString);

    alignas(4) std::uint8_t player[kPlayerBytes];
    using PlayerCtorFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t id, String name0c, String name1c);
    S3RE_CALL_AS(kPlayerConstructNamed, DirectX_CPlayer_Construct, PlayerCtorFn)(player, nullptr, id, second, first);

    RemoveDestroyedPlayer(self, id, player);
    return Call(S3RE_CALL(kPlayerDestroy, DirectX_CPlayer_Destroy), player);
}

namespace {

// The temporary CPlayer destroyed when the index part throws or faults.
int DestroyTemporaryPlayer(void* player) {
    Call(S3RE_CALL(kPlayerDestroy, DirectX_CPlayer_Destroy), player);
    return EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace

void RemoveDestroyedPlayer(CGameNetSession* session, std::uint32_t id, void* player) {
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
    VectorBase* const index = &session->playerIndex;
    const PlayerIndex key{id, nullptr};
    std::int32_t at = 0;
    std::int32_t position = -1;
    if (index->length != 0 && Find(index, &key, kFindExact, &at)) {
        position = at;
    }
    const std::uint32_t checked = watcom::CheckedIndex(index, position, [&] { return Resize(index, 1); });
    Call(S3RE_CALL(kIndexDeletePlayer, DirectX_CPlayerIndex_DeletePlayer), &IndexEntries(index)[checked]);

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
void InsertSession(VectorBase* list, std::uint8_t* local) {
    std::int32_t at = 0;
    if (list->length != 0) {
        Virtual(list, kSlotFind, Ptr(local), kFindInsert, Ptr(&at));
    }
    if (at > static_cast<std::int32_t>(list->length)) {
        at = static_cast<std::int32_t>(list->length);  // (the library's empty error hook 0x59f200 first)
    } else if (at < 0) {
        at = 0;
    }
    if (list->length == list->capacity) {
        if (list->grow == 0 || Call(S3RE_CALL(kRunningSessionsResize, RunningSessionVector_Resize), list,
                                    list->capacity + list->grow) == 0) {
            return;
        }
    }
    const auto element = [list](std::uint32_t i) { return list->data + i * kRunningSessionBytes; };
    const auto length = static_cast<std::int32_t>(list->length);
    if (at == length) {
        if (element(static_cast<std::uint32_t>(at)) != 0) {
            Call(S3RE_CALL(kSessionCopyConstruct, RunningSession_Copy),
                 reinterpret_cast<void*>(static_cast<std::uintptr_t>(element(at))), Ptr(local));
        }
    } else {
        const std::uint32_t last = element(static_cast<std::uint32_t>(length));
        if (last != 0) {
            Call(S3RE_CALL(kSessionCopyConstruct, RunningSession_Copy),
                 reinterpret_cast<void*>(static_cast<std::uintptr_t>(last)), last - kRunningSessionBytes);
        }
        for (std::int32_t i = length - 2; i >= at; --i) {
            Call(S3RE_CALL(kSessionAssign, SessionDesc_Assign_5be000),
                 reinterpret_cast<void*>(static_cast<std::uintptr_t>(element(i + 1))), element(i));
        }
        Call(S3RE_CALL(kSessionAssign, SessionDesc_Assign_5be000),
             reinterpret_cast<void*>(static_cast<std::uintptr_t>(element(at))), Ptr(local));
    }
    ++list->length;
    ++list->filled;
}

int DestroyLocalSession(std::uint8_t* local) {
    Call(S3RE_CALL(kSessionDestroy, DestroyStringMember50_45f060), local);
    return EXCEPTION_CONTINUE_SEARCH;
}

void InsertSessionGuarded(VectorBase* list, std::uint8_t* local) {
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
std::uint32_t __stdcall DirectX_CDirectPlay_CollectSession(const void* desc, std::uint32_t* timeout,
                                                          std::uint32_t flags, VectorBase* list) {
    static_cast<void>(timeout);
    if (flags == kEnumSessionsTimedOut) {
        return 0;
    }
    alignas(4) std::uint8_t local[kRunningSessionBytes];
    Call(S3RE_CALL(kSessionDescConstruct, SessionDesc_Construct_5bb0b0), local, Ptr(desc));
    InsertSessionGuarded(list, local);
    // The local destroyed (its name: split, erase, freed; inlined).
    msvc6::String_Destroy(reinterpret_cast<msvc6::String*>(local + kRunningSessionName), nullptr);
    return 1;
}

// A DPCOMPOUNDADDRESSELEMENT.
struct AddressElement {
    std::uint32_t guidDataType[4];
    std::uint32_t dataSize;
    std::uint32_t data;
};
static_assert(sizeof(AddressElement) == 0x18);

namespace {

template <typename Target>
int UnwindCall(Target fn, void* object) {
    Call(fn, object);
    return EXCEPTION_CONTINUE_SEARCH;
}

// The short name: "Configured Internet Connection" through a local (EH
// state 3: the local freed on a throw).
void AssignShortName(msvc6::String* name) {
    msvc6::String local{};
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &local, 0);
    __try {
        Call(S3RE_CALL(kStringAssignChars, msvc6::String_AssignChars), &local,
             static_cast<std::uint32_t>(texts::kConfiguredInternetConnection.address()),
             msvc6::detail::Length(texts::kConfiguredInternetConnection.c_str()));
        Call(S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr), name, Ptr(&local), 0, msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            UnwindCall(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &local);
        }
    }
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &local, 1);
}

// The long name: "Internet connection to " + host (EH state 4: the sum
// destroyed on a throw).
void AssignLongName(msvc6::String* name, const msvc6::String* host) {
    msvc6::String sum{};
    using ConcatFn = msvc6::String*(__fastcall*)(msvc6::String* result, const char* left, const msvc6::String* right);
    const msvc6::String* const result = S3RE_CALL_AS(kStringConcatTextLeft, msvc6::String_ConcatCharsLeft, ConcatFn)(
        &sum, texts::kInternetConnectionTo.c_str(), host);
    __try {
        msvc6::String_AssignSubstr(name, nullptr, result, 0, msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            UnwindCall(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &sum);
        }
    }
    msvc6::String_Destroy(&sum, nullptr);
}

// The body with the local CDirectPlay alive (EH state 2).
void BuildTcpConnection(CConnectionShortcut* shortcut, void* play, const msvc6::String* host) {
    __try {
        AddressElement elements[2];
        std::memcpy(elements[0].guidDataType, g_dpaidServiceProvider.get(), kGuidBytes);
        elements[0].dataSize = kGuidBytes;
        elements[0].data = static_cast<std::uint32_t>(g_dpspGuidTcpip.address());
        std::memcpy(elements[1].guidDataType, g_dpaidINet.get(), kGuidBytes);
        elements[1].dataSize = host->len + 1;
        elements[1].data = host->ptr != nullptr ? Ptr(host->ptr) : static_cast<std::uint32_t>(g_stringNullBuffer.address());
        std::uint32_t size = kAddressBufferBytes;
        std::uint8_t buffer[kAddressBufferBytes];
        Call(S3RE_CALL(kDPLConnect, DirectX_CDirectPlay_DPLConnect), play);
        Call(S3RE_CALL(kDPLCreateCompoundAddress, DirectX_CDirectPlay_DPLCreateCompoundAddress), play, Ptr(elements), 2,
             Ptr(buffer), Ptr(&size));
        Call(S3RE_CALL(kDPLDisconnect, DirectX_CDirectPlay_DPLDisconnect), play);
        std::memcpy(&shortcut->serviceProvider, g_dpspGuidTcpip.get(), kGuidBytes);
        shortcut->connection = msvc6::GameOperatorNew(size);
        if (shortcut->connection == nullptr) {
            S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, FailFn)(
                texts::kLpConnection.c_str(), texts::kNetsessionFile.c_str(), kLineTcpConnection);
        }
        std::memcpy(shortcut->connection, buffer, size);
        shortcut->connectionSize = size;
        AssignShortName(&shortcut->shortName);
        AssignLongName(&shortcut->longName, host);
        shortcut->flags = 0;
    } __finally {
        if (AbnormalTermination()) {
            UnwindCall(S3RE_CALL(kDirectPlayDestroy, DirectX_CDirectPlay_Destroy), play);
        }
    }
}

void ConstructTcp(CConnectionShortcut* shortcut, const msvc6::String* host) {
    Call(S3RE_CALL(kShortcutBaseConstruct, DirectX_CConnectionShortcut_ConstructEmpty), shortcut);
    __try {
        shortcut->vtable = vtables::kCTCPConnectionShortcut;
        alignas(4) std::uint8_t play[kLocalDirectPlayBytes];
        Call(S3RE_CALL(kDirectPlayConstruct, DirectX_CDirectPlay_Construct), play);
        BuildTcpConnection(shortcut, play, host);
        Call(S3RE_CALL(kDirectPlayDestroy, DirectX_CDirectPlay_Destroy), play);
    } __finally {
        if (AbnormalTermination()) {
            UnwindCall(S3RE_CALL(kShortcutDestroy, DirectX_CConnectionShortcut_Destroy), shortcut);
        }
    }
}

void ConstructTcpGuarded(CConnectionShortcut* shortcut, msvc6::String* host) {
    __try {
        ConstructTcp(shortcut, host);
    } __finally {
        if (AbnormalTermination()) {
            UnwindCall(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), host);
        }
    }
}

}  // namespace

// Purpose: the connection record of a TCP/IP connection to a host (an
// Internet game): its DirectPlay address built by the lobby interface.
void* __fastcall DirectX_CTCPConnectionShortcut_Construct(void* self, void*, msvc6::String host) {
    ConstructTcpGuarded(static_cast<CConnectionShortcut*>(self), &host);
    // The by-value host destroyed (inlined: split, erase, freed).
    msvc6::String_Destroy(&host, nullptr);
    return self;
}

// Purpose: dispatches a DirectPlay system message to the session's handler
// for it.
void __fastcall DirectX_CGameNetSession_OnSystemMessage(framework::CGameNetSession* self, void*, const std::uint32_t* message,
                                                        std::uint32_t) {
    VectorBase* const index = &self->playerIndex;
    // message[1]: the DPPLAYERTYPE of the player / group messages (read only
    // for them, like the original).
    const auto player = [message] { return message[1] == kPlayerTypePlayer; };
    switch (message[0]) {
    case kDPSysSessionLost:
        DebugLog(texts::kDPSysSessionLost);
        Virtual(self, kSlotOnSessionLost, Ptr(message));
        return;
    case kDPSysDestroyPlayerOrGroup:
        DebugLog(texts::kDPSysDestroyPlayer);
        if (!player()) {
            Virtual(self, kSlotOnDestroyGroup, Ptr(message));
        } else if (Contains(index, message[2])) {
            Virtual(self, kSlotOnDestroyPlayer, Ptr(message));
        }
        return;
    case kDPSysCreatePlayerOrGroup:
        DebugLog(texts::kDPSysCreatePlayer);
        if (!player()) {
            Virtual(self, kSlotOnCreateGroup, Ptr(message));
        } else if (!Contains(index, message[2])) {
            Virtual(self, kSlotOnCreatePlayer, Ptr(message));
        }
        return;
    case kDPSysHost:
        DebugLog(texts::kDPSysHost);
        Virtual(self, kSlotOnHost, Ptr(message));
        return;
    case kDPSysSetPlayerOrGroupData:
        Virtual(self, player() ? kSlotOnSetPlayerData : kSlotOnSetGroupData, Ptr(message));
        return;
    case kDPSysSetSessionDesc:
        DebugLog(texts::kDPSysSetSessionDesc);
        Virtual(self, kSlotOnSetSessionDesc, Ptr(message));
        return;
    default:
        S3RE_CALL_AS(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed, FailFn)(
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
using TcpShortcutFn = void*(__fastcall*)(void* self, void* edx, msvc6::String host);
S3RE_HOOK(0x005bacb0, DirectX_CTCPConnectionShortcut_Construct, TcpShortcutFn,
          Original_DirectX_CTCPConnectionShortcut_Construct, DirectX_CTCPConnectionShortcut_Construct);
using CollectSessionFn = std::uint32_t(__stdcall*)(const void* desc, std::uint32_t* timeout, std::uint32_t flags,
                                                   VectorBase* list);
S3RE_HOOK(0x005bc310, DirectX_CDirectPlay_CollectSession, CollectSessionFn, Original_DirectX_CDirectPlay_CollectSession,
          DirectX_CDirectPlay_CollectSession);
S3RE_HOOK(0x005bcad0, DirectX_CGameNetSession_OnDestroyPlayer, decltype(&DirectX_CGameNetSession_OnDestroyPlayer),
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
void AppendShortcut(VectorBase* list, const void* shortcut) {
    std::int32_t at = static_cast<std::int32_t>(list->length);
    if (at < 0) {
        at = 0;
    }
    if (list->length == list->capacity) {
        if (list->grow == 0) {
            return;
        }
        const std::uint32_t capacity = list->capacity + list->grow;
        if (Call(S3RE_CALL(kShortcutBareResize, watcom::ConnectionShortcutVector_BareResize), list, capacity) == 0) {
            return;
        }
        if (list->length > capacity) {
            list->length = capacity;
        }
    }
    const auto element = [list](std::int32_t n) {
        return list->data + static_cast<std::uint32_t>(n) * static_cast<std::uint32_t>(sizeof(CConnectionShortcut));
    };
    const auto length = static_cast<std::int32_t>(list->length);
    if (at == length) {
        const std::uint32_t slot = element(at);
        if (slot != 0) {
            Call(S3RE_CALL(kShortcutCopyConstruct, DirectX_CConnectionShortcut_CopyConstruct),
                 reinterpret_cast<void*>(static_cast<std::uintptr_t>(slot)), Ptr(shortcut));
        }
    } else {
        const std::uint32_t slot = element(length);
        if (slot != 0) {
            Call(S3RE_CALL(kShortcutCopyConstruct, DirectX_CConnectionShortcut_CopyConstruct),
                 reinterpret_cast<void*>(static_cast<std::uintptr_t>(slot)),
                 slot - static_cast<std::uint32_t>(sizeof(CConnectionShortcut)));
        }
        for (std::int32_t i = length - 2; i >= at; --i) {
            Call(S3RE_CALL(kShortcutAssign, DirectX_CConnectionShortcut_Assign),
                 reinterpret_cast<void*>(static_cast<std::uintptr_t>(element(i + 1))), element(i));
        }
        Call(S3RE_CALL(kShortcutAssign, DirectX_CConnectionShortcut_Assign),
             reinterpret_cast<void*>(static_cast<std::uintptr_t>(element(at))), Ptr(shortcut));
    }
    ++list->length;
    ++list->filled;
}

// `made`: the constructor's EAX (the original copies from it).
void AppendShortcutUnwinding(VectorBase* list, std::uint32_t made, void* shortcut) {
    __try {
        AppendShortcut(list, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(made)));
    } __finally {
        if (AbnormalTermination()) {
            UnwindThen(S3RE_CALL(kShortcutDestroy, DirectX_CConnectionShortcut_Destroy), shortcut);
        }
    }
}

}  // namespace

// Purpose: IDirectPlay4::EnumConnections callback: adds each connection
// (service provider) DirectPlay reports to the session's list.
std::uint32_t __stdcall DirectX_CGameNetSession_CollectConnection(std::uint32_t provider, std::uint32_t connection,
                                                                  std::uint32_t size, std::uint32_t name,
                                                                  std::uint32_t flags, CGameNetSession* session) {
    alignas(4) std::uint8_t shortcut[sizeof(CConnectionShortcut)];
    const std::uint32_t made = Call(kShortcutConstruct, shortcut, provider, connection, size, name, flags);
    AppendShortcutUnwinding(&session->shortcuts, made, shortcut);
    Call(S3RE_CALL(kShortcutDestroy, DirectX_CConnectionShortcut_Destroy), shortcut);
    return 1;
}

// Purpose: IDirectPlay4::EnumPlayers callback of GetPlayers: adds a record
// of each player to the list GetPlayers fills.
std::uint32_t __stdcall DirectX_CGameNetSession_CollectPlayer(std::uint32_t id, std::uint32_t, std::uint32_t name,
                                                              std::uint32_t, CGameNetSession* session) {
    void* const block = msvc6::GameOperatorNew(sizeof(CPlayer));
    const std::uint32_t player = block != nullptr ? ConstructRemote(block, id, name) : 0;
    if (player == 0) {
        S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, FailFn)(
            texts::kLpPlayer.c_str(), texts::kNetsessionFile.c_str(), kLineCollectPlayer);
    }
    Call(S3RE_CALL(kPlayerSetDirectPlay, DirectX_CPlayer_SetDirectPlay),
         reinterpret_cast<void*>(static_cast<std::uintptr_t>(player)), Ptr(session));
    InsertSorted(session->playerList, player, kPlayerListResize);
    return 1;
}

using CollectConnectionFn = std::uint32_t(__stdcall*)(std::uint32_t provider, std::uint32_t connection,
                                                      std::uint32_t size, std::uint32_t name, std::uint32_t flags,
                                                      CGameNetSession* session);
using CollectPlayerFn = std::uint32_t(__stdcall*)(std::uint32_t id, std::uint32_t type, std::uint32_t name,
                                                  std::uint32_t flags, CGameNetSession* session);

S3RE_HOOK(0x005bc1a0, DirectX_CGameNetSession_CollectConnection, CollectConnectionFn,
          Original_DirectX_CGameNetSession_CollectConnection, DirectX_CGameNetSession_CollectConnection);
S3RE_HOOK(0x005bc770, DirectX_CGameNetSession_CollectPlayer, CollectPlayerFn,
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
constexpr std::uintptr_t kIndexEntryConstruct = 0x005bd220;  // CPlayerIndex::CPlayerIndex(CPlayer*)
constexpr std::uintptr_t kIndexEntryDestroy = 0x0059f200;    // its destructor: the shared empty function

}  // namespace

// Purpose: IDirectPlay4::EnumPlayers callback of Open: adds a record of
// each player already in the joined session to the player index.
std::uint32_t __stdcall DirectX_CGameNetSession_IndexSessionPlayer(std::uint32_t id, std::uint32_t, std::uint32_t name,
                                                                   std::uint32_t, CGameNetSession* session) {
    void* const player =
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Virtual(session, kSlotCreateRemote, id, name)));
    if (player == nullptr) {
        S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, FailFn)(
            texts::kLpPlayer.c_str(), texts::kNetsessionFile.c_str(), kLineIndexSessionPlayer);
    }
    Call(S3RE_CALL(kPlayerSetDirectPlay, DirectX_CPlayer_SetDirectPlay), player, Ptr(session));
    PlayerIndex entry;
    Call(S3RE_CALL(kIndexEntryConstruct, DirectX_CPlayerIndex_Construct), &entry, Ptr(player));
    InsertIndex(&session->playerIndex, entry);
    Call(S3RE_CALL(kIndexEntryDestroy, NoOp), &entry);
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
    std::memcpy(session->foundDesc, desc, sizeof(session->foundDesc));
    session->found = 1;
    DebugLog(texts::kNetFoundSession);
    return 0;
}

using IndexSessionPlayerFn = std::uint32_t(__stdcall*)(std::uint32_t id, std::uint32_t type, std::uint32_t name,
                                                       std::uint32_t flags, CGameNetSession* session);
using MatchSessionFn = std::uint32_t(__stdcall*)(const std::uint8_t* desc, std::uint32_t timeout,
                                                 std::uint32_t flags, CGameNetSession* session);

S3RE_HOOK(0x005bc5f0, DirectX_CGameNetSession_IndexSessionPlayer, IndexSessionPlayerFn,
          Original_DirectX_CGameNetSession_IndexSessionPlayer, DirectX_CGameNetSession_IndexSessionPlayer);
S3RE_HOOK(0x005bc580, DirectX_CGameNetSession_MatchSession, MatchSessionFn,
          Original_DirectX_CGameNetSession_MatchSession, DirectX_CGameNetSession_MatchSession);


// ---------------------------------------------------------------------------
// CGameNetSession::GetConnections
// ---------------------------------------------------------------------------

namespace {

std::uint32_t ShortcutAt(const VectorBase* list, std::int32_t n) {
    return list->data + static_cast<std::uint32_t>(n) * static_cast<std::uint32_t>(sizeof(CConnectionShortcut));
}

// The try block of GetConnections' loop: the checked operator[] and
// Connect.
void ConnectAt(CGameNetSession* session, std::uint32_t i) {
    VectorBase* const list = &session->shortcuts;
    const std::uint32_t at = watcom::CheckedIndex(list, static_cast<std::int32_t>(i), [list] {
        return Call(S3RE_CALL(kShortcutBareResize, watcom::ConnectionShortcutVector_BareResize), list, 1);
    });
    Call(S3RE_CALL(kSessionConnect, DirectX_CGameNetSession_Connect), session,
         ShortcutAt(list, static_cast<std::int32_t>(at)));
}

void TryConnectAt(CGameNetSession* session, std::uint32_t i, CaughtException* caught) {
    __try {
        ConnectAt(session, i);
    } __except (CodeFilter(GetExceptionInformation()->ExceptionRecord, caught, kDPErrUnavailable)) {
    }
}

// The catch body: the connection removed (removeAt() inlined: the position
// clamped into the list).
void RemoveShortcutAt(VectorBase* list, std::uint32_t i) {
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
        Call(S3RE_CALL(kShortcutAssign, DirectX_CConnectionShortcut_Assign),
             reinterpret_cast<void*>(static_cast<std::uintptr_t>(ShortcutAt(list, k))), ShortcutAt(list, k + 1));
    }
    Virtual(reinterpret_cast<void*>(static_cast<std::uintptr_t>(
                ShortcutAt(list, static_cast<std::int32_t>(list->length) - 1))),
            kSlotDelete, 0);
    --list->length;
    --list->filled;
}

}  // namespace

// Purpose: the list of connections (service providers) DirectPlay offers
// for the game; built on the first call, without the ones that cannot be
// used.
VectorBase* __fastcall DirectX_CGameNetSession_GetConnections(framework::CGameNetSession* self, void*) {
    CGameNetSession* const session = self;
    VectorBase* const list = &session->shortcuts;
    if (list->length != 0) {
        return list;
    }
    bool created = false;
    if (session->play.play == nullptr) {
        created = true;
        Call(S3RE_CALL(kDPConnect, DirectX_CDirectPlay_DPConnect), self);
    }
    const auto* const application =
        reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(session->unk48));
    const bool anyApplication = std::memcmp(application, &g_guidNull, sizeof(framework::Guid)) == 0;
    Call(S3RE_CALL(kDPEnumConnections, DirectX_CDirectPlay_DPEnumConnections), self,
         anyApplication ? 0 : Ptr(application), kCollectConnectionCallback, Ptr(self), kEnumConnectionsFlags);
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
        Call(S3RE_CALL(kReleasePlay, DirectX_CDirectSoundBuffer_Release), self);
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

// Throws a CDirectPlayException the way the DirectPlay wrappers do.
void ThrowDirectPlayException() {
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
    None, Value, Small, Shortcut, Message, Entry, Player, PlayerOrNull, Two, Data, Send, Receive, Out, Find, System,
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
        // The base constructor is stubbed: the names start empty.
        std::memset(ScenePtr(kShortcut + 0x1c), 0, 0x20);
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
        using Fn = std::uint32_t(__fastcall*)(std::uint32_t, std::uint32_t, std::uint32_t, SessionDescValue,
                                              std::uint32_t);
        SessionDescValue desc;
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

// The callees, stubbed except the one under test.
void InstallStubs(test::CalleeStubs& stubs, std::uintptr_t tested) {
    const auto install = [&](auto tag, test::StubEffect effect) {
        constexpr std::uintptr_t address = decltype(tag)::address;
        if (address != tested) {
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
    S3RE_STUB(0, kPlayerClear, MayThrow);
    S3RE_STUB(3, kPlayerGetPlayerData, MayThrow);
    S3RE_STUB(0, kPlayerDestroy, Returns);
    S3RE_STUB(0, kLocalConstruct, Returns);
    S3RE_STUB(0, kLocalDestroy, Returns);
    S3RE_STUB(4, kLocalCreate, CreateEffect);
    S3RE_STUB(0, kLocalClear, MayThrow);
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
    S3RE_STUB(0, kDPLDisconnect, MayThrow);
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
    auto* const entries = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(list->data));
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
    auto* const bytes = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(temp->data));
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

std::uint8_t __fastcall WrongReceive(framework::CGameNetSession* self, void* edx, std::uint32_t data, std::uint32_t size,
                                     std::uint32_t from) {
    return DirectX_CGameLocalPlayer_Receive(self, edx, data, size, from) != 0 ? 1 : 0;
}

void __fastcall WrongSystemMessage(framework::CGameNetSession* self, void* edx, const std::uint32_t* message, std::uint32_t size) {
    if (message[0] == kDPSysSetPlayerOrGroupData) {
        Virtual(self, kSlotOnSetPlayerData, Ptr(message));  // ignores the player type
        return;
    }
    DirectX_CGameNetSession_OnSystemMessage(self, edx, message, size);
}

// EnumSessions dropping the last session found.
VectorBase* __fastcall WrongEnumSessions(framework::CGameNetSession* self, void* edx, VectorBase* result, SessionDescValue desc,
                                         std::uint32_t flags) {
    VectorBase* const out = DirectX_CDirectPlay_EnumSessions(reinterpret_cast<framework::CDirectPlay*>(self), edx, result, desc, flags);
    if (out->length != 0) {
        --out->length;
    }
    return out;
}

// GetPlayers forgetting to clear the list pointer.
VectorBase* __fastcall WrongGetPlayers(framework::CGameNetSession* self, void* edx, VectorBase* result, const void* runningSession) {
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
            S3RE_OP("SessionDestroy", 0x005bb520, DirectX_CGameNetSession_Destroy, ~0u, Session, None),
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
            S3RE_OP("LocalDestroy", 0x005bd2c0, DirectX_CGameLocalPlayer_Destroy, ~0u, Player, None),
            S3RE_OP("LocalClear", 0x005bd330, DirectX_CGameLocalPlayer_Clear, ~0u, Player, None),
            S3RE_OP("LocalGetPlayerData", 0x005bd7f0, DirectX_CGameLocalPlayer_GetPlayerData, ~0u, Player, Data),
            S3RE_OP("LocalSend", 0x005bd5b0, DirectX_CGameLocalPlayer_Send, ~0u, Player, Send),
            S3RE_OP("LocalGetMessageCount", 0x005bd890, DirectX_CGameLocalPlayer_GetMessageCount, ~0u, Player, None),
            S3RE_OP("LocalCreate", 0x005bd680, DirectX_CGameLocalPlayer_Create, ~0u, Player, Send),
            S3RE_OP("LocalReceive", 0x005bd490, DirectX_CGameLocalPlayer_Receive, 0xFF, Player, Receive),
            S3RE_OP("RemoteScalarDtor", 0x005bd940, DirectX_CGameRemotePlayer_ScalarDeletingDestructor, ~0u, Player,
                    Value),
            S3RE_OP("RemoteConstruct", 0x005bd960, DirectX_CGameRemotePlayer_Construct, ~0u, Player, Two),
            S3RE_OP("RemoteDestroy", 0x005bd980, DirectX_CGameRemotePlayer_Destroy, ~0u, Player, None),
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
