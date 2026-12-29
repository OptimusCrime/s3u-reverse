// Small members of the lobby protocol's per-player state and of the
// classes around it (Dirk\protocol.cpp and the unnamed code after it):
// Lobby::priv::CPlayerProtocol (one per connected player, 0x2ac bytes),
// Lobby::CLobbyProtocol (the players, looked up by index), a time stamp,
// and wrappers of the protocol's Watcom containers. All thiscall; names are
// ours. Callees that other work owns or that are not reimplemented yet are
// called through their S3.EXE addresses.
//
// Lobby_CTimeStamp_Now (0x00604410): () +0 = timeGetTime() (through the
//   import 0x655358). EAX = this.
// Lobby_CTimeStamp_Since (0x00609910): (t) EAX = +0 - t.
// Lobby_CTimeStamp_Set (0x00609c30): (t) +0 = t. EAX = t.
// Lobby::CLMGeneric copy constructor (0x006045a0): (other) CMemoryBlock copy
//   of other+4 at +4 (0x600e40), vtable 0x65d52c. EAX = this.
// CPlayerProtocol::SetClosed (0x00604780): state (+0x278) = 8. EAX is not
//   set (no caller reads it).
// CPlayerProtocol::IsClosedOrIdle (0x00604980): EAX = state is 0, 7 or 8.
// CPlayerProtocol::CloseKind (0x006049a0): EAX = 1 for state 7, 2 for state
//   8, else 0.
// CPlayerProtocol::Send (0x006051a0): (const CLMGeneric* msg) ret 4: in the
//   states 1..4 the message goes to 0x60a420 (ECX = this + 4, the
//   connection +0x18 and msg) and EAX is its result; otherwise EAX = state.
// CPlayerProtocol::SetTimer_6062f0 (0x006062f0): (v) +0x24c = 0, +0x254 = v.
//   EAX = v.
// CPlayerProtocol::IsIdle_606550 (0x00606550): EAX = 1 if +0x170 is 0 or
//   +0x244 is not 0, else 0.
// CPlayerProtocol::GetState (0x00606570): EAX = state.
// CPlayerProtocol::AdjustConnectionTimeout (0x00606580): (v) +0x2a8 = v,
//   then a CLMAdjustConnectionTimeout(v) is sent (Send) and destroyed. EAX
//   = ~CLMGeneric's.
// CPlayerIndex scalar deleting destructor (0x00606610) and destructor
//   (0x00606950): vtable 0x65d5ec; the object at +8, if any, is deleted
//   through its vtable slot 0 (flag 1). The destructor's EAX is a leftover
//   (that call's, or the caller's): no caller reads more than the deleting
//   destructor's `this`.
// CLobbyProtocol forwarders: 0x00608ea0 (index) and 0x00608ec0 (index):
//   0x604790 / 0x606310 on the player 0x609010(index) returns; 0x006095e0
//   (index, unused) ret 8: 0x606050 on it; 0x006095b0 (index, const
//   CLMGeneric* msg) ret 8: if 0x608ee0(index) (AL): 0x605d90(msg's dword
//   payload, 0x6038f0) on the player. EAX: the last callee's.
// CLobbyProtocol::GetPlayerCount (0x00608f70): EAX = +0x34.
// Lobby_RemoveKey_609c10 (0x00609c10): (const dword* key) +0x78 = *key, then
//   the skip list's base_remove (0x60be20) of &+0x78. EAX = its.
// Lobby_MessageBlockNode_Construct (0x00609f00): () a CLMMessageBlock(0, 0)
//   at +4 (0x601370). EAX = this.
// Lobby_MessageVector_Resize_60b1c0 (0x0060b1c0) /
// Lobby_PlayerIndexVector_Resize_60b280 (0x0060b280): (n) resize of a
//   Watcom value vector of CLMGeneric / CPlayerIndex: EAX = the
//   reallocation 0x60a1d0(n) / 0x60a820(n) on this; when that is not 0 and
//   the length (+0x14) > n (unsigned), the length = n.
// WCIsvSListBase::find (0x0060b4e0): (index) EAX = the first dword of
//   base_bfind(index) (0x60b4b0), or 0 when that is null.

#include "watcom/isv_slist.h"
#include "game/net/protocol_layout.h"
#include "game/framework/virtuals.h"
#include "game/graphics/gfx_records.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/protocol.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "system/clock.h"
#include "watcom/vector_base.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMAdjustConnectionTimeout_Construct(
    s3re::game::framework::CLMGeneric* self, void*, std::uint32_t value);                           // game/net/protocol_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMOpenConnection_Construct(
    s3re::game::framework::CLMGeneric* self, void*, std::uint32_t value);                           // game/net/protocol_messages.cpp
void __fastcall Lobby_CPlayerProtocol_CheckIdle(lobby_protocol::PlayerProtocol* self, void* edx);  // game/net/protocol_lifetime.cpp
}  // namespace s3re::game
namespace s3re::watcom {
struct IsvSList;
struct SLink;
std::uint32_t __fastcall LobbyMessageVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                                     const ::s3re::game::framework::CLMGeneric* value);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall LobbyMessageVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t n);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall LobbyPlayerIndexVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using framework::CLMGeneric;
using lobby_protocol::PlayerIndex;

using lobby_protocol::PlayerProtocol;

using lobby_protocol::LobbyProtocol;

// The connection states (+0x278) the members here test (names from what
// they do; 1..4 are the states in which messages are sent).
enum class ConnectionState : std::int32_t {
    Idle = 0,
    FirstSending = 1,
    LastSending = 4,
    ClosedByPeer = 7,
    Closed = 8,
};

constexpr std::uint32_t kDeleteFlag = 1;

constexpr std::uintptr_t kAdjustTimeoutConstruct = 0x00603bc0;
constexpr std::uintptr_t kSendQueueSend = 0x0060a420;
constexpr std::uintptr_t kGetPlayer = 0x00609010;
constexpr std::uintptr_t kPlayerUpdate_604790 = 0x00604790;
constexpr std::uintptr_t kPlayerUpdate_606310 = 0x00606310;
constexpr std::uintptr_t kPlayerUpdate_606050 = 0x00606050;
constexpr std::uintptr_t kPlayerReceive_605d90 = 0x00605d90;
constexpr std::uintptr_t kHasPlayer = 0x00608ee0;
constexpr std::uintptr_t kSkipListRemove = 0x0060be20;
constexpr std::uintptr_t kReallocate_60a1d0 = 0x0060a1d0;
constexpr std::uintptr_t kReallocate_60a820 = 0x0060a820;
constexpr std::uintptr_t kIsvListBaseBfind = 0x0060b4b0;

PlayerProtocol* Player(lobby_protocol::PlayerProtocol* self) {
    return self;
}

std::int32_t State(lobby_protocol::PlayerProtocol* self) {
    return Player(self)->state;
}

}  // namespace

lobby_protocol::TimeStamp* __fastcall Lobby_CTimeStamp_Now(lobby_protocol::TimeStamp* self, void* edx);
std::uint32_t __fastcall Lobby_CTimeStamp_Since(const lobby_protocol::TimeStamp* self, void* edx, std::uint32_t t);
std::uint32_t __fastcall Lobby_CTimeStamp_Set(lobby_protocol::TimeStamp* self, void* edx, std::uint32_t t);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGeneric_CopyConstruct(s3re::game::framework::CLMGeneric* self, void* edx, const s3re::game::framework::CLMGeneric* other);
void __fastcall Lobby_CPlayerProtocol_SetClosed(lobby_protocol::PlayerProtocol* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_IsClosedOrIdle(lobby_protocol::PlayerProtocol* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_CloseKind(lobby_protocol::PlayerProtocol* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_Send(lobby_protocol::PlayerProtocol* self, void* edx, const s3re::game::framework::CLMGeneric* message);
void __fastcall Lobby_CPlayerProtocol_SetTimer_6062f0(lobby_protocol::PlayerProtocol* self, void* edx, std::uint32_t value);
std::uint32_t __fastcall Lobby_CPlayerProtocol_IsIdle_606550(lobby_protocol::PlayerProtocol* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_GetState(lobby_protocol::PlayerProtocol* self, void* edx);
void __fastcall Lobby_CPlayerProtocol_AdjustConnectionTimeout(lobby_protocol::PlayerProtocol* self, void* edx, std::uint32_t value);
s3re::game::lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_ScalarDeletingDestructor(s3re::game::lobby_protocol::PlayerIndex* self, void* edx, std::uint32_t flags);
void __fastcall Lobby_CPlayerIndex_Destroy(lobby_protocol::PlayerIndex* self, void* edx);
void __fastcall Lobby_CLobbyProtocol_Update_608ea0(lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key);
void __fastcall Lobby_CLobbyProtocol_Update_608ec0(lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key);
void __fastcall Lobby_CLobbyProtocol_OnCloseConnection(lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key,
                                                           const s3re::game::framework::CLMGeneric* unused);
void __fastcall Lobby_CLobbyProtocol_OnMinMissingAcknowledge(lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key,
                                                            s3re::game::framework::CLMGeneric* message);
std::uint32_t __fastcall Lobby_CLobbyProtocol_GetPlayerCount(lobby_protocol::LobbyProtocol* self, void* edx);
void __fastcall Lobby_RemoveKey_609c10(lobby_protocol::CountDict* self, void* edx, const std::uint32_t* key);
lobby_protocol::MessageBlockPair* __fastcall Lobby_MessageBlockNode_Construct(lobby_protocol::MessageBlockPair* self, void* edx);
std::uint32_t __fastcall Lobby_MessageVector_Resize_60b1c0(s3re::watcom::VectorBase* self, void* edx, std::uint32_t x);
std::uint32_t __fastcall Lobby_PlayerIndexVector_Resize_60b280(s3re::watcom::VectorBase* self, void* edx, std::uint32_t x);
s3re::watcom::SLink* __fastcall WCIsvSListBase_Find(s3re::watcom::IsvSList* self, void* edx, std::uint32_t index);

// --- a time stamp -------------------------------------------------------------

// Purpose: Constructor of a time stamp with a given time (0x609900, shared
// with other one-dword classes: GfxDword's under this type).
lobby_protocol::TimeStamp* __fastcall Lobby_CTimeStamp_Construct(lobby_protocol::TimeStamp* self, void* /*edx*/,
                                                                 std::uint32_t t) {
    self->ms = t;
    return self;
}
S3RE_FOLDED(0x00609900, GfxDword_Construct_609900, Lobby_CTimeStamp_Construct);

S3RE_HOOK(0x00604410, Lobby_CTimeStamp_Now, decltype(&Lobby_CTimeStamp_Now), Original_Lobby_CTimeStamp_Now, Lobby_CTimeStamp_Now);

// Purpose: Stamps an object with the current time (ms).
lobby_protocol::TimeStamp* __fastcall Lobby_CTimeStamp_Now(lobby_protocol::TimeStamp* self, void* /*edx*/) {
    self->ms = Milliseconds();
    return self;
}

S3RE_HOOK(0x00609910, Lobby_CTimeStamp_Since, decltype(&Lobby_CTimeStamp_Since), Original_Lobby_CTimeStamp_Since, Lobby_CTimeStamp_Since);

// Purpose: The time between a stamp and an earlier time (ms).
std::uint32_t __fastcall Lobby_CTimeStamp_Since(const lobby_protocol::TimeStamp* self, void* /*edx*/, std::uint32_t t) {
    return self->ms - t;
}

S3RE_HOOK(0x00609c30, Lobby_CTimeStamp_Set, decltype(&Lobby_CTimeStamp_Set), Original_Lobby_CTimeStamp_Set, Lobby_CTimeStamp_Set);

// Purpose: Sets a time stamp.
std::uint32_t __fastcall Lobby_CTimeStamp_Set(lobby_protocol::TimeStamp* self, void* /*edx*/, std::uint32_t t) {
    self->ms = t;
    return t;
}

// --- CLMGeneric ---------------------------------------------------------------

S3RE_HOOK(0x006045a0, Lobby_CLMGeneric_CopyConstruct, decltype(&Lobby_CLMGeneric_CopyConstruct), Original_Lobby_CLMGeneric_CopyConstruct,
          Lobby_CLMGeneric_CopyConstruct);

// Purpose: Copy constructor of a protocol message.
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGeneric_CopyConstruct(CLMGeneric* message, void* /*edx*/, const s3re::game::framework::CLMGeneric* other) {
    msvc6::ConstructKeepingVtableWordOnThrow(message, [&] { ::new (message) CLMGeneric(*other); });
    return message;
}

framework::CLMGeneric::CLMGeneric(const CLMGeneric& other) {
    S3RE_ORIGINAL_VTABLE(this, kCLMGeneric);  // the original stores it after the copy
    block->Copy(other.block.get());
}

framework::CLMGeneric::CLMGeneric(BlockIsBuilt) {
    S3RE_ORIGINAL_VTABLE(this, kCLMGeneric);
}

// --- CPlayerProtocol ----------------------------------------------------------

S3RE_HOOK(0x00604780, Lobby_CPlayerProtocol_SetClosed,decltype(&Lobby_CPlayerProtocol_SetClosed), Original_Lobby_CPlayerProtocol_SetClosed,
          Lobby_CPlayerProtocol_SetClosed);

// Purpose: Marks a player's protocol connection as closed.
void __fastcall Lobby_CPlayerProtocol_SetClosed(lobby_protocol::PlayerProtocol* self, void* /*edx*/) {
    self->state = static_cast<std::int32_t>(ConnectionState::Closed);
}

S3RE_HOOK(0x00604980, Lobby_CPlayerProtocol_IsClosedOrIdle, decltype(&Lobby_CPlayerProtocol_IsClosedOrIdle), Original_Lobby_CPlayerProtocol_IsClosedOrIdle,
          Lobby_CPlayerProtocol_IsClosedOrIdle);

// Purpose: Whether a player's protocol connection is not active (never
// opened, or closed by either side).
std::uint32_t __fastcall Lobby_CPlayerProtocol_IsClosedOrIdle(lobby_protocol::PlayerProtocol* self, void* /*edx*/) {
    const auto state = static_cast<ConnectionState>(State(self));
    return state == ConnectionState::Idle || state == ConnectionState::ClosedByPeer ||
                   state == ConnectionState::Closed
               ? 1
               : 0;
}

S3RE_HOOK(0x006049a0, Lobby_CPlayerProtocol_CloseKind, decltype(&Lobby_CPlayerProtocol_CloseKind), Original_Lobby_CPlayerProtocol_CloseKind,
          Lobby_CPlayerProtocol_CloseKind);

// Purpose: How a player's protocol connection was closed (1 or 2), or 0
// while it isn't.
std::uint32_t __fastcall Lobby_CPlayerProtocol_CloseKind(lobby_protocol::PlayerProtocol* self, void* /*edx*/) {
    switch (static_cast<ConnectionState>(State(self))) {
        case ConnectionState::ClosedByPeer: return 1;
        case ConnectionState::Closed: return 2;
        default: return 0;
    }
}

S3RE_HOOK(0x006051a0, Lobby_CPlayerProtocol_Send, decltype(&Lobby_CPlayerProtocol_Send), Original_Lobby_CPlayerProtocol_Send,
          Lobby_CPlayerProtocol_Send);

// Purpose: Sends a protocol message to a player while the connection is in
// a sending state.
std::uint32_t __fastcall Lobby_CPlayerProtocol_Send(lobby_protocol::PlayerProtocol* self, void* /*edx*/, const s3re::game::framework::CLMGeneric* message) {
    const std::int32_t state = State(self);
    if (state < static_cast<std::int32_t>(ConnectionState::FirstSending) ||
        state > static_cast<std::int32_t>(ConnectionState::LastSending)) {
        return static_cast<std::uint32_t>(state);
    }
    return S3RE_CALL(kSendQueueSend, watcom::LobbyMessageVector_InsertAt)(
        self->sendQueue.Plain(), nullptr, self->sendQueue.length, message);
}

S3RE_HOOK(0x006062f0, Lobby_CPlayerProtocol_SetTimer_6062f0,decltype(&Lobby_CPlayerProtocol_SetTimer_6062f0), Original_Lobby_CPlayerProtocol_SetTimer_6062f0,
          Lobby_CPlayerProtocol_SetTimer_6062f0);

// Purpose: Sets a value of a player's protocol state and clears the one
// before it (probably a timer and its start; meaning not known yet).
void __fastcall Lobby_CPlayerProtocol_SetTimer_6062f0(lobby_protocol::PlayerProtocol* self, void* /*edx*/, std::uint32_t value) {
    self->unk24c = 0;
    self->timer = value;
}

S3RE_HOOK(0x00606550, Lobby_CPlayerProtocol_IsIdle_606550, decltype(&Lobby_CPlayerProtocol_IsIdle_606550), Original_Lobby_CPlayerProtocol_IsIdle_606550,
          Lobby_CPlayerProtocol_IsIdle_606550);

// Purpose: A condition on a player's protocol state (+0x170 clear or a
// message block waiting); meaning not known yet.
std::uint32_t __fastcall Lobby_CPlayerProtocol_IsIdle_606550(lobby_protocol::PlayerProtocol* self, void* /*edx*/) {
    return self->receivedAhead.length == 0 || self->pendingBlocks != 0 ? 1 : 0;
}

S3RE_HOOK(0x00606570, Lobby_CPlayerProtocol_GetState, decltype(&Lobby_CPlayerProtocol_GetState), Original_Lobby_CPlayerProtocol_GetState,
          Lobby_CPlayerProtocol_GetState);

// Purpose: The state of a player's protocol connection.
std::uint32_t __fastcall Lobby_CPlayerProtocol_GetState(lobby_protocol::PlayerProtocol* self, void* /*edx*/) {
    return static_cast<std::uint32_t>(State(self));
}

S3RE_HOOK(0x00606580, Lobby_CPlayerProtocol_AdjustConnectionTimeout,decltype(&Lobby_CPlayerProtocol_AdjustConnectionTimeout),
          Original_Lobby_CPlayerProtocol_AdjustConnectionTimeout, Lobby_CPlayerProtocol_AdjustConnectionTimeout);

// Purpose: Tells a player the new connection timeout (and remembers it).
void __fastcall Lobby_CPlayerProtocol_AdjustConnectionTimeout(lobby_protocol::PlayerProtocol* self, void* /*edx*/,
                                                                      std::uint32_t value) {
    self->timeout = value;
    msvc6::ObjectBytes<CLMGeneric> message;
    S3RE_CALL(kAdjustTimeoutConstruct, Lobby_CLMAdjustConnectionTimeout_Construct)(message.get(), nullptr, value);
    self->Send(message.get());
    message->Destroy();
}

// --- CPlayerIndex -------------------------------------------------------------

S3RE_HOOK(0x00606950, Lobby_CPlayerIndex_Destroy, decltype(&Lobby_CPlayerIndex_Destroy), Original_Lobby_CPlayerIndex_Destroy,
          Lobby_CPlayerIndex_Destroy);

// Purpose: Destructor of a player index entry (deletes the object it owns).
void __fastcall Lobby_CPlayerIndex_Destroy(lobby_protocol::PlayerIndex* self, void* /*edx*/) {
    self->PlayerIndex::~PlayerIndex();
}

lobby_protocol::PlayerIndex::~PlayerIndex() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCPlayerIndex);
    delete protocol;
}

S3RE_HOOK(0x00606610, Lobby_CPlayerIndex_ScalarDeletingDestructor, decltype(&Lobby_CPlayerIndex_ScalarDeletingDestructor),
          Original_Lobby_CPlayerIndex_ScalarDeletingDestructor, Lobby_CPlayerIndex_ScalarDeletingDestructor);

// Purpose: Destroys a player index entry and frees it when asked.
s3re::game::lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_ScalarDeletingDestructor(s3re::game::lobby_protocol::PlayerIndex* self, void* /*edx*/,
                                                                     std::uint32_t flags) {
    static_cast<lobby_protocol::PlayerIndex*>(self)->Destroy();
    if ((flags & kDeleteFlag) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// --- CLobbyProtocol -----------------------------------------------------------

namespace {

lobby_protocol::PlayerProtocol* PlayerAt(lobby_protocol::LobbyProtocol* self, lobby::SocketAddress* key) {
    return self->GetPlayer(key);
}

}  // namespace

S3RE_HOOK(0x00608ea0, Lobby_CLobbyProtocol_Update_608ea0,decltype(&Lobby_CLobbyProtocol_Update_608ea0), Original_Lobby_CLobbyProtocol_Update_608ea0,
          Lobby_CLobbyProtocol_Update_608ea0);

// Purpose: Runs a step of one player's protocol (0x604790), found by its address.
void __fastcall Lobby_CLobbyProtocol_Update_608ea0(lobby_protocol::LobbyProtocol* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key) {
    PlayerAt(self, key)->Close();
}

S3RE_HOOK(0x00608ec0, Lobby_CLobbyProtocol_Update_608ec0,decltype(&Lobby_CLobbyProtocol_Update_608ec0), Original_Lobby_CLobbyProtocol_Update_608ec0,
          Lobby_CLobbyProtocol_Update_608ec0);

// Purpose: Runs a step of one player's protocol (0x606310), found by its address.
void __fastcall Lobby_CLobbyProtocol_Update_608ec0(lobby_protocol::LobbyProtocol* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key) {
    S3RE_CALL(kPlayerUpdate_606310, Lobby_CPlayerProtocol_CheckIdle)(PlayerAt(self, key), nullptr);
}

S3RE_HOOK(0x006095e0, Lobby_CLobbyProtocol_OnCloseConnection,decltype(&Lobby_CLobbyProtocol_OnCloseConnection), Original_Lobby_CLobbyProtocol_OnCloseConnection,
          Lobby_CLobbyProtocol_OnCloseConnection);

// Purpose: Runs a step of one player's protocol (0x606050), found by its address (the
// second argument is not used).
void __fastcall Lobby_CLobbyProtocol_OnCloseConnection(lobby_protocol::LobbyProtocol* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key,
                                                           const s3re::game::framework::CLMGeneric* /*unused*/) {
    PlayerAt(self, key)->ReceivedCloseConnection();
}

S3RE_HOOK(0x006095b0, Lobby_CLobbyProtocol_OnMinMissingAcknowledge,decltype(&Lobby_CLobbyProtocol_OnMinMissingAcknowledge), Original_Lobby_CLobbyProtocol_OnMinMissingAcknowledge,
          Lobby_CLobbyProtocol_OnMinMissingAcknowledge);

// Purpose: Passes the value of a received one-dword message to a player's
// protocol (0x605d90), if the player exists.
void __fastcall Lobby_CLobbyProtocol_OnMinMissingAcknowledge(lobby_protocol::LobbyProtocol* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key,
                                                            s3re::game::framework::CLMGeneric* message) {
    const std::uint32_t found = self->HasPlayer(key);
    if ((found & 0xFF) == 0) {
        return;
    }
    const std::uint32_t value =
        message->GetDwordPayload();
    PlayerAt(self, key)->AcknowledgeUpTo(value);
}

S3RE_HOOK(0x00608f70, Lobby_CLobbyProtocol_GetPlayerCount, decltype(&Lobby_CLobbyProtocol_GetPlayerCount), Original_Lobby_CLobbyProtocol_GetPlayerCount,
          Lobby_CLobbyProtocol_GetPlayerCount);

// Purpose: The number of players in the lobby protocol.
std::uint32_t __fastcall Lobby_CLobbyProtocol_GetPlayerCount(lobby_protocol::LobbyProtocol* self, void* /*edx*/) {
    return self->players.length;
}

// --- container wrappers ---------------------------------------------------------

S3RE_HOOK(0x00609c10, Lobby_RemoveKey_609c10, decltype(&Lobby_RemoveKey_609c10), Original_Lobby_RemoveKey_609c10, Lobby_RemoveKey_609c10);

// Purpose: Removes a key from one of the protocol's skip lists (the key is
// kept in the list object for the call).
void __fastcall Lobby_RemoveKey_609c10(lobby_protocol::CountDict* self, void* /*edx*/, const std::uint32_t* key) {
    self->last.key = *key;
    self->Plain()->BaseRemove(&self->last.key);
}

// Purpose: The same for a dictionary of message blocks (the linker merged
// the two).
void __fastcall Lobby_MessageBlockDict_RemoveKey(lobby_protocol::MessageBlockDict* self, void* /*edx*/, const std::uint32_t* key) {
    self->last.key = *key;
    self->Plain()->BaseRemove(&self->last.key);
}
S3RE_FOLDED(0x00609c10, Lobby_RemoveKey_609c10, Lobby_MessageBlockDict_RemoveKey);

S3RE_HOOK(0x00609f00, Lobby_MessageBlockNode_Construct, decltype(&Lobby_MessageBlockNode_Construct), Original_Lobby_MessageBlockNode_Construct,
          Lobby_MessageBlockNode_Construct);

// Purpose: Constructor of a skip-list node holding a message block (the
// key at +0 is left as it is).
lobby_protocol::MessageBlockPair* __fastcall Lobby_MessageBlockNode_Construct(lobby_protocol::MessageBlockPair* self, void* /*edx*/) {
    self->value->Construct(0, 0);
    return self;
}

namespace {

// The library's resize: the reallocation, then the length cut to the new
// size.
std::uint32_t ResizeVector(watcom::VectorBase* self, decltype(&watcom::LobbyMessageVector_BareResize) reallocate,
                           std::uint32_t n) {
    const std::uint32_t result = reallocate(self, nullptr, n);
    if (result != 0 && self->length > n) {
        self->length = n;
    }
    return result;
}

}  // namespace

S3RE_HOOK(0x0060b1c0, Lobby_MessageVector_Resize_60b1c0, decltype(&Lobby_MessageVector_Resize_60b1c0), Original_Lobby_MessageVector_Resize_60b1c0,
          Lobby_MessageVector_Resize_60b1c0);

// Purpose: Resizes a vector of protocol messages (the length is cut to
// the new size).
std::uint32_t __fastcall Lobby_MessageVector_Resize_60b1c0(s3re::watcom::VectorBase* self, void* /*edx*/, std::uint32_t x) {
    return ResizeVector(self, S3RE_CALL(kReallocate_60a1d0, watcom::LobbyMessageVector_BareResize), x);
}

S3RE_HOOK(0x0060b280, Lobby_PlayerIndexVector_Resize_60b280, decltype(&Lobby_PlayerIndexVector_Resize_60b280), Original_Lobby_PlayerIndexVector_Resize_60b280,
          Lobby_PlayerIndexVector_Resize_60b280);

// Purpose: Resizes a vector of player index entries (the length is cut to
// the new size).
std::uint32_t __fastcall Lobby_PlayerIndexVector_Resize_60b280(s3re::watcom::VectorBase* self, void* /*edx*/, std::uint32_t x) {
    return ResizeVector(self, S3RE_CALL(kReallocate_60a820, watcom::LobbyPlayerIndexVector_BareResize), x);
}

S3RE_HOOK(0x0060b4e0, WCIsvSListBase_Find, decltype(&WCIsvSListBase_Find), Original_WCIsvSListBase_Find, WCIsvSListBase_Find);

// Purpose: The element at an index of a Watcom intrusive list (null if none).
s3re::watcom::SLink* __fastcall WCIsvSListBase_Find(watcom::IsvSList* self, void* /*edx*/, std::uint32_t index) {
    const watcom::SLink* const before = self->BeforeFind(index);
    return before != nullptr ? before->next : nullptr;
}

}  // namespace s3re::game
